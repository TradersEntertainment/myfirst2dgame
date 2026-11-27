// st_frame_dump.cpp - Owner: ARCH.
#include "st_frame_dump.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

#include "st_frame.h"
#include "st_json.h"

namespace st {

std::string_view name_of(const FrameView& f, NameId id) {
    if (id < 0 || static_cast<std::size_t>(id) >= f.names.size()) return std::string_view();
    return f.names[static_cast<std::size_t>(id)];
}

namespace {

void v3(json::Writer& w, std::string_view k, Vec3 v) {
    const float a[3] = {v.x, v.y, v.z};
    w.kv_floats(k, a, 3);
}
void q4(json::Writer& w, std::string_view k, Quat q) {
    const float a[4] = {q.x, q.y, q.z, q.w};
    w.kv_floats(k, a, 4);
}
void c3(json::Writer& w, std::string_view k, Color c) {
    const float a[3] = {c.r, c.g, c.b};
    w.kv_floats(k, a, 3);
}
void c4(json::Writer& w, std::string_view k, Color c) {
    const float a[4] = {c.r, c.g, c.b, c.a};
    w.kv_floats(k, a, 4);
}
void xform(json::Writer& w, const Xform& x) {
    v3(w, "p", x.pos);
    q4(w, "q", x.rot);
    v3(w, "s", x.scale);
}
void f(json::Writer& w, std::string_view k, float v) { w.kv(k, static_cast<double>(v)); }

std::string_view layer_name(Layer l) {
    switch (l) {
        case Layer::Fore: return "fore";
        case Layer::Play: return "play";
        case Layer::Close: return "close";
        case Layer::Mid: return "mid";
        case Layer::Distant: return "distant";
    }
    return "play";
}

std::string_view bus_name(AudioBus b) {
    switch (b) {
        case AudioBus::Music: return "music";
        case AudioBus::Ambience: return "ambience";
        case AudioBus::Sfx: return "sfx";
        case AudioBus::Ui: return "ui";
        case AudioBus::Voice: return "voice";
    }
    return "sfx";
}

std::string_view source_kind_name(HourSourceKind k) {
    switch (k) {
        case HourSourceKind::Lantern: return "lantern";
        case HourSourceKind::Hand: return "hand";
        case HourSourceKind::Prop: return "prop";
        case HourSourceKind::Beam: return "beam";
    }
    return "prop";
}

std::string_view font_name(FontId id) {
    switch (id) {
        case FontId::Title: return "title";
        case FontId::Ui: return "ui";
        case FontId::Hand: return "hand";
        case FontId::HandLale: return "hand_lale";
        case FontId::Count: break;
    }
    return "ui";
}

std::string_view align_name(UiAlign a) {
    switch (a) {
        case UiAlign::Left: return "left";
        case UiAlign::Center: return "center";
        case UiAlign::Right: return "right";
    }
    return "left";
}

void sky(json::Writer& w, const SkyView& s) {
    w.key("sky");
    w.begin_object();
    f(w, "hour", s.hour);
    f(w, "t", s.t);
    v3(w, "sun_dir", s.sun_dir);
    f(w, "sun_elevation_deg", s.sun_elevation_deg);
    f(w, "sun_lux", s.sun_lux);
    c3(w, "sun_color", s.sun_color);
    f(w, "sun_disc_scale", s.sun_disc_scale);
    v3(w, "moon_dir", s.moon_dir);
    f(w, "moon_elevation_deg", s.moon_elevation_deg);
    f(w, "moon_lux", s.moon_lux);
    c3(w, "moon_color", s.moon_color);
    f(w, "moon_phase", s.moon_phase);
    c3(w, "zenith_color", s.zenith_color);
    c3(w, "horizon_color", s.horizon_color);
    f(w, "sky_light_intensity", s.sky_light_intensity);
    c3(w, "sky_light_tint", s.sky_light_tint);
    f(w, "fog_density", s.fog_density);
    f(w, "fog_height_falloff", s.fog_height_falloff);
    f(w, "fog_base_height_m", s.fog_base_height_m);
    f(w, "fog_start_m", s.fog_start_m);
    c3(w, "fog_color", s.fog_color);
    f(w, "fog_volumetric", s.fog_volumetric);
    c3(w, "fog_albedo", s.fog_albedo);
    f(w, "cloud_coverage", s.cloud_coverage);
    f(w, "cloud_density", s.cloud_density);
    c3(w, "cloud_color", s.cloud_color);
    f(w, "cloud_speed", s.cloud_speed);
    f(w, "star_visibility", s.star_visibility);
    f(w, "aurora", s.aurora);
    c3(w, "aurora_color_a", s.aurora_color_a);
    c3(w, "aurora_color_b", s.aurora_color_b);
    v3(w, "wind", s.wind);
    f(w, "gust", s.gust);
    f(w, "exposure_bias_ev", s.exposure_bias_ev);
    f(w, "grade_temperature_k", s.grade_temperature_k);
    f(w, "grade_tint", s.grade_tint);
    f(w, "grade_saturation", s.grade_saturation);
    f(w, "grade_contrast", s.grade_contrast);
    c3(w, "grade_gain", s.grade_gain);
    c3(w, "grade_shadow_tint", s.grade_shadow_tint);
    c3(w, "grade_highlight_tint", s.grade_highlight_tint);
    f(w, "bloom_intensity", s.bloom_intensity);
    f(w, "bloom_threshold", s.bloom_threshold);
    f(w, "vignette", s.vignette);
    f(w, "grain", s.grain);
    w.end_object();
}

void ui_cmds(json::Writer& w, const FrameView& fv) {
    w.key("cmds");
    w.begin_array();
    for (const UiCmd& c : fv.ui.cmds) {
        w.begin_object();
        switch (c.kind) {
            case UiKind::Rect:
            case UiKind::RoundRect:
                w.kv_str("k", c.kind == UiKind::Rect ? "rect" : "round_rect");
                f(w, "x", c.x);
                f(w, "y", c.y);
                f(w, "w", c.w);
                f(w, "h", c.h);
                if (c.kind == UiKind::RoundRect) f(w, "r", c.radius);
                f(w, "th", c.thickness);
                c4(w, "c", c.color);
                break;
            case UiKind::Line:
                w.kv_str("k", "line");
                f(w, "x", c.x);
                f(w, "y", c.y);
                f(w, "x2", c.x2);
                f(w, "y2", c.y2);
                f(w, "th", c.thickness);
                c4(w, "c", c.color);
                break;
            case UiKind::Arc:
            case UiKind::Circle:
                w.kv_str("k", c.kind == UiKind::Arc ? "arc" : "circle");
                f(w, "x", c.x);
                f(w, "y", c.y);
                f(w, "r", c.radius);
                if (c.kind == UiKind::Arc) {
                    f(w, "a0", c.a0);
                    f(w, "a1", c.a1);
                }
                f(w, "th", c.thickness);
                c4(w, "c", c.color);
                break;
            case UiKind::Image:
                w.kv_str("k", "image");
                w.kv_str("img", name_of(fv, c.image));
                f(w, "x", c.x);
                f(w, "y", c.y);
                f(w, "w", c.w);
                f(w, "h", c.h);
                f(w, "ang", c.angle_deg);
                c4(w, "c", c.color);
                break;
            case UiKind::Text:
                w.kv_str("k", "text");
                w.kv_str("s", fv.ui.text_of(c));
                w.kv_str("font", font_name(c.font));
                f(w, "size", c.size_px);
                f(w, "x", c.x);
                f(w, "y", c.y);
                w.kv_str("align", align_name(c.align));
                f(w, "ls", c.letter_spacing_px);
                c4(w, "c", c.color);
                break;
            case UiKind::ClipPush:
                w.kv_str("k", "clip_push");
                f(w, "x", c.x);
                f(w, "y", c.y);
                f(w, "w", c.w);
                f(w, "h", c.h);
                break;
            case UiKind::ClipPop:
                w.kv_str("k", "clip_pop");
                break;
        }
        w.end_object();
    }
    w.end_array();
}

}  // namespace

void dump_ui_json(const FrameView& fv, std::string& out) {
    json::Writer w(out, 3);
    w.begin_object();
    w.kv_int("format", 1);
    w.key("canvas");
    w.begin_array();
    w.value_int(1920);
    w.value_int(1080);
    w.end_array();
    ui_cmds(w, fv);
    w.end_object();
}

void dump_frame_json(const FrameView& fv, const DumpOptions& opt, std::string& out) {
    json::Writer w(out, opt.decimals);
    w.begin_object();
    w.kv_int("format", 1);
    w.kv_int("frame", static_cast<std::int64_t>(fv.frame_index));
    w.kv_str("chapter", fv.chapter);
    f(w, "t", fv.t);
    f(w, "hour", fv.hour);
    w.kv_bool("paused", fv.paused);

    w.kv_int("names_revision", fv.names_revision);
    w.key("names");
    w.begin_array();
    for (const std::string& n : fv.names) w.value_str(n);
    w.end_array();

    w.kv_int("static_revision", fv.static_revision);
    if (opt.include_statics) {
        w.key("statics");
        w.begin_array();
        for (const StaticPlacement& s : fv.statics) {
            w.begin_object();
            w.kv_int("a", s.asset);
            xform(w, s.xform);
            w.kv_str("l", layer_name(s.layer));
            w.kv_bool("sh", s.cast_shadows);
            w.end_object();
        }
        w.end_array();
    }

    w.key("dynamics");
    w.begin_array();
    for (const DynamicInstance& d : fv.dynamics) {
        w.begin_object();
        w.kv_int("id", d.id);
        w.kv_int("a", d.asset);
        xform(w, d.xform);
        w.kv_bool("v", d.visible);
        f(w, "e", d.emissive);
        f(w, "o", d.opacity);
        w.kv_bool("sh", d.cast_shadows);
        if (d.has_tint) c3(w, "tint", d.tint);
        if (d.dressing) w.kv_bool("dr", true);
        w.end_object();
    }
    w.end_array();

    w.key("puppets");
    w.begin_array();
    for (const PuppetView& p : fv.puppets) {
        w.begin_object();
        w.kv_int("id", p.id);
        w.kv_int("rig", p.rig);
        w.kv_bool("v", p.visible);
        v3(w, "root", p.root);
        w.key("parts");
        w.begin_array();
        for (std::uint32_t i = 0; i < p.part_count; ++i) {
            const std::size_t k = static_cast<std::size_t>(p.first_part) + i;
            if (k >= fv.puppet_parts.size()) break;
            const PuppetPart& part = fv.puppet_parts[k];
            w.begin_object();
            w.kv_int("a", part.asset);
            xform(w, part.xform);
            w.kv_bool("v", part.visible);
            f(w, "e", part.emissive);
            if (part.has_tint) c3(w, "tint", part.tint);
            w.end_object();
        }
        w.end_array();
        if (p.joint_count > 0) {
            // one row per rig joint (rig order): [px, py, pz, qx, qy, qz, qw] world transform
            w.key("joints");
            w.begin_array();
            for (std::uint32_t i = 0; i < p.joint_count; ++i) {
                const std::size_t k = static_cast<std::size_t>(p.first_joint) + i;
                if (k >= fv.puppet_joints.size()) break;
                const Xform& x = fv.puppet_joints[k];
                const float row[7] = {x.pos.x, x.pos.y, x.pos.z, x.rot.x, x.rot.y, x.rot.z, x.rot.w};
                w.begin_array();
                for (float v : row) w.value(static_cast<double>(v));
                w.end_array();
            }
            w.end_array();
        }
        w.end_object();
    }
    w.end_array();

    w.key("rigs");
    w.begin_array();
    for (const RigJointsView& r : fv.rigs) {
        w.begin_object();
        w.kv_int("rig", r.rig);
        w.key("joints");
        w.begin_array();
        for (std::uint32_t i = 0; i < r.count; ++i) {
            const std::size_t k = static_cast<std::size_t>(r.first) + i;
            w.value_int(k < fv.rig_joint_names.size() ? fv.rig_joint_names[k] : -1);
        }
        w.end_array();
        w.key("parents");
        w.begin_array();
        for (std::uint32_t i = 0; i < r.count; ++i) {
            const std::size_t k = static_cast<std::size_t>(r.first) + i;
            w.value_int(k < fv.rig_joint_parents.size() ? fv.rig_joint_parents[k] : -1);
        }
        w.end_array();
        w.end_object();
    }
    w.end_array();

    w.key("lights");
    w.begin_array();
    for (const LightView& l : fv.lights) {
        w.begin_object();
        w.kv_int("id", l.id);
        w.kv_str("kind", l.kind == LightKind::Spot ? "spot" : "point");
        v3(w, "p", l.pos);
        v3(w, "d", l.dir);
        c3(w, "c", l.color);
        f(w, "cd", l.intensity_cd);
        f(w, "r", l.radius_m);
        const float cone[2] = {l.inner_cone_deg, l.outer_cone_deg};
        w.kv_floats("cone", cone, 2);
        f(w, "src", l.source_radius_m);
        w.kv_bool("sh", l.shadows);
        if (l.pool != 0) w.kv_int("pool", l.pool);
        if (l.dressing) w.kv_bool("dr", true);
        w.end_object();
    }
    w.end_array();

    sky(w, fv.sky);

    w.key("camera");
    w.begin_object();
    v3(w, "p", fv.camera.pos);
    v3(w, "t", fv.camera.target);
    f(w, "fov", fv.camera.fov_v_deg);
    f(w, "focus", fv.camera.focus_distance_m);
    f(w, "fstop", fv.camera.aperture_fstop);
    f(w, "sensor", fv.camera.sensor_width_mm);
    f(w, "letterbox", fv.camera.letterbox);
    f(w, "clip", fv.camera.clip_start_m);
    w.kv_bool("cut", fv.camera.cut);
    w.end_object();

    w.key("emitters");
    w.begin_array();
    for (const EmitterView& e : fv.emitters) {
        w.begin_object();
        w.kv_int("id", e.id);
        w.kv_int("kind", e.kind);
        v3(w, "c", e.center);
        v3(w, "h", e.half_extent);
        f(w, "rate", e.rate);
        f(w, "life", e.lifetime_s);
        f(w, "size", e.size_m);
        c4(w, "color", e.color);
        f(w, "em", e.emissive);
        v3(w, "vel", e.velocity);
        f(w, "wind", e.wind_response);
        w.kv_int("burst", e.burst);
        w.end_object();
    }
    w.end_array();

    if (opt.include_particles) {
        w.key("particles");
        w.begin_array();
        for (const CpuParticle& p : fv.particles) {
            const float a[9] = {static_cast<float>(p.emitter), p.pos.x, p.pos.y, p.pos.z, p.size_m,
                                p.color.r, p.color.g, p.color.b, p.color.a};
            w.begin_array();
            for (float x : a) w.value(static_cast<double>(x));
            w.end_array();
        }
        w.end_array();
    }

    w.key("beams");
    w.begin_array();
    for (const BeamView& b : fv.beams) {
        w.begin_object();
        w.kv_int("id", b.id);
        v3(w, "a", b.a);
        v3(w, "b", b.b);
        f(w, "w", b.width_m);
        c3(w, "c", b.color);
        f(w, "i", b.intensity);
        w.end_object();
    }
    w.end_array();

    w.key("pools");
    w.begin_array();
    for (const HourPoolView& p : fv.hour_pools) {
        w.begin_object();
        w.kv_int("id", p.id);
        w.kv_str("kind", source_kind_name(p.kind));
        v3(w, "c", p.center);
        f(w, "r", p.reach_m);
        f(w, "h", p.hour);
        w.kv_int("band", p.band);
        c3(w, "tint", p.tint);
        f(w, "str", p.strength);
        f(w, "ans", p.answer);
        w.kv_bool("quiet", p.quiet);
        if (p.kind == HourSourceKind::Beam) v3(w, "b", p.beam_b);
        w.end_object();
    }
    w.end_array();

    w.kv_int("mote_asset", fv.mote_asset);
    w.key("motes");
    w.begin_array();
    for (const MoteView& m : fv.motes) {
        // [pool, band, x, y, z, scale, intensity]
        const float row[7] = {static_cast<float>(m.pool), static_cast<float>(m.band), m.pos.x, m.pos.y, m.pos.z,
                              m.scale, m.intensity};
        w.begin_array();
        for (float v : row) w.value(static_cast<double>(v));
        w.end_array();
    }
    w.end_array();

    w.key("hour_anchors");
    w.begin_array();
    for (const HourAnchorView& a : fv.hour_anchors) {
        w.begin_object();
        w.kv_int("e", a.entity);
        v3(w, "p", a.pos);
        w.kv_int("o", a.owner);
        f(w, "h", a.hour);
        w.kv_int("band", a.band);
        w.end_object();
    }
    w.end_array();

    w.key("feedback");
    w.begin_array();
    for (const FeedbackEvent& e : fv.feedback) {
        w.begin_object();
        w.kv_int("kind", static_cast<std::int64_t>(e.kind));
        f(w, "s", e.strength);
        f(w, "d", e.duration_s);
        v3(w, "p", e.pos);
        w.kv_int("src", e.source);
        w.end_object();
    }
    w.end_array();

    w.key("audio");
    w.begin_object();
    w.kv_int("music", fv.audio.music);
    w.kv_int("serial", fv.audio.music_serial);
    f(w, "gain", fv.audio.music_gain);
    w.key("loops");
    w.begin_array();
    for (const AudioLoop& l : fv.audio.loops) {
        w.begin_object();
        w.kv_int("id", l.id);
        w.kv_int("s", l.sound);
        w.kv_str("bus", bus_name(l.bus));
        w.kv_bool("pos3d", l.positional);
        v3(w, "p", l.pos);
        f(w, "r", l.radius_m);
        f(w, "g", l.gain);
        f(w, "pitch", l.pitch);
        w.end_object();
    }
    w.end_array();
    const float buses[5] = {fv.audio.bus_master, fv.audio.bus_music, fv.audio.bus_ambience, fv.audio.bus_sfx,
                            fv.audio.bus_voice};
    w.kv_floats("bus", buses, 5);
    v3(w, "listener", fv.audio.listener);
    w.end_object();

    if (opt.include_ui) {
        w.key("ui");
        w.begin_object();
        ui_cmds(w, fv);
        w.end_object();
    }

    w.key("debug");
    w.begin_array();
    for (const std::string& d : fv.debug) w.value_str(d);
    w.end_array();
    w.end_object();
}

}  // namespace st
