"""Boya: the painted surface.

THE SHADING RULE (what is painted and what the light does):
- The ALBEDO is painted: a few opaque local colours, laid as dabs (Voronoi cells stretched along the
  stroke direction, each cell one flat colour picked from a 3-5 colour palette). No photo texture, no pores.
- The LIGHT stays the game's: every dab also tilts the surface normal by a fixed random amount, so any real
  light (lamp, moon, hour pool, flame) breaks on her into flat planes of value, as on a gouache figure.
  Nothing emits. Value and colour of each plane are decided by the real light; the paint only decides the
  local colour and the size and direction of the planes.
"""
import bpy

try:
    from kit import frames
except ImportError:  # pragma: no cover
    frames = None


def _hex(h):
    return frames.hex_lin(h)


def paint(name, palette, cell=0.03, stretch=(1.0, 1.0, 2.5), tilt=0.35, rough=0.88, spec=0.25,
          weights=None, sheen=0.0, seed=0.0, coords='Object', warp=0.0, key=0.0):
    """palette: list of hex colours; the first is the dominant local colour.
    cell: dab size in metres; stretch: dab elongation per axis (bigger = longer stroke along that axis).
    tilt: how much each dab tilts the normal (0 = smooth surface, 0.5 = strong planes)."""
    m = bpy.data.materials.new(name)
    nt = m.node_tree
    N = nt.nodes
    L = nt.links
    b = N['Principled BSDF']
    b.inputs['Roughness'].default_value = rough
    if 'Specular IOR Level' in b.inputs:
        b.inputs['Specular IOR Level'].default_value = spec
    if sheen and 'Sheen Weight' in b.inputs:
        b.inputs['Sheen Weight'].default_value = sheen
        b.inputs['Sheen Roughness'].default_value = 0.4
    tc = N.new('ShaderNodeTexCoord')
    mp = N.new('ShaderNodeMapping')
    mp.inputs['Scale'].default_value = (1.0 / (cell * stretch[0]), 1.0 / (cell * stretch[1]), 1.0 / (cell * stretch[2]))
    mp.inputs['Location'].default_value = (seed * 3.17, seed * 1.91, seed * 2.33)
    L.new(tc.outputs[coords], mp.inputs['Vector'])
    vin = mp.outputs['Vector']
    if warp > 0:
        # a brush does not lay cells, it lays strokes: bend the dab field with a low noise
        nz = N.new('ShaderNodeTexNoise')
        nz.inputs['Scale'].default_value = 1.3
        nz.inputs['Detail'].default_value = 1.0
        L.new(mp.outputs['Vector'], nz.inputs['Vector'])
        sub0 = N.new('ShaderNodeVectorMath')
        sub0.operation = 'SUBTRACT'
        sub0.inputs[1].default_value = (0.5, 0.5, 0.5)
        L.new(nz.outputs['Color'], sub0.inputs[0])
        sc0 = N.new('ShaderNodeVectorMath')
        sc0.operation = 'SCALE'
        sc0.inputs['Scale'].default_value = warp
        L.new(sub0.outputs[0], sc0.inputs[0])
        ad0 = N.new('ShaderNodeVectorMath')
        ad0.operation = 'ADD'
        L.new(mp.outputs['Vector'], ad0.inputs[0])
        L.new(sc0.outputs[0], ad0.inputs[1])
        vin = ad0.outputs[0]
    vo = N.new('ShaderNodeTexVoronoi')
    vo.voronoi_dimensions = '3D'
    vo.feature = 'F1'
    vo.inputs['Randomness'].default_value = 1.0
    L.new(vin, vo.inputs['Vector'])
    # albedo: one flat colour per dab from the palette (constant ramp)
    sep = N.new('ShaderNodeSeparateColor')
    L.new(vo.outputs['Color'], sep.inputs['Color'])
    ramp = N.new('ShaderNodeValToRGB')
    ramp.color_ramp.interpolation = 'CONSTANT'
    k = len(palette)
    w = weights or ([0.46] + [(1 - 0.46) / (k - 1)] * (k - 1) if k > 1 else [1.0])
    els = ramp.color_ramp.elements
    while len(els) < k:
        els.new(0.5)
    pos = 0.0
    for i, h in enumerate(palette):
        els[i].position = min(pos, 0.999)
        els[i].color = (*_hex(h), 1.0)
        pos += w[i]
    L.new(sep.outputs['Red'], ramp.inputs['Fac'])
    col_out = ramp.outputs['Color']
    if key > 0:
        # the painter's key: planes that face the sky are painted a little lighter, planes that face the
        # ground a little darker (+-key of the local colour). It is ALBEDO only: it reflects, never emits,
        # and in darkness it is black like everything else. It keeps her a carved form, not a flat cut-out.
        g2 = N.new('ShaderNodeNewGeometry')
        sz = N.new('ShaderNodeSeparateXYZ')
        L.new(g2.outputs['Normal'], sz.inputs[0])
        mr = N.new('ShaderNodeMapRange')
        mr.inputs['From Min'].default_value = -1.0
        mr.inputs['From Max'].default_value = 1.0
        mr.inputs['To Min'].default_value = 1.0 - key
        mr.inputs['To Max'].default_value = 1.0 + key
        L.new(sz.outputs['Z'], mr.inputs['Value'])
        mul = N.new('ShaderNodeVectorMath')
        mul.operation = 'SCALE'
        L.new(col_out, mul.inputs[0])
        L.new(mr.outputs['Result'], mul.inputs['Scale'])
        col_out = mul.outputs[0]
    L.new(col_out, b.inputs['Base Color'])
    # the planes: a fixed random tilt per dab, added to the true normal
    if tilt > 0:
        geo = N.new('ShaderNodeNewGeometry')
        sub = N.new('ShaderNodeVectorMath')
        sub.operation = 'SUBTRACT'
        sub.inputs[1].default_value = (0.5, 0.5, 0.5)
        L.new(vo.outputs['Color'], sub.inputs[0])
        sc = N.new('ShaderNodeVectorMath')
        sc.operation = 'SCALE'
        sc.inputs['Scale'].default_value = tilt * 2.0
        L.new(sub.outputs[0], sc.inputs[0])
        add = N.new('ShaderNodeVectorMath')
        add.operation = 'ADD'
        L.new(geo.outputs['Normal'], add.inputs[0])
        L.new(sc.outputs[0], add.inputs[1])
        nrm = N.new('ShaderNodeVectorMath')
        nrm.operation = 'NORMALIZE'
        L.new(add.outputs[0], nrm.inputs[0])
        L.new(nrm.outputs[0], b.inputs['Normal'])
    return m


def stripes(name, a_hex, b_hex, period=0.006, rough=0.85):
    """The turned-back cuff's grey-and-cream striped lining: two flat colours, no gradient."""
    m = bpy.data.materials.new(name)
    nt = m.node_tree
    N, L = nt.nodes, nt.links
    b = N['Principled BSDF']
    b.inputs['Roughness'].default_value = rough
    tc = N.new('ShaderNodeTexCoord')
    wv = N.new('ShaderNodeTexWave')
    wv.wave_type = 'BANDS'
    wv.bands_direction = 'Z'
    wv.inputs['Scale'].default_value = 1.0 / period
    L.new(tc.outputs['Object'], wv.inputs['Vector'])
    ramp = N.new('ShaderNodeValToRGB')
    ramp.color_ramp.interpolation = 'CONSTANT'
    ramp.color_ramp.elements[0].color = (*_hex(a_hex), 1)
    ramp.color_ramp.elements[1].position = 0.5
    ramp.color_ramp.elements[1].color = (*_hex(b_hex), 1)
    L.new(wv.outputs['Fac'], ramp.inputs['Fac'])
    L.new(ramp.outputs['Color'], b.inputs['Base Color'])
    return m
