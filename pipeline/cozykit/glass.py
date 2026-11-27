"""The `glass` slot builder (cinematic): old window and lantern glass as plain glTF PBR.

glTF has no transmission in the core spec and the contract allows only
KHR_materials_emissive_strength, so glass is: base colour factor (old glass #DDE5DE, faint green)
with alpha (alphaMode BLEND), roughness 0.05-0.10, metallic 0, an optional normal map for seeds
and waves, single-sided (panes are thin closed solids). No emission in the file: the hour band
the glass shows is a runtime material parameter (MECHANIC R7, ART_DIRECTION 9.2), set by the game
or by the previz (pipeline/previz/kf1/build_kf1.py) - so the same pane serves every hour.
Cycles renders the alpha as partial transparency, which also lets most of a flame's light out.
"""
import bpy

from . import vocab

GLASS_COLOR = (0.722, 0.787, 0.738)      # #DDE5DE linear
GLASS_ALPHA = 0.10


def declare(k, slot, atlas=None, color=None, rough=None, alpha=GLASS_ALPHA):
    """Declare a glass slot on a build context (cozykit.build.Ctx) without touching materials.py:
    the material is registered in k.materials (declaration order = glTF order) and its image, if
    any, in k.images so the exporter embeds it."""
    import os
    from . import materials
    if slot in k.materials:
        raise ValueError('%s: slot %r declared twice' % (k.id, slot))
    img = None
    if atlas is not None:
        path = atlas.file() if hasattr(atlas, 'file') else os.path.abspath(atlas)
        name = os.path.splitext(os.path.basename(path))[0]
        k.images[name] = path
        img = materials.load_image(path, name, 'sRGB')
    m = glass_material(slot, image=img, color=color, rough=rough, alpha=alpha)
    k.materials[slot] = m
    return m


def glass_material(slot, image=None, color=None, rough=None, alpha=GLASS_ALPHA, normal=None, normal_strength=1.0):
    if vocab.slot_behaviour(slot) != 'glass':
        raise ValueError('%s is not a glass slot' % slot)
    if bpy.data.materials.get(slot) is not None:
        raise RuntimeError('a material named %r already exists in this scene (one asset per scene)' % slot)
    m = bpy.data.materials.new(slot)
    nt = m.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    out = nt.nodes.new('ShaderNodeOutputMaterial')
    bs = nt.nodes.new('ShaderNodeBsdfPrincipled')
    nt.links.new(bs.outputs['BSDF'], out.inputs['Surface'])
    bs.inputs['Base Color'].default_value = (*(color or GLASS_COLOR), 1.0)
    bs.inputs['Roughness'].default_value = 0.07 if rough is None else rough
    bs.inputs['Metallic'].default_value = 0.0
    bs.inputs['Alpha'].default_value = alpha
    if image is not None:
        ti = nt.nodes.new('ShaderNodeTexImage')
        ti.image = image
        nt.links.new(ti.outputs['Color'], bs.inputs['Base Color'])
    if normal is not None:
        tn = nt.nodes.new('ShaderNodeTexImage')
        tn.image = normal
        normal.colorspace_settings.name = 'Non-Color'
        nm = nt.nodes.new('ShaderNodeNormalMap')
        nm.inputs['Strength'].default_value = normal_strength
        nt.links.new(tn.outputs['Color'], nm.inputs['Color'])
        nt.links.new(nm.outputs['Normal'], bs.inputs['Normal'])
    bs.inputs['Emission Strength'].default_value = 0.0
    m.use_backface_culling = True
    for attr, val in (('surface_render_method', 'BLENDED'), ('blend_method', 'BLEND')):
        try:
            setattr(m, attr, val)
        except (AttributeError, TypeError):
            pass
    m['cozy_emit'] = 0.0
    return m
