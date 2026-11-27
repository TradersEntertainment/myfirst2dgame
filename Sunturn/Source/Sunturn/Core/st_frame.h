// st_frame.h - FrameView: everything the platform must show for one rendered frame.
// Owner: ARCH. The field-by-field contract (units, spaces, consumers) is in
// docs/CORE_ARCHITECTURE.md section 4. Keep the two in sync.
//
// Conventions:
//  - All positions/directions are scene space S (metres, +X right, +Y up, +Z into the screen).
//    The Unreal shell converts with st_coords.h (to_ue_pos / to_ue_quat / to_ue_scale /
//    to_ue_dir); the Blender previz with to_blender_*.
//  - Colours are LINEAR RGB unless the field says sRGB (only UI colours are sRGB).
//  - Strings that repeat every frame (asset ids, sound ids, clip names, image ids, emitter
//    kinds) are NameId indices into FrameView::names. names only grows while a chapter is
//    loaded; names_revision increments whenever entries are appended or the table is reset, so
//    the platform can cache per-index lookups.
//  - Stable ids (uint32) identify the same dynamic thing across frames so the platform can
//    keep components alive and diff. Ids are unique within their own list only.
//  - No vector here shrinks its capacity in steady state; the core clears and refills.
#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "st_math.h"
#include "st_platform.h"

namespace st {

using NameId = std::int32_t;  // index into FrameView::names; -1 = none

enum class Layer : std::uint8_t { Fore, Play, Close, Mid, Distant };  // TECH_SPEC 3 depth layers

struct StaticPlacement {
    NameId asset = -1;
    Xform xform;
    Layer layer = Layer::Play;
    bool cast_shadows = true;
};

struct DynamicInstance {
    std::uint32_t id = 0;
    NameId asset = -1;
    Xform xform;
    bool visible = true;
    float emissive = 1.0f;  // multiplier on the asset's authored emit_* strength (0 = dark)
    float opacity = 1.0f;   // 0..1; platforms without translucency treat < 0.5 as hidden
    bool cast_shadows = true;
};

struct PuppetPart {
    NameId asset = -1;
    Xform xform;            // world transform of the part mesh
    bool visible = true;
    float emissive = 1.0f;
};

struct PuppetView {
    std::uint32_t id = 0;     // stable per puppet (player 1, companion 2, actors 100+)
    NameId rig = -1;
    std::uint32_t first_part = 0;  // range in FrameView::puppet_parts
    std::uint32_t part_count = 0;  // constant for a puppet while the chapter is loaded
    bool visible = true;
    Vec3 root;                // world position of the root joint (for audio, debug, culling)
};

enum class LightKind : std::uint8_t { Point, Spot };

struct LightView {
    std::uint32_t id = 0;
    LightKind kind = LightKind::Point;
    Vec3 pos;
    Vec3 dir = {0.0f, -1.0f, 0.0f};  // spot axis (unit); ignored for points
    Color color;                      // linear, unit brightness
    float intensity_cd = 0.0f;        // candela; 0 = off (platform may hide the component)
    float radius_m = 8.0f;            // attenuation radius
    float inner_cone_deg = 20.0f;     // spot only, half angles
    float outer_cone_deg = 35.0f;
    float source_radius_m = 0.05f;    // soft shadow size
    bool shadows = false;
};

// Complete lighting / atmosphere / grade state (TECH_SPEC 7). Produced by the sky module from
// the chapter's mood keys, then hour-bindings overrides.
struct SkyView {
    float hour = 0.0f;                // [0,24)
    float t = 0.0f;                   // continuous chapter time (hours)
    Vec3 sun_dir = {0.0f, 1.0f, 0.0f};    // unit vector FROM the scene TOWARD the sun
    float sun_elevation_deg = 0.0f;
    float sun_lux = 0.0f;             // stylised: noon 10, golden ~4, below horizon 0
    Color sun_color;
    float sun_disc_scale = 1.0f;
    Vec3 moon_dir = {0.0f, 1.0f, 0.0f};   // toward the moon
    float moon_elevation_deg = 0.0f;
    float moon_lux = 0.0f;            // 0.15..0.3 at night
    Color moon_color;
    float moon_phase = 0.5f;          // 0 new, 0.5 full, 1 new
    Color zenith_color;               // sky tint at zenith (linear)
    Color horizon_color;              // sky tint at the horizon (linear)
    float sky_light_intensity = 1.0f; // multiplier for the ambient sky light
    Color sky_light_tint;
    float fog_density = 0.02f;        // exponential height fog density (per metre at base height)
    float fog_height_falloff = 0.2f;  // per metre
    float fog_base_height_m = 0.0f;   // fog reference height in S.y
    float fog_start_m = 0.0f;         // distance from camera where fog starts
    Color fog_color;                  // inscattering colour (linear)
    float fog_volumetric = 0.0f;      // 0..1 volumetric scattering strength (light shafts)
    Color fog_albedo;                 // volumetric albedo
    float cloud_coverage = 0.3f;      // 0..1
    float cloud_density = 0.5f;       // 0..1
    Color cloud_color;
    float cloud_speed = 1.0f;         // metres per second drift along +X
    float star_visibility = 0.0f;     // 0..1
    float aurora = 0.0f;              // 0..1 intensity
    Color aurora_color_a;             // lower curtain
    Color aurora_color_b;             // upper curtain
    Vec3 wind = {0.0f, 0.0f, 0.0f};   // m/s, includes gusts
    float gust = 0.0f;                // 0..1 current gust strength (foliage sway)
    float exposure_bias_ev = 0.0f;
    float grade_temperature_k = 6500.0f;
    float grade_tint = 0.0f;          // -1 (green) .. +1 (magenta)
    float grade_saturation = 1.0f;
    float grade_contrast = 1.0f;
    Color grade_gain;                 // multiplier per channel
    Color grade_shadow_tint;          // added to shadows (0 = none)
    Color grade_highlight_tint;       // added to highlights (0 = none)
    float bloom_intensity = 0.5f;
    float bloom_threshold = 1.0f;
    float vignette = 0.3f;            // 0..1
    float grain = 0.0f;               // 0..1
};

struct CameraView {
    Vec3 pos;
    Vec3 target;                    // look-at point; up vector is +Y
    float fov_v_deg = 24.7f;        // vertical field of view
    float focus_distance_m = 16.0f; // DOF focus (distance from camera)
    float aperture_fstop = 2.8f;    // physically based; small numbers = shallow
    float sensor_width_mm = 64.0f;  // large virtual sensor -> miniature look
    float letterbox = 0.0f;         // 0..1 (bars drawn by the UI list; informative here)
    float clip_start_m = 0.1f;
    bool cut = false;               // true on frames where the camera jumped (reset temporal effects)
};

struct EmitterView {
    std::uint32_t id = 0;
    NameId kind = -1;             // "dust", "snow", "embers", "steam", "mist", "petals", "leaves",
                                  // "fireflies", "moths", "smoke", "sparks", "rain", "birds", ...
    Vec3 center;                  // volume box (scene space, axis aligned)
    Vec3 half_extent = {1.0f, 1.0f, 1.0f};
    float rate = 0.0f;            // spawns per second (0 = inactive)
    float lifetime_s = 3.0f;
    float size_m = 0.02f;
    Color color;                  // linear, alpha = opacity
    float emissive = 0.0f;        // nits (embers, fireflies)
    Vec3 velocity;                // base velocity m/s
    float wind_response = 1.0f;   // 0..1 multiplier on SkyView::wind
    std::uint32_t burst = 0;      // extra particles to spawn this frame
};

// Small deterministic CPU particle list for the fallback renderer (instanced quads/spheres).
struct CpuParticle {
    std::uint32_t emitter = 0;    // EmitterView::id
    Vec3 pos;
    float size_m = 0.02f;
    Color color;                  // linear, alpha = opacity
};

struct BeamView {
    std::uint32_t id = 0;
    Vec3 a;
    Vec3 b;
    float width_m = 0.12f;
    Color color;                  // linear
    float intensity = 10.0f;      // nits for the emissive beam material
};

// ---- UI draw list: virtual 1920x1080 canvas, origin top-left, +y down, pixels ----
enum class UiKind : std::uint8_t {
    Rect,       // x,y,w,h filled (thickness 0) or outlined (thickness > 0)
    RoundRect,  // + radius
    Line,       // x,y -> x2,y2, thickness
    Arc,        // centre x,y, radius, a0..a1 degrees (0 = +x, clockwise because y is down), thickness
    Circle,     // centre x,y, radius, filled or outlined
    Image,      // image id in rect x,y,w,h, rotated by angle_deg around its centre, tinted by color
    Text,       // UTF-8 text at x,y (baseline-independent: y is the top of the line box), see align
    ClipPush,   // restrict following commands to rect x,y,w,h (intersected with the current clip)
    ClipPop
};
enum class UiAlign : std::uint8_t { Left, Center, Right };

struct UiCmd {
    UiKind kind = UiKind::Rect;
    float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
    float x2 = 0.0f, y2 = 0.0f;
    float radius = 0.0f;
    float thickness = 0.0f;
    float a0 = 0.0f, a1 = 0.0f;
    float angle_deg = 0.0f;
    Color color;                      // sRGB, straight alpha
    NameId image = -1;
    FontId font = FontId::Ui;
    UiAlign align = UiAlign::Left;    // text: x is the left edge / centre / right edge
    float size_px = 32.0f;            // text em size
    float letter_spacing_px = 0.0f;
    std::uint32_t text_offset = 0;    // into UiList::text
    std::uint32_t text_length = 0;
};

struct UiList {
    std::vector<UiCmd> cmds;          // draw in order (painter's algorithm)
    std::string text;                 // UTF-8 pool referenced by Text commands
    std::string_view text_of(const UiCmd& c) const {
        return std::string_view(text).substr(c.text_offset, c.text_length);
    }
};

// ---- Continuous audio state (one-shots are AudioCmd events) ----
struct AudioLoop {
    std::uint32_t id = 0;             // stable while the loop exists
    NameId sound = -1;
    AudioBus bus = AudioBus::Ambience;
    bool positional = false;
    Vec3 pos;
    float radius_m = 15.0f;           // attenuation radius for positional loops
    float gain = 1.0f;                // linear target gain; the platform ramps over ~0.1 s
    float pitch = 1.0f;
};

struct AudioView {
    NameId music = -1;                // track to play, -1 = silence
    std::uint32_t music_serial = 0;   // changes whenever the track must (re)start from the top
    float music_gain = 1.0f;          // linear, includes fades decided by the core
    std::vector<AudioLoop> loops;     // ambience layers and positional emitters
    float bus_master = 1.0f;          // from Settings
    float bus_music = 1.0f;
    float bus_ambience = 1.0f;
    float bus_sfx = 1.0f;
    Vec3 listener;                    // listener position (scene space)
};

struct FrameView {
    std::uint64_t frame_index = 0;
    std::string chapter;              // chapter id ("" before any load)
    float t = 0.0f;                   // continuous chapter time (hours)
    float hour = 0.0f;                // [0,24)
    bool paused = false;              // pause menu or journal open (world frozen)

    std::uint32_t names_revision = 0;
    std::vector<std::string> names;

    std::uint32_t static_revision = 0;      // increments when statics must be rebuilt
    std::vector<StaticPlacement> statics;   // unchanged between revisions

    std::vector<DynamicInstance> dynamics;
    std::vector<PuppetView> puppets;
    std::vector<PuppetPart> puppet_parts;
    std::vector<LightView> lights;
    SkyView sky;
    CameraView camera;
    std::vector<EmitterView> emitters;
    std::vector<CpuParticle> particles;
    std::vector<BeamView> beams;
    UiList ui;
    AudioView audio;
    std::vector<std::string> debug;   // overlay lines (empty unless the overlay is on)
};

// Returns the name for an id or "" (bounds-checked).
std::string_view name_of(const FrameView& f, NameId id);

}  // namespace st
