# -*- coding: utf-8 -*-
"""Enhancement materials: optional, each built by its own function.

The game must look fine without any of these (it then uses Epic's stock glTF
materials). Each builder runs inside a guard: if it fails, the failure is
recorded in the manifest ("ok": false + an entry in "errors") and the other
builders still run.

Built now (version 1):
  glow         M_Sunturn_Glow        unlit, additive, soft radial falloff from UVs
                                     parameters: Color (vector), Intensity (scalar)
  tint_opaque  M_Sunturn_TintOpaque  lit, opaque
                                     parameters: BaseColor (vector), Roughness (scalar)
  card         M_Sunturn_Card        pass K, the backdrop cards' fallback (cards.use_unlit_cards):
                                     unlit, masked (0.5), emissive = Picture x EmissiveFactor x
                                     EmissiveStrength, opacity mask = Picture's alpha
                                     parameters: Picture (texture), EmissiveFactor (vector),
                                     EmissiveStrength (scalar: the names of the glTF import's
                                     emissive controls, so the game drives both alike)

Documented stubs (reported as "not built yet"): wind_foliage, water, sky_dome,
particles, painterly_post.

How to add a new enhancement (see docs/SETUP_SCRIPT.md):
  1. write   def build_<name>(mat): ...   that adds nodes to an EMPTY material
     using the helpers below (_expr, _connect, _to_output) and returns nothing;
  2. add an Enhancement(...) line to REGISTRY with a new asset name;
  3. bump its recipe number whenever you change the graph, so it is rebuilt.
"""
from __future__ import annotations

import unreal

from . import config
from .log import LOG
from .ueutil import asset_exists, enum_value, getp, load, path_of, setp, setp_checked, to_str

# Parameter names the C++ shell may set on instances of these materials.
GLOW_PARAMS = {"color": "Color", "intensity": "Intensity"}
TINT_PARAMS = {"base_color": "BaseColor", "roughness": "Roughness"}
CARD_PARAMS = {"picture": "Picture", "factor": "EmissiveFactor", "strength": "EmissiveStrength"}


class BuildError(Exception):
    pass


# ---------------------------------------------------------------------------
# Graph helpers (facts §6.7; every name VERIFIED in UE_API_FACTS.md)
# ---------------------------------------------------------------------------

def _mel():
    return unreal.MaterialEditingLibrary


def _expr(mat, class_name, x, y, **props):
    """Create a material expression node and set its properties."""
    cls = getattr(unreal, class_name)
    node = _mel().create_material_expression(mat, cls, x, y)
    if node is None:
        raise BuildError("create_material_expression(%s) returned None" % class_name)
    for key, value in props.items():
        if not setp(node, key, value):
            raise BuildError("%s.%s could not be set" % (class_name, key))
    return node


def _input_name(node, preferred, index):
    """Pin name to connect to. "" means 'first input' for the engine.

    We ask the engine for the real pin names (get_material_expression_input_names,
    VERIFIED) and use `preferred` only if it exists; otherwise the pin at `index`.
    """
    if index == 0 and not preferred:
        return ""
    try:
        names = [to_str(n) for n in (_mel().get_material_expression_input_names(node) or [])]
    except Exception:
        names = []
    if preferred and (not names or preferred in names):
        return preferred
    if index < len(names):
        return names[index]
    if index == 0:
        return ""
    raise BuildError("node %s has no input #%d (inputs: %s)" % (type(node).__name__, index, names))


def _connect(src, dst, preferred_input="", index=0):
    pin = _input_name(dst, preferred_input, index)
    ok = _mel().connect_material_expressions(src, "", dst, pin)
    if not ok:
        raise BuildError("connect %s -> %s.%r failed" % (type(src).__name__, type(dst).__name__, pin))


def _to_output(src, prop_member):
    prop = enum_value("MaterialProperty", prop_member)
    if prop is None:
        raise BuildError("unreal.MaterialProperty.%s missing" % prop_member)
    if not _mel().connect_material_property(src, "", prop):
        raise BuildError("connect to %s failed" % prop_member)


def _set_enum(mat, prop, enum_name, member):
    value = enum_value(enum_name, member)
    if value is None:
        raise BuildError("unreal.%s.%s missing" % (enum_name, member))
    if not setp_checked(mat, prop, value):
        raise BuildError("Material.%s could not be set to %s" % (prop, member))


def _color(r, g, b):
    return unreal.LinearColor(r, g, b, 1.0)      # Python default alpha is 0.0!


# ---------------------------------------------------------------------------
# Builders
# ---------------------------------------------------------------------------

def build_glow(mat):
    """Unlit additive soft sprite: emissive = Color * Intensity * falloff(UV).

    falloff = saturate(1 - 4 * dot(uv - 0.5, uv - 0.5)) ^ 2
    -> 1 at the centre of the quad, 0 at the edge midpoints, smooth in between.
    """
    _set_enum(mat, "blend_mode", "BlendMode", "BLEND_ADDITIVE")
    _set_enum(mat, "shading_model", "MaterialShadingModel", "MSM_UNLIT")
    setp(mat, "used_with_instanced_static_meshes", True)
    uv = _expr(mat, "MaterialExpressionTextureCoordinate", -1200, 0, coordinate_index=0)
    centred = _expr(mat, "MaterialExpressionSubtract", -1000, 0, const_b=0.5)
    _connect(uv, centred, "A", 0)
    dist2 = _expr(mat, "MaterialExpressionDotProduct", -800, 0)
    _connect(centred, dist2, "A", 0)
    _connect(centred, dist2, "B", 1)
    scaled = _expr(mat, "MaterialExpressionMultiply", -600, 0, const_b=4.0)
    _connect(dist2, scaled, "A", 0)
    inv = _expr(mat, "MaterialExpressionOneMinus", -450, 0)
    _connect(scaled, inv)
    sat = _expr(mat, "MaterialExpressionSaturate", -300, 0)
    _connect(inv, sat)
    soft = _expr(mat, "MaterialExpressionPower", -150, 0, const_exponent=2.0)
    _connect(sat, soft)                                   # first input = Base
    color = _expr(mat, "MaterialExpressionVectorParameter", -450, -250,
                  parameter_name=GLOW_PARAMS["color"], default_value=_color(1.0, 0.72, 0.38))
    intensity = _expr(mat, "MaterialExpressionScalarParameter", -450, -120,
                      parameter_name=GLOW_PARAMS["intensity"], default_value=4.0)
    tinted = _expr(mat, "MaterialExpressionMultiply", -150, -200)
    _connect(color, tinted, "A", 0)
    _connect(intensity, tinted, "B", 1)
    emissive = _expr(mat, "MaterialExpressionMultiply", 50, -100)
    _connect(tinted, emissive, "A", 0)
    _connect(soft, emissive, "B", 1)
    _to_output(emissive, "MP_EMISSIVE_COLOR")


def build_tint_opaque(mat):
    """Lit opaque surface with a colour and roughness the shell can drive."""
    _set_enum(mat, "blend_mode", "BlendMode", "BLEND_OPAQUE")
    _set_enum(mat, "shading_model", "MaterialShadingModel", "MSM_DEFAULT_LIT")
    setp(mat, "used_with_instanced_static_meshes", True)
    base = _expr(mat, "MaterialExpressionVectorParameter", -400, 0,
                 parameter_name=TINT_PARAMS["base_color"], default_value=_color(0.8, 0.74, 0.66))
    rough = _expr(mat, "MaterialExpressionScalarParameter", -400, 200,
                  parameter_name=TINT_PARAMS["roughness"], default_value=0.8)
    _to_output(base, "MP_BASE_COLOR")
    _to_output(rough, "MP_ROUGHNESS")


def build_card(mat):
    """Pass K: a backdrop card's picture by its own light, cut out by its alpha (never blended)."""
    _set_enum(mat, "blend_mode", "BlendMode", "BLEND_MASKED")
    _set_enum(mat, "shading_model", "MaterialShadingModel", "MSM_UNLIT")
    setp(mat, "used_with_instanced_static_meshes", True)
    setp(mat, "opacity_mask_clip_value", 0.5)
    default = load(config.CARD_DEFAULT_TEXTURE)
    if default is None:
        raise BuildError("the default picture %s did not load" % config.CARD_DEFAULT_TEXTURE)
    pic = _expr(mat, "MaterialExpressionTextureSampleParameter2D", -900, 0,
                parameter_name=CARD_PARAMS["picture"], texture=default)
    factor = _expr(mat, "MaterialExpressionVectorParameter", -900, -260,
                   parameter_name=CARD_PARAMS["factor"], default_value=_color(1.0, 1.0, 1.0))
    strength = _expr(mat, "MaterialExpressionScalarParameter", -900, -140,
                     parameter_name=CARD_PARAMS["strength"], default_value=1.0)
    tinted = _expr(mat, "MaterialExpressionMultiply", -600, -100)
    _connect(pic, tinted, "A", 0)                         # "" = the first output, RGB (facts)
    _connect(factor, tinted, "B", 1)
    emissive = _expr(mat, "MaterialExpressionMultiply", -350, -100)
    _connect(tinted, emissive, "A", 0)
    _connect(strength, emissive, "B", 1)
    _to_output(emissive, "MP_EMISSIVE_COLOR")
    # the alpha pin's name is UNSURE in the facts: ask the node (VERIFIED) and take "A"
    outs = [to_str(n) for n in (_mel().get_material_expression_output_names(pic) or [])]
    if "A" not in outs:
        raise BuildError("TextureSampleParameter2D has no output named A (outputs %r)" % outs)
    prop = enum_value("MaterialProperty", "MP_OPACITY_MASK")
    if prop is None or not _mel().connect_material_property(pic, "A", prop):
        raise BuildError("connect Picture.A to the opacity mask failed")


class Enhancement(object):
    def __init__(self, name, asset_name, recipe, builder, description):
        self.name = name
        self.asset_name = asset_name
        self.recipe = recipe          # bump to force a rebuild after changing the builder
        self.builder = builder        # None = documented stub, not built yet
        self.description = description


REGISTRY = [
    Enhancement("glow", "M_Sunturn_Glow", 1, build_glow,
                "unlit additive soft sprite; params Color, Intensity"),
    Enhancement("tint_opaque", "M_Sunturn_TintOpaque", 1, build_tint_opaque,
                "lit opaque; params BaseColor, Roughness"),
    Enhancement("card", "M_Sunturn_Card", 1, build_card,
                "pass K backdrop cards' fallback: unlit masked; params Picture, EmissiveFactor, EmissiveStrength"),
    # --- stubs: planned, not built yet ---------------------------------------
    Enhancement("wind_foliage", "M_Sunturn_WindFoliage", 0, None,
                "masked two-sided foliage with world-position-offset sway (PerInstanceRandom phase)"),
    Enhancement("water", "M_Sunturn_Water", 0, None,
                "translucent water with panning normals, depth fade and fresnel"),
    Enhancement("sky_dome", "M_Sunturn_SkyDome", 0, None,
                "is_sky unlit dome: star field + aurora bands driven by parameters"),
    Enhancement("particles", "M_Sunturn_Particle", 0, None,
                "unlit translucent sprite for the instanced-mesh particle fallback"),
    Enhancement("painterly_post", "M_Sunturn_Painterly", 0, None,
                "post-process Kuwahara + grade (Custom HLSL with the SceneTexture trick, facts §6.7)"),
]


# ---------------------------------------------------------------------------
# Running one enhancement
# ---------------------------------------------------------------------------

def _object_path(asset_name):
    return "%s/%s.%s" % (config.MATERIALS_ROOT, asset_name, asset_name)


def _get_empty_material(asset_name):
    """An existing material emptied of nodes, or a new one.

    We never call create_asset on an existing path (it may ask an overwrite
    question)."""
    obj_path = _object_path(asset_name)
    if asset_exists(obj_path):
        mat = load(obj_path)
        if mat is None or not isinstance(mat, unreal.Material):
            raise BuildError("%s exists but is not a Material" % obj_path)
        _mel().delete_all_material_expressions(mat)
        LOG.info("rebuilding existing %s" % obj_path)
        return mat
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    mat = tools.create_asset(asset_name, config.MATERIALS_ROOT, unreal.Material, unreal.MaterialFactoryNew())
    if mat is None:
        raise BuildError("create_asset(%s) returned None" % asset_name)
    return mat


def _compile_and_check(mat):
    """Recompile; error list (5.8) or None (older). Statistics only logged."""
    errors = _mel().recompile_material(mat)
    msgs = [to_str(e) for e in (errors or []) if to_str(e)]
    if msgs:
        raise BuildError("shader compile errors: %s" % " | ".join(msgs[:5]))
    try:
        stats = _mel().get_statistics(mat)
        n = getp(stats, "num_pixel_shader_instructions", default=None, quiet=True)
        LOG.info("%s: %s pixel shader instructions" % (path_of(mat), n))
    except Exception as exc:
        LOG.info("%s: statistics unavailable (%s)" % (path_of(mat), exc))


def build_one(enh, state_materials, prev_entry, force):
    """Build one enhancement. Returns (manifest_entry, error_or_None). Never raises."""
    if enh.builder is None:
        return {"ok": False, "path": "", "note": "not built yet"}, None
    obj_path = _object_path(enh.asset_name)
    rec = state_materials.get(enh.name) or {}
    if (not force and rec.get("recipe") == enh.recipe and isinstance(prev_entry, dict)
            and prev_entry.get("ok") is True and prev_entry.get("path") == rec.get("path")
            and asset_exists(prev_entry.get("path"))):
        LOG.info("enhancement %s up to date (%s)" % (enh.name, prev_entry["path"]))
        return {"ok": True, "path": prev_entry["path"]}, None
    try:
        mat = _get_empty_material(enh.asset_name)
        enh.builder(mat)
        try:
            _mel().layout_material_expressions(mat)       # cosmetic
        except Exception:
            pass
        _compile_and_check(mat)
        path = path_of(mat) or obj_path
        if not path.startswith(config.MATERIALS_ROOT + "/"):
            raise BuildError("material ended up at unexpected path %s" % path)
        try:
            unreal.EditorAssetLibrary.save_loaded_asset(mat, False)
        except Exception as exc:
            LOG.warn("save_loaded_asset(%s) failed: %s (saved later with the folder)" % (path, exc))
        state_materials[enh.name] = {"recipe": enh.recipe, "path": path}
        LOG.info("enhancement %s built: %s" % (enh.name, path))
        return {"ok": True, "path": path}, None
    except Exception as exc:
        state_materials.pop(enh.name, None)
        msg = "enhancement %s failed: %s: %s" % (enh.name, type(exc).__name__, exc)
        LOG.error(msg)
        return {"ok": False, "path": "", "note": "build failed; stock materials are used"}, msg
