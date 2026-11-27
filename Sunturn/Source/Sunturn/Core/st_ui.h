// st_ui.h - UI: menus, widgets and layout into the FrameView draw list (virtual 1920x1080,
// origin top-left, +y down). Owner: M4. The UI never decides gameplay: it reads UiInput (filled
// by Game each frame) and returns UiOutput (menu choices) to Game.
//
// The look (ART_DIRECTION 10, "the interface as an instrument"): no persistent HUD, no panels,
// no dark boxes behind text, no mascots. Thin brass and engraved hairlines, one serif (font
// Ui; Title for letter-spaced capitals), bone text on the picture with a soft dark halo, the
// notebook on laid paper in two hands (Hand: grandfather, HandLale: Lale). Everything is drawn
// with vector commands and text, so nothing depends on an image asset; images are used only
// where an artist's picture exists (sketches, postcards, the notebook paper), and only when the
// platform says the image exists (set_image_query): a missing image is never drawn as a box.
//
// Widgets: arrival title card, prompts (one or several inputs, keyboard / gamepad glyphs by
// the last used device; a reserved hook for a quiet chain indicator), the kindle prompt over
// Lokum, the astrolabe of the hour-light, the notebook page, captions, the bubble mechanism (a
// small engraved sign), the journal (map, chapter pages, postcards, lenses with the hour
// legend), the pause menu with a quit confirmation, the first-run language choice, fade,
// letterbox and the debug overlay.
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_frame.h"
#include "st_loc.h"
#include "st_math.h"
#include "st_platform.h"
#include "st_text.h"
#include "st_types.h"

namespace st {

constexpr float ui_width = 1920.0f;
constexpr float ui_height = 1080.0f;

// ---- Palette (sRGB, straight alpha; ART_DIRECTION 10) ----
constexpr Color ui_bone = {0.847f, 0.816f, 0.745f, 1.0f};         // #D8D0BE text on the picture
constexpr Color ui_brass = {0.706f, 0.604f, 0.384f, 1.0f};        // #B49A62 engraved lines, glyphs
constexpr Color ui_brass_aged = {0.702f, 0.596f, 0.345f, 1.0f};   // #B39858 the astrolabe's body
constexpr Color ui_brass_bright = {0.886f, 0.788f, 0.541f, 1.0f}; // #E2C98A polished: the chapter's arc
constexpr Color ui_shadow = {0.035f, 0.031f, 0.027f, 1.0f};       // halos and engraving shadows
constexpr Color ui_paper = {0.851f, 0.812f, 0.722f, 1.0f};        // #D9CFB8 laid paper
constexpr Color ui_ink = {0.227f, 0.180f, 0.141f, 1.0f};          // #3A2E24 sepia ink (grandfather)
constexpr Color ui_ink_lale = {0.165f, 0.192f, 0.251f, 1.0f};     // #2A3140 blue-black ink (Lale)
constexpr Color ui_graphite = {0.353f, 0.337f, 0.314f, 1.0f};     // #5A5650 pencil
constexpr Color ui_flame_core = {1.0f, 0.886f, 0.690f, 1.0f};     // #FFE2B0 candle core

Color ui_fade(Color c, float alpha);   // c with its alpha multiplied (clamped 0..1)
// The UI is sRGB; band colours from st_hourlight are linear: convert them with this.
Color ui_from_linear(Color linear);

enum class MenuScreen : std::uint8_t { None, Pause, Journal, Language };

// ---- Inputs and their glyphs ----
// What a prompt asks for. The glyph set comes from the last used device. The bindings are
// ACTION.md 2.2 (signed 2026-11-27): the table is ui_glyph_spec(). Interact is the menu confirm
// (pad A, keyboard E); Strike the fire acts (pad X, keyboard J); Hands the hand interactions
// (pad B, keyboard E); Cap the put-out hold (pad LB, keyboard K).
enum class UiAction : std::uint8_t {
    Move, Jump, Strike, Interact, Companion, Astrolabe, TurnSky, ChooseLight, Hurry, Journal, Pause, Back, Up, Down,
    Hands, Cap, Count
};
enum class GlyphShape : std::uint8_t {
    Key,          // a letter in a ring (E, Q, W ...)
    WideKey,      // a word in a pill (Tab, Esc, Shift)
    KeyPair,      // two letters side by side (A D)
    KeyColumn,    // two letters stacked (W over S)
    SpaceBar,     // a long low bar
    MouseLeft,    // a mouse with the left button marked
    MouseWheel,   // a mouse with the wheel marked
    FaceButton,   // A B X Y in a ring
    Shoulder,     // LB / RB: a flat tab
    Trigger,      // LT / RT: a rounded tab
    ShoulderPair, // LB RB
    Stick,        // the left stick: rings and a dot (b = "v" vertical / "h" horizontal arrows)
    DpadVertical, // the d-pad, up and down marked
    View,         // the View button (two small overlapping frames)
    Menu          // the Menu / Start button (three lines)
};
struct GlyphSpec {
    GlyphShape shape = GlyphShape::Key;
    std::string_view a;
    std::string_view b;
};
GlyphSpec ui_glyph_spec(UiAction action, InputDevice device);

// A reserved hook for a small, quiet chain / combo indicator (DIRECTOR_NOTES 5; GAME_BIBLE:
// no visible count, no score, no meter). Nothing is drawn for it yet: draw_chain_hook() is the
// one place where it will be drawn, next to the controls row.
struct UiChainHook {
    bool active = false;
    std::int32_t count = 0;            // links in the current chain
    float heat = 0.0f;                 // 0..1 how alive the chain is (decays)
};

struct UiPromptEntry {
    UiAction action = UiAction::Interact;
    bool hold = false;                 // "hold" form: a ring that fills
    float hold_progress = 0.0f;        // 0..1
    std::string label;                 // localised short word ("Zıpla"), "" = glyph only
    bool enabled = true;               // false: drawn faint (known but not possible now)
};
struct UiPromptGroup {
    bool visible = false;
    Vec2 anchor;                       // canvas px: the bottom centre of the prompt (above the thing)
    std::vector<UiPromptEntry> entries;
    UiChainHook chain;                 // controls row only
};

// ---- The astrolabe of the hour-light (MECHANIC 2.1, CORE_DELTA 4.3). Hours, not angles: the
// UI maps hours to the rim itself (astrolabe_angle_deg). No numbers are ever drawn.
struct UiLensSocket {
    std::string lens;                  // lens id ("" for a socket of a chapter not in v1)
    float hour = 0.0f;                 // its hour (sockets at 06:05, 08, 10, 12, ... 00)
    bool owned = false;                // owned ones glow in their band colour
    Color color;                       // sRGB band colour
    bool pulse = false;                // L3 hint: this socket pulses
};
enum class UiPromptKind : std::uint8_t { None, Match, Lens, Meet, PutOut, Other };
struct UiAstrolabe {
    float blend = 0.0f;                // 0 hidden .. 1 raised
    float arc_lo = 0.0f;               // the chapter's arc (continuous hours): the rim's bright part
    float arc_hi = 24.0f;
    float sky_t = 12.0f;               // the sky hand
    bool sun_up = true;                // sky hand drawn as sun or moon
    bool turn_locked = false;          // fixed time (P, F before the lantern): the sky hand cannot move
    std::vector<UiLensSocket> sockets; // the twelve sockets (unowned ones too)
    std::int32_t selected = -1;        // -1 = Gök (around the sky hand), else index into sockets
    bool show_selector_glyph = false;  // the up/down glyph until first used
    bool lokum_flame_lit = false;      // Lokum's flame glyph: hollow when out
    float lokum_flame_hour = 0.0f;
    Color lokum_flame_color;           // sRGB band colour
    bool show_lokum_flame = true;      // false: Lokum not in this chapter
    float notch_hour = -1.0f;          // L3 hint: a notch glows on the arc at this hour (< 0 none)
};
struct UiKindlePrompt {
    bool visible = false;
    Vec2 anchor;                       // canvas px, above Lokum or the lamp
    UiPromptKind kind = UiPromptKind::None;
    Color tint;                        // sRGB: the lens colour (Lens), the flame's band (Meet)
    float hold = 0.0f;                 // put-out hold progress 0..1
};

// ---- The notebook page (DIRECTION_V2 3; DATA_FORMATS 5.13; NOTEBOOK.md): the only words.
struct UiNotebookLine {
    std::string text;                  // handwriting, in the voice language (resolved by Game)
    std::string image;                 // a hand-lettered image of the line ("" = set in the hand font)
    float ink = 0.0f;                  // 0..1 how much of the line has been written
    std::string subtitle;              // the same line in the text language when they differ, else ""
    float subtitle_alpha = 0.0f;
};
struct UiNotebook {
    bool visible = false;
    float alpha = 0.0f;                // page fade
    bool lale_hand = false;            // Lale's closing line (her hand) instead of Grandpa's
    std::string page_id;               // seeds the paper's foxing (stable per page)
    std::string heading;               // his ledger heading ("Kapadokya · Şafak · Hıdır" / "Kule Saati"), "" = none
    std::string sketch;                // image id, "" = none
    std::vector<UiNotebookLine> lines; // EVERY line of the page (ink 0 = not yet written): the page is
                                       // laid out once from all of them, so nothing moves as lines appear
    bool can_close = false;            // show the quiet "continue" glyph
};
// Timing helpers for Game (DATA_FORMATS 5.13): a line starts at `at` seconds and is written
// over `ink_s` seconds; its subtitle fades in with it (0.4 s).
float notebook_line_ink(float page_t, float at, float ink_s);
float notebook_subtitle_alpha(float page_t, float at);
// Subtitles appear when the voice language differs from the text language and are on.
bool notebook_needs_subtitle(const Settings& s);
// The voice-over sound of a line: "<stem>_<voice_language>", or "<stem>_tr" when has_sound
// says the first does not exist (Turkish first). Empty stem -> "".
void notebook_voice_sound(std::string_view stem, std::string_view voice_language,
                          const std::function<bool(std::string_view)>& has_sound, std::string& out);

// ---- Journal (the book, J) ----
struct UiJournalChapter {
    std::string id;
    std::string numeral;               // "P", "I" ... "XII", "F"
    std::string place;                 // localised place name
    std::string heading;               // his page heading (localised), "" = none
    float hour = -1.0f;                // the chapter's hour (< 0 none)
    Vec2 map_pos;                      // 0..1 page space (game.json); (0, 0) = on the dial by order
    bool completed = false;
    bool playable = true;
    bool current = false;
    std::string lens;                  // lens id if collected here
    std::string sketch;                // sketch image id ("" none)
    std::string line;                  // Lale's closing line (localised), "" until completed
    bool postcard = false;             // its postcard is in the journal
    std::string postcard_caption;      // localised
};
enum class JournalTab : std::uint8_t { Map, Pages, Postcards, Lenses, Count };

// ---- Everything the UI reads each frame ----
struct UiInput {
    float dt = 0.0f;
    InputState input;                  // raw input (menus consume it when open)
    bool world_paused = false;
    bool allow_menus = true;           // pause and journal may open (not in a cutscene)
    // arrival title card (Game sets title_t from 0 when the card starts; < 0 = hidden)
    float title_t = -1.0f;
    std::string title_numeral;         // "I"
    std::string title_place;           // localised, authored case ("Kapadokya"); set in capitals here
    std::string title_name;            // localised chapter title ("Balonların Vadisi"), optional
    std::string title_hour;            // "06.05" (format_clock)
    // prompts: the world prompt over the focused thing, and a quiet row of several controls
    UiPromptGroup prompt;
    UiPromptGroup controls;            // drawn bottom-centre (anchor ignored)
    // bubbles (mechanism only; nothing is designed around it)
    struct Bubble {
        Vec2 anchor;                   // canvas px (projected by Game from the speaker)
        std::vector<std::string> icons;// image ids
        float alpha = 1.0f;
    };
    std::vector<Bubble> bubbles;
    // caption
    std::string caption;               // localised, "" = none
    float caption_alpha = 0.0f;
    // hour-light: astrolabe, kindle prompt; the notebook
    UiAstrolabe astrolabe;
    UiKindlePrompt kindle_prompt;
    UiNotebook notebook;
    std::vector<UiLensSocket> legend;  // the journal's hour legend: every lens, its colour (CORE_DELTA 4.3)
    // overlays
    float fade = 0.0f;
    Color fade_color = {0.0f, 0.0f, 0.0f, 1.0f};
    float letterbox = 0.0f;            // 0..1 of the 2.39:1 bars
    // journal data
    std::vector<UiJournalChapter> journal_chapters;
    // settings shown in the pause menu
    Settings settings;
    std::string chapter_numeral;       // shown quietly in the pause menu
    std::string chapter_place;
    // debug
    std::vector<std::string> debug_lines;
};

struct UiOutput {
    bool notebook_closed = false;      // the player closed the notebook page (Interact after can_close)
    bool resume = false;
    bool quit = false;
    bool settings_changed = false;     // settings below differ from the input settings
    bool language_chosen = false;      // the first-run choice was confirmed (settings.language set)
    Settings settings;
    MenuScreen screen = MenuScreen::None;
    bool blocks_world = false;         // a menu is open: Game freezes the world
};

// ---- Geometry of the astrolabe (pure; tested) ----
// The 24 h rim: midnight at the bottom, 06:00 left, noon at the top, 18:00 right; hours run
// clockwise on screen. Angle in degrees, 0 = +x, clockwise (y down), in [0, 360).
float astrolabe_angle_deg(float hour);
Vec2 astrolabe_point(Vec2 centre, float radius, float hour);
// The chapter's arc [lo, hi] in continuous hours (lo > hi is read as crossing midnight):
// start angle and clockwise sweep in degrees, sweep in [0, 360].
void astrolabe_arc_angles(float lo, float hi, float& a0, float& sweep);
// Wrap-aware: is hour h on the arc [lo, hi]?
bool astrolabe_arc_contains(float lo, float hi, float h);
struct AstrolabeLayout {
    Vec2 centre;
    float arc_r = 0.0f;                // the inner brass arc (the sky hand runs on it)
    float rim_r = 0.0f;                // the 24 h rim ring = arc_r + 26 (CORE_DELTA 4.3)
    float socket_r = 9.0f;
    float selector_r = 15.0f;
    float scale = 1.0f;
    float alpha = 1.0f;
};
// Bottom-left, about 30 % of the screen height when raised; blend slides and fades it in.
AstrolabeLayout astrolabe_layout(float blend);

// ---- Drawing context and widgets (free functions: the preview tool and tests call them) ----
using ImageIntern = std::function<NameId(std::string_view)>;
using ImageQuery = std::function<bool(std::string_view)>;

struct UiCtx {
    UiList* out = nullptr;
    const TextMeasurer* measure = nullptr;
    const Loc* loc = nullptr;              // may be null (keys are shown as [key])
    const ImageIntern* intern = nullptr;   // may be null (images are skipped)
    const ImageQuery* has_image = nullptr; // null: every image is assumed to exist
    InputDevice device = InputDevice::Keyboard;
    std::string_view lang = "tr";          // text language (letter case of titles)
    float time = 0.0f;                     // seconds, for pulses and breathing (deterministic)
    std::vector<TextLine>* lines = nullptr;// scratch for wrapping (may be null)
    std::string* scratch = nullptr;        // scratch string (may be null)
};

// Text with the soft dark halo of ART_DIRECTION 10 (no box). strength 0 = plain text.
void ui_text_halo(UiCtx& c, std::string_view utf8, FontId font, float size_px, float x, float y, UiAlign align, Color color,
                  float letter_spacing_px, float strength);
// Wrapped text, top-left at (x, y) for Left (centre x for Center); returns the height used.
float ui_text_block(UiCtx& c, std::string_view utf8, FontId font, float size_px, float x, float y, float max_width,
                    UiAlign align, Color color, float halo, float line_height_px);

float ui_glyph_width(const GlyphSpec& g, float size);
// The glyph centred at (cx, cy); size is the ring diameter (28 px nominal). hold < 0: no
// hold ring; else the hold ring fills clockwise from the top.
void draw_glyph(UiCtx& c, const GlyphSpec& g, float cx, float cy, float size, Color color, float alpha, float hold);
void draw_title_card(UiCtx& c, const UiInput& in);
void draw_prompt_group(UiCtx& c, const UiPromptGroup& g, float alpha, bool bottom_row);
void draw_chain_hook(UiCtx& c, const UiChainHook& chain, float x, float y, float alpha);  // reserved: draws nothing yet
void draw_kindle_prompt(UiCtx& c, const UiKindlePrompt& k, float alpha);
// selector_angle / selector_r: the animated selector (Ui smooths it); pass < 0 to place it exactly.
void draw_astrolabe(UiCtx& c, const UiAstrolabe& a, float selector_angle_deg, float selector_radius);
void draw_notebook(UiCtx& c, const UiNotebook& n);
void draw_caption(UiCtx& c, std::string_view text, float alpha);
void draw_bubble(UiCtx& c, const UiInput::Bubble& b);
void draw_letterbox(UiCtx& c, float amount);
void draw_debug(UiCtx& c, const std::vector<std::string>& lines);
// Small drawings shared by the widgets and the journal.
void draw_flame_glyph(UiCtx& c, float cx, float base_y, float height, Color color, bool lit, float alpha);
void draw_sun_disc(UiCtx& c, float cx, float cy, float r, Color color, float alpha);
void draw_moon_disc(UiCtx& c, float cx, float cy, float r, Color color, float alpha);
void draw_lens_bead(UiCtx& c, float cx, float cy, float r, Color glass, bool owned, Color rim, float alpha);

// ---- Menus (pure layout helpers, tested) ----
enum class PauseItem : std::uint8_t {
    Continue, Language, VoiceLanguage, Subtitles, Quality, VolumeMaster, VolumeMusic, VolumeAmbience, VolumeSfx, VolumeVoice,
    Quit, Count
};
constexpr std::int32_t pause_item_count = static_cast<std::int32_t>(PauseItem::Count);
struct UiRect {
    float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
};
bool ui_rect_contains(const UiRect& r, float px, float py);
UiRect pause_item_rect(std::int32_t index);      // hit area of a pause menu row
UiRect pause_slider_rect(std::int32_t index);    // the slider track of a volume row
UiRect confirm_button_rect(std::int32_t index);  // 0 = yes, 1 = no
UiRect language_choice_rect(std::int32_t index); // 0 = Türkçe, 1 = English
UiRect journal_tab_rect(std::int32_t index);
// Applies one left (-1) / right (+1) step to a pause item; returns true if a setting changed.
bool pause_adjust(PauseItem item, std::int32_t dir, Settings& s);

class Ui {
public:
    void init(const Loc* loc, const TextMeasurer* measurer);
    // Images the platform can draw (UI image ids, CORE_ARCHITECTURE 10). Unset: all assumed present.
    void set_image_query(ImageQuery query) { has_image_ = std::move(query); }
    // intern maps an image id to a FrameView NameId (stable for the chapter).
    void build(const UiInput& in, UiList& out, UiOutput& result, const ImageIntern& intern);
    MenuScreen screen() const { return screen_; }
    void open(MenuScreen s);
    std::int32_t cursor() const { return cursor_; }
    bool confirming() const { return confirm_; }
    JournalTab journal_tab() const { return tab_; }
    float time() const { return time_; }

private:
    void handle_menus(const UiInput& in, UiOutput& result);
    void handle_pause(const UiInput& in, UiOutput& result);
    void handle_journal(const UiInput& in, UiOutput& result);
    void handle_language(const UiInput& in, UiOutput& result);
    void draw_pause(UiCtx& c, const UiInput& in, const UiOutput& result);
    void draw_journal(UiCtx& c, const UiInput& in);
    void draw_language(UiCtx& c, const UiInput& in);

    const Loc* loc_ = nullptr;
    const TextMeasurer* measurer_ = nullptr;
    ImageQuery has_image_;
    MenuScreen screen_ = MenuScreen::None;
    std::int32_t cursor_ = 0;
    bool confirm_ = false;
    std::int32_t confirm_cursor_ = 1;      // 1 = "no" by default
    JournalTab tab_ = JournalTab::Map;
    std::int32_t journal_cursor_ = 0;
    float time_ = 0.0f;
    float menu_alpha_ = 0.0f;
    float prompt_alpha_ = 0.0f;
    float controls_alpha_ = 0.0f;
    float kindle_alpha_ = 0.0f;
    UiPromptGroup last_prompt_;            // drawn while fading out
    UiPromptGroup last_controls_;
    UiKindlePrompt last_kindle_;
    float selector_angle_ = -1.0f;
    float selector_radius_ = -1.0f;
    float last_pointer_x_ = -1.0f;
    float last_pointer_y_ = -1.0f;
    std::vector<TextLine> lines_;
    std::string scratch_;
};

// Pure primitives: append commands to a list.
void ui_rect(UiList& out, float x, float y, float w, float h, Color c);
void ui_rect_outline(UiList& out, float x, float y, float w, float h, Color c, float thickness);
void ui_round_rect(UiList& out, float x, float y, float w, float h, float radius, Color c, float thickness);
void ui_line(UiList& out, float x0, float y0, float x1, float y1, float thickness, Color c);
void ui_arc(UiList& out, float cx, float cy, float radius, float a0, float a1, float thickness, Color c);
void ui_circle(UiList& out, float cx, float cy, float radius, Color c, float thickness);
void ui_image(UiList& out, NameId image, float x, float y, float w, float h, Color tint, float angle_deg);
void ui_text(UiList& out, std::string_view utf8, FontId font, float size_px, float x, float y, UiAlign align, Color c,
             float letter_spacing_px);
void ui_clip_push(UiList& out, float x, float y, float w, float h);
void ui_clip_pop(UiList& out);

}  // namespace st
