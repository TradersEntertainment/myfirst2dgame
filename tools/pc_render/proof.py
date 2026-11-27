"""proof.py - one Cycles picture to prove and time a render device (bpy as a Python module).

Usage (from the repository root, with the project-local venv):
    .render-venv\\Scripts\\python.exe tools\\pc_render\\proof.py --device OPTIX --width 1920 --height 1080
        --samples 256 --out .render-scratch\\proof\\proof_optix.png

The scene: a ground, three spheres of roughness 0.08 / 0.4 / 0.85 (metal, glossy plastic, matte clay), one
small warm emitter, one cool area light, a dim sky, a camera with depth of field focused on the middle
sphere. Cycles, OpenImageDenoise, adaptive sampling off (so every device does exactly the same work).

--device OPTIX | CUDA: enables only the devices of that type whose name contains --gpu-name (default 3090),
CPU: all threads. A tiny warm-up render runs first (kernel loading is timed separately). Prints one line
'RESULT {json}' with the device list as Blender reports it, versions, seconds and the peak GPU memory that
nvidia-smi reported during the render (whole card, so it includes the desktop's share; the baseline is
reported too).
"""
import argparse
import json
import math
import os
import subprocess
import sys
import threading
import time

import bpy


def parse_args():
    ap = argparse.ArgumentParser()
    ap.add_argument("--device", choices=["OPTIX", "CUDA", "CPU"], required=True)
    ap.add_argument("--gpu-name", default="3090")
    ap.add_argument("--width", type=int, default=1920)
    ap.add_argument("--height", type=int, default=1080)
    ap.add_argument("--samples", type=int, default=256)
    ap.add_argument("--out", required=True)
    ap.add_argument("--cpu-denoise", action="store_true", help="GPU devices: run OIDN on the CPU (for comparison)")
    return ap.parse_args()


def material(name, color, roughness, metallic=0.0, emission=None, strength=0.0):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    p = m.node_tree.nodes["Principled BSDF"]
    p.inputs["Base Color"].default_value = (*color, 1.0)
    p.inputs["Roughness"].default_value = roughness
    p.inputs["Metallic"].default_value = metallic
    if emission:
        p.inputs["Emission Color"].default_value = (*emission, 1.0)
        p.inputs["Emission Strength"].default_value = strength
    return m


def sphere(name, loc, radius, mat):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=96, ring_count=48, radius=radius, location=loc)
    ob = bpy.context.active_object
    ob.name = name
    bpy.ops.object.shade_smooth()
    ob.data.materials.append(mat)
    return ob


def build_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    # Blender space here: +Z up (the pipeline's own scene space is not needed for a device test).
    bpy.ops.mesh.primitive_plane_add(size=40, location=(0, 0, 0))
    ground = bpy.context.active_object
    ground.data.materials.append(material("ground", (0.32, 0.30, 0.27), 0.6))
    sphere("metal", (-1.6, 0.6, 0.7), 0.7, material("metal", (0.80, 0.78, 0.74), 0.08, metallic=1.0))
    middle = sphere("glossy", (0.0, 0.0, 0.7), 0.7, material("glossy", (0.55, 0.12, 0.08), 0.4))
    sphere("matte", (1.6, -0.6, 0.7), 0.7, material("matte", (0.70, 0.66, 0.58), 0.85))
    # one small warm emitter (a lamp bulb) and one cool area light
    sphere("warm_emitter", (0.9, 1.6, 0.25), 0.12,
           material("warm", (1.0, 0.6, 0.3), 0.5, emission=(1.0, 0.55, 0.25), strength=60.0))
    bpy.ops.object.light_add(type="AREA", location=(-3.0, -2.5, 4.0))
    area = bpy.context.active_object
    area.data.energy = 400.0
    area.data.color = (0.62, 0.74, 1.0)
    area.data.size = 2.0
    area.rotation_euler = (math.radians(40), math.radians(-35), 0)
    world = bpy.data.worlds.new("world")
    sc.world = world
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs["Color"].default_value = (0.03, 0.035, 0.05, 1.0)
    world.node_tree.nodes["Background"].inputs["Strength"].default_value = 1.0
    bpy.ops.object.camera_add(location=(0.0, -7.5, 2.0))
    cam = bpy.context.active_object
    target = bpy.data.objects.new("target", None)
    target.location = middle.location
    sc.collection.objects.link(target)
    c = cam.constraints.new("TRACK_TO")
    c.target = target
    c.track_axis = "TRACK_NEGATIVE_Z"
    c.up_axis = "UP_Y"
    cam.data.lens = 50
    cam.data.dof.use_dof = True
    cam.data.dof.focus_object = middle
    cam.data.dof.aperture_fstop = 1.8
    sc.camera = cam
    return sc


def setup_device(sc, device, gpu_name):
    prefs = bpy.context.preferences.addons["cycles"].preferences
    listing = []
    if device == "CPU":
        sc.cycles.device = "CPU"
        sc.render.threads_mode = "AUTO"
        prefs.compute_device_type = "NONE"
    else:
        prefs.compute_device_type = device
        prefs.refresh_devices()
        for d in prefs.devices:
            d.use = (d.type == device and gpu_name in d.name)
        sc.cycles.device = "GPU"
    prefs.refresh_devices()
    for d in prefs.devices:
        listing.append({"name": d.name, "type": d.type, "id": d.id, "use": bool(d.use)})
    return listing


class GpuMemory(threading.Thread):
    """Samples nvidia-smi's memory.used (MiB) every 0.25 s while a render runs."""

    def __init__(self):
        super().__init__(daemon=True)
        self.peak = None
        self.stop = threading.Event()

    @staticmethod
    def read():
        try:
            out = subprocess.run(["nvidia-smi", "--query-gpu=memory.used", "--format=csv,noheader,nounits"],
                                 capture_output=True, text=True, timeout=5).stdout
            return int(out.strip().splitlines()[0])
        except Exception:
            return None

    def run(self):
        while not self.stop.is_set():
            v = self.read()
            if v is not None and (self.peak is None or v > self.peak):
                self.peak = v
            self.stop.wait(0.25)


def render(sc, width, height, samples, out):
    sc.render.resolution_x = width
    sc.render.resolution_y = height
    sc.render.resolution_percentage = 100
    sc.cycles.samples = samples
    sc.render.filepath = out
    t = time.perf_counter()
    bpy.ops.render.render(write_still=bool(out))
    return time.perf_counter() - t


def main():
    a = parse_args()
    # Blender resolves a relative render path on Windows against the drive root (C:\...), not the working
    # directory: always pass it an absolute path.
    a.out = os.path.abspath(a.out)
    sc = build_scene()
    sc.render.engine = "CYCLES"
    devices = setup_device(sc, a.device, a.gpu_name)
    sc.cycles.use_adaptive_sampling = False
    sc.cycles.use_denoising = True
    sc.cycles.denoiser = "OPENIMAGEDENOISE"
    # The factory default is False, so OIDN would run on the CPU even in a GPU render.
    sc.cycles.denoising_use_gpu = a.device != "CPU" and not a.cpu_denoise
    sc.render.image_settings.file_format = "PNG"
    os.makedirs(os.path.dirname(os.path.abspath(a.out)), exist_ok=True)
    warm = render(sc, 64, 36, 1, "")              # kernel loading, scene upload
    base = GpuMemory.read()
    mon = GpuMemory()
    mon.start()
    secs = render(sc, a.width, a.height, a.samples, a.out)
    mon.stop.set()
    mon.join()
    res = {
        "device": a.device, "width": a.width, "height": a.height, "samples": a.samples,
        "seconds": round(secs, 2), "warmup_seconds": round(warm, 2),
        "gpu_mem_baseline_mib": base, "gpu_mem_peak_mib": mon.peak,
        "denoiser": sc.cycles.denoiser, "denoising_use_gpu": bool(getattr(sc.cycles, "denoising_use_gpu", False)),
        "adaptive_sampling": sc.cycles.use_adaptive_sampling, "threads": sc.render.threads,
        "bpy": bpy.app.version_string, "build_hash": bpy.app.build_hash.decode() if isinstance(bpy.app.build_hash, bytes) else str(bpy.app.build_hash),
        "python": sys.version.split()[0], "devices": devices, "out": a.out,
    }
    print("RESULT " + json.dumps(res))


if __name__ == "__main__":
    main()
