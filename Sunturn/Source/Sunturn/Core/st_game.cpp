// st_game.cpp - the facade (TECH_SPEC 4.2): catalogues, localisation, the save, the UI and
// one World per loaded chapter; fixed 1/120 s sub-steps, the FrameView, events, the chapter
// flow (arrival title card, the notebook's opening page, checkpoints, completion, lens grant,
// the postcard moment, the next chapter), hot reload. Owner: M3.
#include "st_game.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_catalog.h"
#include "st_chapter.h"
#include "st_loc.h"
#include "st_log.h"
#include "st_save.h"
#include "st_str.h"
#include "st_text.h"
#include "st_ui.h"
#include "st_validate.h"
#include "st_world.h"

namespace st {

namespace {

constexpr float fixed_step = 1.0f / 120.0f;
constexpr float title_card_s = 5.0f;
constexpr std::int32_t max_substeps = 30;  // 0.25 s

// The twelve sockets of the rim (MECHANIC 2.1): 06:05, 08, 10, 12, 14, 16, 18, 19, 20, 22, 23, 00.
constexpr float socket_hours[12] = {6.083f, 8.0f, 10.0f, 12.0f, 14.0f, 16.0f, 18.0f, 19.0f, 20.0f, 22.0f, 23.0f, 0.0f};

}  // namespace

class GameImpl {
public:
    PlatformHooks hooks;
    Settings settings;
    LaunchOptions launch;
    Log log;
    Catalog catalog;
    Loc loc;
    TextMeasurer measurer;
    Ui ui;
    SaveData save;
    // The chapter outlives its World (the World points into it); both are rebuilt per load.
    std::unique_ptr<Chapter> chapter;
    std::unique_ptr<World> world;
    FrameView frame;
    std::vector<PlatformCmd> platform;
    std::vector<AudioCmd> audio;
    float acc = 0.0f;
    std::uint32_t pending_pressed = 0;
    float pending_notches = 0.0f;
    float title_t = -1.0f;
    bool title_seen = false;
    bool notebook_opened = false;
    bool chapter_has_title = false;
    float since_load = 0.0f;
    bool safe_layers = false;
    bool hour_debug = false;
    GameBodyFactory body_factory;
    bool auto_next = true;
    std::uint32_t load_count = 0;
    std::string chapter_id;
    bool completed = false;
    std::string pending_next;
    std::string last_checkpoint;
    std::vector<Program> watches;
    std::string ui_scratch;

    void write_save() {
        PlatformCmd c;
        c.kind = PlatformCmdKind::WriteSave;
        c.text = save_to_text(save);
        platform.push_back(std::move(c));
    }
    void apply_settings(const Settings& s);
    void build_ui_input(float dt, const InputState& input, UiInput& in);
    UiInput ui_in;  // rebuilt every update, kept for its capacity
    // The camera the UI projects with: the world's camera as it stands when build_ui_input runs
    // (filled there from World::camera), never the last frame() call's - frame() has no side
    // effects, so update() must not depend on whether it was called (review: prompts at -1000
    // in st_sim dumps, a one-frame lag in the shell).
    CameraView ui_cam;
    Vec2 project(Vec3 p) const;
    void after_steps(float dt);
    void on_checkpoint(std::string_view id);
    void on_complete();
    bool load(std::string_view id);
};

// ---------------------------------------------------------------- helpers

Vec2 GameImpl::project(Vec3 p) const {
    const CameraView& cam = ui_cam;
    const Vec3 fwd = normalized(cam.target - cam.pos);
    Vec3 right = normalized(cross(Vec3{0.0f, 1.0f, 0.0f}, fwd));
    if (length(right) < 0.5f) right = {1.0f, 0.0f, 0.0f};
    const Vec3 up = cross(fwd, right);
    const Vec3 d = p - cam.pos;
    const float z = dot(d, fwd);
    if (z <= 0.05f) return Vec2{-1000.0f, -1000.0f};
    const float f = 1.0f / std::tan(0.5f * cam.fov_v_deg * deg_to_rad);
    const float half_h = ui_height * 0.5f;
    return Vec2{ui_width * 0.5f + dot(d, right) / z * f * half_h, half_h - dot(d, up) / z * f * half_h};
}

void GameImpl::apply_settings(const Settings& s) {
    Settings n = s;
    sanitize_settings(n);
    if (n.quality != settings.quality) {
        PlatformCmd c;
        c.kind = PlatformCmdKind::ApplyQuality;
        c.value = n.quality;
        platform.push_back(c);
    }
    settings = n;
    save.settings = n;
    loc.set_language(n.language);
    if (world) world->set_settings(n);
    write_save();
}

namespace {
// Resets a UiInput to its defaults but keeps the capacity of its lists, so that rebuilding it
// every frame does not allocate (CORE_ARCHITECTURE 6: the steady state does not allocate).
void reset_ui_input(UiInput& in) {
    UiInput fresh;
    fresh.prompt.entries.swap(in.prompt.entries);
    fresh.astrolabe.sockets.swap(in.astrolabe.sockets);
    fresh.notebook.lines.swap(in.notebook.lines);
    fresh.bubbles.swap(in.bubbles);
    fresh.legend.swap(in.legend);
    fresh.journal_chapters.swap(in.journal_chapters);
    fresh.debug_lines.swap(in.debug_lines);
    fresh.prompt.entries.clear();
    fresh.astrolabe.sockets.clear();
    // notebook.lines keeps its elements (and their strings): build_ui_input reuses them in place
    fresh.bubbles.clear();
    fresh.legend.clear();
    fresh.journal_chapters.clear();
    fresh.debug_lines.clear();
    for (std::string* keep : {&in.title_numeral, &in.title_place, &in.title_name, &in.title_hour, &in.caption,
                              &in.chapter_numeral, &in.chapter_place, &in.notebook.page_id, &in.notebook.heading,
                              &in.notebook.sketch}) {
        keep->clear();
    }
    fresh.title_numeral.swap(in.title_numeral);
    fresh.title_place.swap(in.title_place);
    fresh.title_name.swap(in.title_name);
    fresh.title_hour.swap(in.title_hour);
    fresh.caption.swap(in.caption);
    fresh.chapter_numeral.swap(in.chapter_numeral);
    fresh.chapter_place.swap(in.chapter_place);
    fresh.notebook.page_id.swap(in.notebook.page_id);
    fresh.notebook.heading.swap(in.notebook.heading);
    fresh.notebook.sketch.swap(in.notebook.sketch);
    in = std::move(fresh);
}
}  // namespace

void GameImpl::build_ui_input(float dt, const InputState& input, UiInput& in) {
    reset_ui_input(in);
    in.dt = dt;
    in.input = input;
    in.settings = settings;
    if (!world || !chapter) return;
    const World& w = *world;
    const Chapter& c = *chapter;
    const HourParams& hp = w.params();
    w.camera.fill(ui_cam);
    in.allow_menus = !w.locked();
    in.world_paused = false;
    // the arrival title card
    in.title_t = title_t;
    in.title_numeral = c.meta.numeral;
    // assign() into strings kept by reset_ui_input: no allocation once warm
    if (c.meta.place != no_str) in.title_place.assign(loc.get(str_of(c, c.meta.place)));
    if (c.meta.title != no_str) in.title_name.assign(loc.get(str_of(c, c.meta.title)));
    format_clock(c.time.goal, settings.language, in.title_hour);
    in.chapter_numeral = c.meta.numeral;
    in.chapter_place.assign(in.title_place);
    // the world prompt over the focused thing (hands first, then Up, then Q)
    const Focus* f = nullptr;
    UiAction act = UiAction::Hands;  // ACTION 2.2: pad B, keyboard E
    if (w.hands_focus().kind != FocusKind::None) f = &w.hands_focus();
    else if (w.up_focus().kind != FocusKind::None) {
        f = &w.up_focus();
        act = UiAction::Up;
    } else if (w.companion_focus().kind != FocusKind::None) {
        f = &w.companion_focus();
        act = UiAction::Companion;
    }
    if (f != nullptr && !w.locked()) {
        in.prompt.visible = true;
        in.prompt.anchor = project(f->pos);
        UiPromptEntry e;
        e.action = act;
        e.enabled = f->satisfied;
        e.hold = f->hold_progress > 0.0f;
        e.hold_progress = f->hold_progress;
        in.prompt.entries.push_back(e);
    }
    // the kindle prompt (R10): a match, a lens in its colour, a meet or a put out. Shown beside
    // the world prompt whenever the fire focus is set: since ACTION 2.2 the strike (X / J) and
    // the hands (B / E) are different buttons, so the two prompts never compete for one key
    // (review: the kindle prompt hidden at a paw spot, where the slice kindles Lokum).
    const Focus& ff = w.fire_focus();
    if (ff.kind != FocusKind::None && !w.locked()) {
        UiKindlePrompt& k = in.kindle_prompt;
        k.visible = true;
        k.anchor = project(ff.pos);
        k.hold = ff.hold_progress;
        const std::int32_t lokum_lit = w.flames.empty() ? 0 : (w.flames[0].lit ? 1 : 0);
        if (ff.kind == FocusKind::Kindle) {
            if (w.player.mode == PlayerMode::Astrolabe && w.rim.selected >= 0) {
                k.kind = UiPromptKind::Lens;
                if (const LensInfo* li = catalog.lens(w.owned_lenses[static_cast<std::size_t>(w.rim.selected)])) k.tint = li->color;
            } else if (w.player.held_item >= 0 && find_flame(c, EntityRef{EntityKind::Item, w.player.held_item}) >= 0 &&
                       w.player.mode != PlayerMode::Astrolabe &&
                       (lokum_lit != 0 || w.flames[static_cast<std::size_t>(find_flame(c, EntityRef{EntityKind::Item, w.player.held_item}))].lit)) {
                k.kind = UiPromptKind::Meet;
                k.tint = ui_from_linear(hour_band_color(hp, hour_band(hp, w.flames[0].hour)));
            } else {
                k.kind = UiPromptKind::Match;
            }
            if (ff.hold_progress > 0.0f && lokum_lit != 0) k.kind = UiPromptKind::PutOut;
        } else if (ff.kind == FocusKind::Meet) {
            k.kind = ff.hold_progress > 0.0f ? UiPromptKind::PutOut : UiPromptKind::Meet;
        } else {
            k.kind = UiPromptKind::PutOut;
        }
    }
    // the astrolabe (MECHANIC 2.1)
    UiAstrolabe& a = in.astrolabe;
    a.blend = w.time.raise_blend;
    a.arc_lo = w.time_mode == TimeMode::Fixed ? c.time.start : w.time_spec.arc_lo;
    a.arc_hi = w.time_mode == TimeMode::Fixed ? c.time.start : w.time_spec.arc_hi;
    if (w.time_mode == TimeMode::Loop) {
        a.arc_lo = 0.0f;
        a.arc_hi = 24.0f;
    }
    a.sky_t = w.time.t;
    a.sun_up = w.sky_view.sun_elevation_deg > 0.0f;
    a.turn_locked = w.time_mode == TimeMode::Fixed;
    float notch = -1.0f;
    std::string pulse_lens;
    const bool l3 = w.l3_active(&notch, &pulse_lens);
    for (float h : socket_hours) {
        UiLensSocket s;
        s.hour = h;
        for (const LensInfo& li : catalog.game().lenses) {
            if (hour_distance(li.hour, h) < 0.01f && li.id != "test") {
                s.lens = li.id;
                s.color = li.color;
                s.owned = w.has_lens(li.id);
                s.pulse = l3 && li.id == pulse_lens;
                break;
            }
        }
        a.sockets.push_back(s);
    }
    a.selected = -1;
    if (w.rim.selected >= 0) {
        const std::string_view sel = w.rim_selection();
        for (std::size_t i = 0; i < a.sockets.size(); ++i) {
            if (a.sockets[i].lens == sel) a.selected = static_cast<std::int32_t>(i);
        }
    }
    a.show_selector_glyph = !w.rim.selector_used && !w.owned_lenses.empty();
    a.show_lokum_flame = w.lokum_present();
    if (!w.flames.empty()) {
        a.lokum_flame_lit = w.flames[0].lit;
        a.lokum_flame_hour = w.flames[0].hour;
        a.lokum_flame_color = ui_from_linear(hour_band_color(hp, hour_band(hp, w.flames[0].hour)));
    }
    a.notch_hour = l3 ? notch : -1.0f;
    // the notebook page: every line, in the voice language; subtitles in the text language
    if (w.present.notebook_page != no_index) {
        const NotebookPage& pg = c.notebook.pages[static_cast<std::size_t>(w.present.notebook_page)];
        UiNotebook& n = in.notebook;
        n.visible = true;
        n.alpha = clamp01(w.present.notebook_t / 0.4f);
        n.lale_hand = pg.hand == NotebookHand::Lale;
        n.page_id.assign(pg.id);
        n.sketch.assign(pg.sketch == no_str ? std::string_view() : str_of(c, pg.sketch));
        n.can_close = pg.close == NotebookClose::Input && w.notebook_can_close();
        const bool subs = notebook_needs_subtitle(settings);
        // the lines are rebuilt in place every frame: no allocation while a page stays open
        n.lines.resize(pg.lines.size());
        for (std::size_t li = 0; li < pg.lines.size(); ++li) {
            const NotebookLine& ln = pg.lines[li];
            UiNotebookLine& ul = n.lines[li];
            const std::string_view key = str_of(c, ln.text);
            std::string_view txt = loc.find(key, settings.voice_language);
            if (txt.empty()) txt = loc.get(key);
            ul.text.assign(txt);
            ul.image.clear();
            ul.ink = notebook_line_ink(w.present.notebook_t, ln.at, ln.ink);
            ul.subtitle.clear();
            ul.subtitle_alpha = 0.0f;
            if (subs) {
                const std::string_view sub = loc.find(key, settings.language);
                ul.subtitle.assign(sub.empty() ? loc.get(key) : sub);
                ul.subtitle_alpha = notebook_subtitle_alpha(w.present.notebook_t, ln.at);
            }
        }
    } else {
        in.notebook.lines.clear();
    }
    // bubbles (a mechanism only), caption, overlays
    for (const Presentation::Bubble& b : w.present.bubbles) {
        Vec3 p;
        if (!w.entity_position(b.who, p)) continue;
        UiInput::Bubble ub;
        ub.anchor = project(p + Vec3{0.0f, 1.9f, 0.0f});
        for (std::int32_t k = 0; k < b.icons_count; ++k) {
            const std::size_t idx = static_cast<std::size_t>(b.icons_first + k);
            if (idx < c.str_pool.size()) ub.icons.push_back(cat({"icon_", str_of(c, c.str_pool[idx])}));
        }
        ub.alpha = clamp01(b.left / 0.3f);
        in.bubbles.push_back(std::move(ub));
    }
    if (w.present.caption != no_str) {
        in.caption.assign(loc.get(str_of(c, w.present.caption)));
        const float total = max_of(0.01f, w.present.caption_total);
        const float shown = total - w.present.caption_left;
        in.caption_alpha = clamp01(min_of(shown / 0.4f, w.present.caption_left / 0.4f));
    }
    in.fade = w.present.fade;
    in.fade_color = linear_to_srgb(w.present.fade_color);
    in.letterbox = ui_cam.letterbox;
    // the journal and its hour legend
    for (const LensInfo& li : catalog.game().lenses) {
        if (li.id == "test") continue;
        UiLensSocket s;
        s.lens = li.id;
        s.hour = li.hour;
        s.color = li.color;
        s.owned = w.has_lens(li.id);
        in.legend.push_back(s);
    }
    for (const ChapterEntry& ce : catalog.game().chapters) {
        UiJournalChapter j;
        j.id = ce.id;
        j.numeral = ce.numeral;
        j.map_pos = ce.map_pos;
        j.playable = ce.playable;
        j.lens = ce.lens;
        j.current = ce.id == chapter_id;
        for (const std::string& d : save.completed) j.completed = j.completed || d == ce.id;
        for (const std::string& p : save.postcards) j.postcard = j.postcard || p == ce.id;
        in.journal_chapters.push_back(std::move(j));
    }
    if (settings.debug_overlay) {
        in.debug_lines.push_back(cat({"chapter ", chapter_id, "  t ", fmt_num(static_cast<double>(w.time.t), 3), "  hour ",
                                      fmt_num(static_cast<double>(hour_of(w.time.t)), 3)}));
        in.debug_lines.push_back(cat({"pools ", fmt_int(static_cast<std::int64_t>(w.hours.sources().size())), "  anchors ",
                                      fmt_int(static_cast<std::int64_t>(w.hours.anchors().size()))}));
        for (const std::string& l : log.recent()) in.debug_lines.push_back(l);
    }
}

void GameImpl::on_checkpoint(std::string_view id) {
    if (!world) return;
    ChapterSnapshot cs;
    world->make_snapshot(cs);
    save.chapter = chapter_id;
    save.checkpoint = std::string(id);
    save.snapshot = snapshot_to_json(cs);
    last_checkpoint = std::string(id);
    write_save();
}

void GameImpl::on_complete() {
    if (completed || !chapter) return;
    completed = true;
    bool have = false;
    for (const std::string& d : save.completed) have = have || d == chapter_id;
    if (!have) save.completed.push_back(chapter_id);
    if (chapter->meta.lens != no_str) {
        const std::string lens(str_of(*chapter, chapter->meta.lens));
        bool owned = false;
        for (const std::string& l : save.lenses) owned = owned || l == lens;
        if (!owned && !lens.empty() && catalog.lens(lens) != nullptr) save.lenses.push_back(lens);
    }
    // the chapter is done: the next start begins at the next chapter (or the dial)
    save.checkpoint.clear();
    save.snapshot = json::Value::null_value();
    save.chapter = chapter->meta.next;
    write_save();
    if (world->present.journal_open) ui.open(MenuScreen::Journal);  // the postcard moment
    if (auto_next && !chapter->meta.next.empty()) pending_next = chapter->meta.next;
}

void GameImpl::after_steps(float dt) {
    if (!world || !chapter) return;
    Presentation& p = world->present;
    if (p.title_requested) {
        p.title_requested = false;
        if (title_t < 0.0f && !title_seen) {
            title_t = 0.0f;
            title_seen = true;
        }
    }
    for (const std::string& l : p.lenses_granted) {
        bool owned = false;
        for (const std::string& s : save.lenses) owned = owned || s == l;
        if (!owned) save.lenses.push_back(l);
    }
    if (!p.lenses_granted.empty()) {
        p.lenses_granted.clear();
        write_save();
    }
    for (const std::string& s : p.sketches) {
        bool have = false;
        for (const std::string& k : save.sketches) have = have || k == s;
        if (!have) save.sketches.push_back(s);
    }
    p.sketches.clear();
    if (p.postcard) {
        p.postcard = false;
        bool have = false;
        for (const std::string& k : save.postcards) have = have || k == chapter_id;
        if (!have) save.postcards.push_back(chapter_id);
    }
    if (p.checkpoint != no_str) {
        const std::string id(str_of(*chapter, p.checkpoint));
        p.checkpoint = no_str;
        on_checkpoint(id);
    }
    if (p.complete_requested) {
        p.complete_requested = false;
        on_complete();
    }
    // the arrival title card, then the notebook's opening page (DATA_FORMATS 5.13)
    if (title_t >= 0.0f) {
        title_t += dt;
        if (title_t > title_card_s) title_t = -1.0f;
    }
    since_load += dt;
    const Index open = chapter->notebook.open;
    if (!notebook_opened && open >= 0) {
        const bool after_title = title_seen && title_t < 0.0f;
        const bool no_title = !chapter_has_title && since_load >= 0.5f;
        if (after_title || no_title) {
            world->open_notebook(open);
            notebook_opened = true;
        }
    }
}

bool GameImpl::load(std::string_view id_in) {
    std::string target(id_in);
    if (target.empty()) target = !save.chapter.empty() ? save.chapter : catalog.game().first;
    if (target.empty()) {
        log.error("load_chapter: no chapter to load (game.json \"first\" is empty)");
        return false;
    }
    const std::string path = cat({"chapters/", target, ".json"});
    std::string text;
    if (!hooks.load_file || !hooks.load_file(path, text)) {
        log.error(cat({"load_chapter: cannot read ", path}));
        return false;
    }
    std::unique_ptr<Chapter> ch = std::make_unique<Chapter>();
    const LoadResult r = load_chapter_json(path, text, catalog, *ch);
    for (const std::string& w : r.warnings) log.warn(w);
    if (!r.ok) {
        for (const std::string& e : r.errors) log.error(e);
        return false;
    }
    const ValidationReport v = validate_chapter(*ch, catalog);
    for (const std::string& w : v.warnings) log.warn(w);
    if (!v.ok()) {
        for (const std::string& e : v.errors) log.error(e);
        log.error(cat({"load_chapter(", target, "): the validator rejected the chapter"}));
        return false;
    }
    // (the engine's state words are interned by load_chapter_json itself: the Chapter is
    // immutable from here on, CORE_ARCHITECTURE 6)
    WorldConfig cfg;
    cfg.loader = hooks.load_file;
    cfg.seed = launch.seed;
    cfg.owned_lenses = save.lenses;
    cfg.settings = settings;
    cfg.start_hour = launch.hour;
    if (body_factory) {
        const Chapter* cp = ch.get();
        GameBodyFactory bf = body_factory;
        cfg.body_factory = [bf, cp]() { return bf(*cp); };
    }
    std::unique_ptr<World> w = std::make_unique<World>();
    if (!w->init(*ch, catalog, log, cfg)) {
        log.error(cat({"load_chapter(", target, "): the world could not be built"}));
        return false;
    }
    ++load_count;
    w->set_revision_base(load_count * 1000000u);
    w->set_hour_debug(hour_debug);
    if (save.chapter == target && !save.snapshot.is_null()) {
        std::vector<std::string> errors;
        if (!w->restore_snapshot(save.snapshot, errors)) log.warn(cat({"load_chapter(", target, "): the checkpoint was partly restored"}));
        for (const std::string& e : errors) log.warn(e);
        last_checkpoint = save.checkpoint;
    } else {
        save.chapter = target;
        save.checkpoint.clear();
        save.snapshot = json::Value::null_value();
        last_checkpoint.clear();
    }
    world.reset();
    chapter = std::move(ch);
    world = std::move(w);
    chapter_id = target;
    frame.chapter = target;
    frame.statics.clear();
    frame.names.clear();
    title_t = -1.0f;
    title_seen = false;
    notebook_opened = !save.checkpoint.empty();  // a restored checkpoint is past the opening page
    since_load = 0.0f;
    acc = 0.0f;
    completed = false;
    pending_next.clear();
    pending_pressed = 0;
    pending_notches = 0.0f;
    chapter_has_title = false;
    for (const Action& a : chapter->actions) chapter_has_title = chapter_has_title || a.kind == ActionKind::Title;
    PlatformCmd c;
    c.kind = PlatformCmdKind::ChapterLoaded;
    c.text = target;
    platform.push_back(std::move(c));
    return true;
}

// ---------------------------------------------------------------- Game

Game::Game() : impl_(std::make_unique<GameImpl>()) {}
Game::~Game() = default;

bool Game::init(const PlatformHooks& hooks, const Settings& defaults, std::string_view save_text_in, const LaunchOptions& launch) {
    GameImpl& g = *impl_;
    g.hooks = hooks;
    g.settings = defaults;
    g.launch = launch;
    g.log.set_sink(hooks.log);
    if (!hooks.load_file) {
        g.log.error("Game::init: no file loader");
        return false;
    }
    std::vector<std::string> errors;
    std::vector<std::string> warnings;
    g.catalog.load(hooks.load_file, errors, warnings);
    for (const std::string& w : warnings) g.log.warn(w);
    bool game_ok = true;
    for (const std::string& e : errors) {
        g.log.error(e);
        if (contains(e, "game.json")) game_ok = false;
    }
    if (!game_ok) return false;
    for (std::string_view lang : {std::string_view("tr"), std::string_view("en")}) {
        std::string text;
        const std::string path = cat({"loc/", lang, ".json"});
        if (!hooks.load_file(path, text)) {
            g.log.warn(cat({"Game::init: missing ", path}));
            continue;
        }
        std::vector<std::string> le;
        g.loc.load(lang, path, text, le);
        for (const std::string& e : le) g.log.warn(e);
    }
    std::vector<std::string> se;
    if (save_from_text(save_text_in, g.save, se)) {
        g.settings = g.save.settings;
    } else {
        g.save.settings = g.settings;
    }
    for (const std::string& e : se) g.log.warn(e);
    sanitize_settings(g.settings);
    g.save.settings = g.settings;
    g.loc.set_log(&g.log);
    g.loc.set_language(g.settings.language);
    g.measurer.set_callback(hooks.measure_text);
    if (hooks.has_image) g.ui.set_image_query(hooks.has_image);  // CORE_STATUS 4: only existing images are sent
    g.ui.init(&g.loc, &g.measurer);
    if (!g.save.language_chosen) g.ui.open(MenuScreen::Language);
    return true;
}

bool Game::load_chapter(std::string_view id) { return impl_->load(id); }

void Game::update(float dt, const InputState& input) {
    GameImpl& g = *impl_;
    ++g.frame.frame_index;
    float step_dt = (is_finite(dt) && dt > 0.0f) ? min_of(dt, 0.25f) : 0.0f;
    g.frame.feedback.clear();
    if (g.world) g.world->clear_frame_events();
    if (!g.pending_next.empty() && g.ui.screen() == MenuScreen::None) {
        const std::string next = g.pending_next;
        g.pending_next.clear();
        g.load(next);
    }
    g.pending_pressed |= input.pressed;
    g.pending_notches += is_finite(input.turn_notches) ? input.turn_notches : 0.0f;
    // UI first: menus and an open notebook page consume input; a menu freezes the world
    UiInput& ui_in = g.ui_in;  // kept between frames: its lists keep their capacity
    g.build_ui_input(step_dt, input, ui_in);
    UiOutput out;
    auto intern = [&g](std::string_view s) -> NameId { return g.world ? g.world->intern_name(s) : -1; };
    g.ui.build(ui_in, g.frame.ui, out, intern);
    bool consumed = false;
    if (out.language_chosen) {
        g.save.language_chosen = true;
        consumed = true;
        if (!out.settings_changed) g.write_save();
    }
    if (out.settings_changed) g.apply_settings(out.settings);
    if (out.quit) {
        PlatformCmd c;
        c.kind = PlatformCmdKind::Quit;
        g.platform.push_back(c);
    }
    if (out.notebook_closed && g.world) {
        g.world->close_notebook();
        consumed = true;
    }
    if (out.screen != MenuScreen::None || out.blocks_world) consumed = true;
    g.frame.paused = out.blocks_world;
    if (!g.world || out.blocks_world) {
        if (consumed) {
            g.pending_pressed = 0;
            g.pending_notches = 0.0f;
        }
        return;
    }
    if (consumed) {
        g.pending_pressed = 0;
        g.pending_notches = 0.0f;
    }
    g.acc += step_dt;
    std::int32_t n = 0;
    while (g.acc >= fixed_step && n < max_substeps) {
        if (g.world->hold_left() > 0) {
            InputState hin = input;
            hin.pressed = g.pending_pressed;  // the body may buffer them; Game keeps them pending until the first real step
            hin.turn_notches = 0.0f;
            g.world->hold_step(fixed_step, hin);
        } else {
            InputState in = input;
            in.pressed = g.pending_pressed;
            in.turn_notches = g.pending_notches;
            g.pending_pressed = 0;
            g.pending_notches = 0.0f;
            g.world->step(fixed_step, in, true);
            // later sub-steps of this update see the held state only (edges once)
            InputState rest = input;
            rest.pressed = 0;
            rest.turn_notches = 0.0f;
            g.acc -= fixed_step;
            ++n;
            while (g.acc >= fixed_step && n < max_substeps) {
                if (g.world->hold_left() > 0) g.world->hold_step(fixed_step, rest);
                else g.world->step(fixed_step, rest, false);
                g.acc -= fixed_step;
                ++n;
            }
            break;
        }
        g.acc -= fixed_step;
        ++n;
    }
    if (g.acc > fixed_step * 2.0f) g.acc = 0.0f;  // dropped time (a stall) is not caught up
    g.after_steps(step_dt);
}

const FrameView& Game::frame() {
    GameImpl& g = *impl_;
    if (g.world) {
        g.world->fill_frame(g.frame, g.settings.safe_mode || g.safe_layers, g.hour_debug);
        g.frame.chapter = g.chapter_id;
    }
    g.frame.debug.clear();
    if (g.settings.debug_overlay && g.world) {
        g.frame.debug.push_back(cat({"chapter ", g.chapter_id, "  hour ", fmt_num(static_cast<double>(g.frame.hour), 3)}));
    }
    return g.frame;
}

void Game::drain_events(std::vector<AudioCmd>& audio, std::vector<PlatformCmd>& platform) {
    GameImpl& g = *impl_;
    audio.clear();
    if (g.world) g.world->drain_audio(audio);
    platform = std::move(g.platform);
    g.platform.clear();
}

bool Game::reload_data() {
    GameImpl& g = *impl_;
    // F5: catalogues and loc tables are re-read; the chapter restarts at its last checkpoint;
    // the save (progress, settings) is kept.
    Catalog fresh;
    std::vector<std::string> errors;
    std::vector<std::string> warnings;
    fresh.load(g.hooks.load_file, errors, warnings);
    for (const std::string& e : errors) g.log.error(e);
    for (const std::string& w : warnings) g.log.warn(w);
    if (!errors.empty()) return false;
    const std::string id = g.chapter_id;
    g.world.reset();
    g.chapter.reset();
    g.catalog = std::move(fresh);
    g.loc.clear();
    for (std::string_view lang : {std::string_view("tr"), std::string_view("en")}) {
        std::string text;
        const std::string path = cat({"loc/", lang, ".json"});
        if (!g.hooks.load_file(path, text)) continue;
        std::vector<std::string> le;
        g.loc.load(lang, path, text, le);
    }
    g.loc.set_language(g.settings.language);
    if (id.empty()) return true;
    return g.load(id);
}

std::string Game::diagnostics() const {
    const GameImpl& g = *impl_;
    std::string s = "Sunturn core diagnostics\n";
    s += cat({"chapter: ", g.chapter_id.empty() ? std::string("(none)") : g.chapter_id, "\n"});
    if (g.world) {
        const World& w = *g.world;
        s += cat({"t: ", fmt_num(static_cast<double>(w.time.t), 4), "  hour: ", fmt_num(static_cast<double>(hour_of(w.time.t)), 4), "\n"});
        s += cat({"steps: ", fmt_int(static_cast<std::int64_t>(w.step_index)), "  flames lit: "});
        std::int64_t lit = 0;
        for (const FlameState& f : w.flames) lit += f.lit ? 1 : 0;
        s += cat({fmt_int(lit), "  pools: ", fmt_int(static_cast<std::int64_t>(w.hours.sources().size())), "\n"});
        s += cat({"names: ", fmt_int(static_cast<std::int64_t>(g.frame.names.size())), "  dynamics: ",
                  fmt_int(static_cast<std::int64_t>(g.frame.dynamics.size())), "  puppets: ",
                  fmt_int(static_cast<std::int64_t>(g.frame.puppets.size())), "\n"});
    }
    s += cat({"log: ", fmt_int(g.log.error_count()), " errors, ", fmt_int(g.log.warn_count()), " warnings\n"});
    for (const std::string& l : g.log.recent()) s += cat({"  ", l, "\n"});
    return s;
}

const Settings& Game::settings() const { return impl_->settings; }

float Game::eval(std::string_view expr, bool* ok, std::string* error) {
    GameImpl& g = *impl_;
    if (ok != nullptr) *ok = false;
    if (!g.world || !g.chapter) {
        if (error != nullptr) *error = "no chapter loaded";
        return 0.0f;
    }
    Program p;
    CompileError err;
    if (!compile_chapter_expr(*g.chapter, &g.catalog, expr, p, err)) {
        if (error != nullptr) *error = cat({err.message, " (at ", fmt_int(err.offset), ")"});
        return 0.0f;
    }
    EvalContext ctx;
    ctx.vars = g.world->rules.values().data();
    ctx.var_count = g.world->rules.var_count();
    ctx.builtins = g.world->builtins;
    ctx.world = g.world.get();
    if (ok != nullptr) *ok = true;
    return eval_expr(p, ctx);
}

std::int32_t Game::compile_watch(std::string_view expr, std::string* error) {
    GameImpl& g = *impl_;
    if (!g.chapter) return -1;
    Program p;
    CompileError err;
    if (!compile_chapter_expr(*g.chapter, &g.catalog, expr, p, err)) {
        if (error != nullptr) *error = cat({err.message, " (at ", fmt_int(err.offset), ")"});
        return -1;
    }
    g.watches.push_back(std::move(p));
    return static_cast<std::int32_t>(g.watches.size() - 1);
}

float Game::eval_watch(std::int32_t id) const {
    const GameImpl& g = *impl_;
    if (!g.world || id < 0 || static_cast<std::size_t>(id) >= g.watches.size()) return 0.0f;
    EvalContext ctx;
    ctx.vars = g.world->rules.values().data();
    ctx.var_count = g.world->rules.var_count();
    ctx.builtins = g.world->builtins;
    ctx.world = g.world.get();
    return eval_expr(g.watches[static_cast<std::size_t>(id)], ctx);
}

GameProbe Game::probe() const {
    const GameImpl& g = *impl_;
    GameProbe p;
    p.chapter = g.chapter_id;
    p.paused = g.frame.paused;
    if (!g.world || !g.chapter) return p;
    const World& w = *g.world;
    const Chapter& c = *g.chapter;
    p.t = w.time.t;
    p.hour = hour_of(w.time.t);
    p.lale = w.lale_pos();
    p.lokum = w.lokum.world_pos;
    static constexpr std::string_view lale_words[] = {"walk", "astrolabe", "interact", "hold", "kneel", "portal", "ride", "scripted"};
    p.lale_mode = std::string(lale_words[static_cast<std::size_t>(w.player.mode)]);
    static constexpr std::string_view lokum_words[] = {"follow", "pack", "sent", "at_goal", "stay",
                                                       "asleep", "ride", "scripted", "hint_walk", "absent"};
    p.lokum_mode = std::string(lokum_words[static_cast<std::size_t>(w.lokum.mode)]);
    if (w.player.held_item >= 0) {
        p.held_item = c.items[static_cast<std::size_t>(w.player.held_item)].id;
        const std::int32_t f = find_flame(c, EntityRef{EntityKind::Item, w.player.held_item});
        if (f >= 0) {
            const FlameState& fs = w.flames[static_cast<std::size_t>(f)];
            p.held_flame = fs.lit ? fmt_fixed(static_cast<double>(fs.hour), 2) : std::string("out");
        }
    }
    const Focus& hf = w.hands_focus();
    switch (hf.kind) {
        case FocusKind::Interactable: p.focus = c.interactables[static_cast<std::size_t>(hf.index)].id; break;
        case FocusKind::Item: p.focus = c.items[static_cast<std::size_t>(hf.index)].id; break;
        case FocusKind::Slot: p.focus = c.slots[static_cast<std::size_t>(hf.index)].id; break;
        default: break;
    }
    if (p.focus.empty() && w.up_focus().kind == FocusKind::Portal) p.focus = c.portals[static_cast<std::size_t>(w.up_focus().index)].id;
    if (p.focus.empty() && w.companion_focus().kind == FocusKind::Spot) p.focus = c.spots[static_cast<std::size_t>(w.companion_focus().index)].id;
    const Focus& ff = w.fire_focus();
    p.fire_focus_dist = ff.kind == FocusKind::None ? -1.0f : ff.dist;
    if (ff.kind == FocusKind::Kindle) p.fire_focus = "lokum";
    else if (ff.kind == FocusKind::Meet || ff.kind == FocusKind::PutOut) {
        const FlameRef& fr = c.flames[static_cast<std::size_t>(ff.index)];
        if (fr.owner == FlameOwner::Prop) p.fire_focus = c.props[static_cast<std::size_t>(fr.index)].id;
    }
    p.complete = w.complete;
    p.input_locked = w.locked();
    p.lokum_flame_hour = !w.flames.empty() && w.flames[0].lit ? w.flames[0].hour : -1.0f;
    p.lokum_settled = w.lokum.settled;
    p.pools = static_cast<std::int32_t>(w.hours.sources().size());
    p.rim_selection = std::string(w.rim_selection());
    if (w.present.notebook_page != no_index) p.notebook_page = c.notebook.pages[static_cast<std::size_t>(w.present.notebook_page)].id;
    p.lale_speed = length(w.body().velocity());
    p.lale_facing = w.body().facing();
    p.time_velocity = w.time.velocity;
    p.astrolabe_raised = w.time.raised;
    p.kneeling = w.kneel.active;
    p.step_index = w.step_index;
    p.hold_left = w.hold_left();
    p.checkpoint = g.last_checkpoint;
    return p;
}

bool Game::debug_teleport(std::string_view where) {
    GameImpl& g = *impl_;
    if (!g.world || !g.chapter) return false;
    const std::size_t colon = where.find(':');
    if (colon != std::string_view::npos) {
        const EntityRef e = find_entity(*g.chapter, where.substr(0, colon));
        float s = 0.0f;
        if (e.kind != EntityKind::Segment || !parse_float(where.substr(colon + 1), s)) return false;
        const RailPos rp{e.index, s};
        g.world->teleport_lale(g.world->rail.point(rp), g.world->body().facing());
        return true;
    }
    const EntityRef e = find_entity(*g.chapter, where);
    Vec3 p;
    if (!g.world->entity_position(e, p)) return false;
    g.world->teleport_lale(p, g.world->body().facing());
    return true;
}

void Game::set_hour_debug(bool on) {
    impl_->hour_debug = on;
    if (impl_->world) impl_->world->set_hour_debug(on);
}

void Game::request_hold(std::int32_t steps) {
    if (!impl_->world) return;
    impl_->world->request_hold(steps);
    FeedbackEvent e;
    e.kind = FeedbackKind::Hitstop;
    e.strength = 1.0f;
    e.duration_s = static_cast<float>(steps) * fixed_step;
    e.pos = impl_->world->lale_pos();
    impl_->frame.feedback.push_back(e);
}

void Game::set_safe_layers(bool on) { impl_->safe_layers = on; }

void Game::set_body_factory(GameBodyFactory factory) { impl_->body_factory = std::move(factory); }

void Game::set_auto_next(bool on) { impl_->auto_next = on; }

std::string Game::save_text() const { return save_to_text(impl_->save); }

bool Game::navigate_input(std::string_view target, InputState& out_input, bool* arrived) {
    GameImpl& g = *impl_;
    out_input = InputState{};
    if (arrived != nullptr) *arrived = false;
    if (!g.world || !g.chapter) return false;
    const EntityRef e = find_entity(*g.chapter, target);
    Vec3 p;
    float radius = 0.05f;
    if (e.kind == EntityKind::Companion) radius = 0.3f;
    if (e.kind == EntityKind::Interactable) {
        radius = min_of(0.25f, g.chapter->interactables[static_cast<std::size_t>(e.index)].radius * 0.5f);
    }
    if (e.kind == EntityKind::Prop) {
        const std::int32_t f = find_flame(*g.chapter, e);
        if (f > 0) {
            // a flame prop: walk to where she can reach up to its wick
            g.world->flame_point_of(e, p);
            const bool a = g.world->navigate(p - Vec3{0.0f, 1.2f, 0.0f}, 0.15f, out_input);
            if (arrived != nullptr) *arrived = a;
            return true;
        }
    }
    if (!g.world->entity_position(e, p)) return false;
    const bool a = g.world->navigate(p, radius, out_input);
    if (arrived != nullptr) *arrived = a;
    return true;
}

}  // namespace st
