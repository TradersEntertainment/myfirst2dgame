"""The material-slot vocabulary as plain glTF-PBR Blender materials.

Each material is ONE Principled BSDF fed by at most ONE Image Texture plus constant factors:
  base colour  <- Image.Color                    (sRGB JPEG / PNG from paint.Atlas)
  alpha        <- Image.Alpha -> Math(ROUND)     (foliage only: the exporter writes alphaMode MASK)
  emission     <- Image.Color, strength = nits   (emit_* only: KHR_materials_emissive_strength)
  roughness, metallic: factors
Nothing else (no Specular / IOR changes: they add KHR_materials_specular / _ior). So what Cycles
renders is exactly what the .glb carries, and Epic's importer builds the same stock material.
The material is named exactly after the slot ('opaque', 'foliage_vine', 'emit_lamp', ...).

Reserved behaviours: glass, water, glow are in the vocabulary but have no builder yet; their
look and engine side belong to the look specialist (docs/COZYKIT.md, extension points).
"""
import os

import bpy

from . import vocab

DEFAULT_ROUGH = {'opaque': 0.82, 'foliage': 0.72, 'emit': 0.35}


def load_image(path, name, colorspace='sRGB'):
    """Load an atlas file under a deterministic Blender name (it becomes the glTF image name)."""
    im = bpy.data.images.get(name)
    if im is not None and bpy.path.abspath(im.filepath) == os.path.abspath(path):
        return im
    im = bpy.data.images.load(path, check_existing=False)
    im.name = name
    im.colorspace_settings.name = colorspace
    if path.endswith('.png'):
        im.alpha_mode = 'STRAIGHT'
    return im


def slot_material(slot, image=None, color=(0.8, 0.8, 0.8), rough=None, metal=0.0, emit=0.0, emit_color=None):
    """Build the material for one slot.

    slot:  vocabulary name. Behaviour from the word before the first underscore.
    image: bpy Image (base colour; also emission for emit_*), or None for a flat colour.
    emit:  emissive strength in nits (emit_* only; TECH_SPEC 7 windows / embers 4..25).
    """
    if not vocab.slot_ok(slot):
        raise ValueError('material slot %r is not in the vocabulary (%s)' % (slot, vocab.SLOT_RE.pattern))
    beh = vocab.slot_behaviour(slot)
    if beh in ('glass', 'water', 'glow'):
        raise NotImplementedError('slot behaviour %r is reserved for the look specialist (docs/COZYKIT.md)' % beh)
    if bpy.data.materials.get(slot) is not None:
        raise RuntimeError('a material named %r already exists in this scene (one asset per scene)' % slot)
    if beh == 'emit' and emit <= 0:
        raise ValueError('%s: emit_* slots need emit > 0 (nits)' % slot)
    if beh != 'emit' and emit:
        raise ValueError('%s: only emit_* slots may emit' % slot)
    m = bpy.data.materials.new(slot)
    nt = m.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    out = nt.nodes.new('ShaderNodeOutputMaterial')
    out.location = (400, 0)
    bs = nt.nodes.new('ShaderNodeBsdfPrincipled')
    bs.location = (100, 0)
    nt.links.new(bs.outputs['BSDF'], out.inputs['Surface'])
    bs.inputs['Roughness'].default_value = DEFAULT_ROUGH.get(beh, 0.8) if rough is None else rough
    bs.inputs['Metallic'].default_value = metal
    if image is not None:
        ti = nt.nodes.new('ShaderNodeTexImage')
        ti.location = (-400, 0)
        ti.image = image
        ti.interpolation = 'Linear'
        nt.links.new(ti.outputs['Color'], bs.inputs['Base Color'])
        if beh == 'foliage':
            rnd = nt.nodes.new('ShaderNodeMath')
            rnd.operation = 'ROUND'
            rnd.location = (-120, -250)
            nt.links.new(ti.outputs['Alpha'], rnd.inputs[0])
            nt.links.new(rnd.outputs[0], bs.inputs['Alpha'])
        if beh == 'emit':
            nt.links.new(ti.outputs['Color'], bs.inputs['Emission Color'])
    else:
        if beh == 'foliage':
            raise ValueError('%s: foliage needs a masked image' % slot)
        bs.inputs['Base Color'].default_value = (*color, 1.0)
        if beh == 'emit':
            bs.inputs['Emission Color'].default_value = (*(emit_color or color), 1.0)
    bs.inputs['Emission Strength'].default_value = emit if beh == 'emit' else 0.0
    # exporter: doubleSided = not use_backface_culling. Blender's default is culling OFF, which
    # would export every slot double-sided: set it explicitly for every slot.
    m.use_backface_culling = beh != 'foliage'
    if beh == 'foliage':
        try:
            m.surface_render_method = 'DITHERED'
        except (AttributeError, TypeError):
            pass
    m['cozy_emit'] = float(emit)
    return m
