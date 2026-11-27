// st_ui.h - UI: menus, widgets and layout into the FrameView draw list (virtual 1920x1080).
// Owner: M4. The UI never decides gameplay; it reads UiInput (filled by Game each frame) and
// returns UiOutput (menu choices) to Game.
//
// Widgets: title card, interaction prompt (key glyph + pictogram), picture bubbles, astrolabe
// arc, captions, journal (map with route, sketches, postcards, lenses), pause menu (continue,
// language, quality, sound volume, quit), fade, letterbox, debug overlay.
// Images are referenced by id (NameId through the intern callback): "glyph_kb_e",
// "glyph_pad_x", "icon_<name>", "journal_page", "map_<chapter>", "postcard_<chapter>",
// "sketch_<id>", "lens_<id>", "astrolabe_sun", "astrolabe_moon" ... (CORE_ARCHITECTURE.md
// "UI image ids"; the platform draws a labelled box for missing images).
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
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

enum class MenuScreen : std::uint8_t { None, Pause, Journal };

struct UiBubble {
    Vec2 anchor;                       // canvas px (projected by Game from the speaker)
    std::vector<std::string> icons;    // image ids
    float alpha = 1.0f;
};

// ---- The astrolabe of the hour-light (MECHANIC 2.1, CORE_DELTA 4.3). Hours, not angles: the
// UI maps hours to the rim (24 h circle) itself. No numbers are ever drawn.
struct UiLensSocket {
    std::string lens;                  // lens id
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
    std::int32_t selected = -1;        // -1 = Gok (around the sky hand), else index into sockets
    bool show_selector_glyph = false;  // the up/down glyph until first used
    bool lokum_flame_lit = false;      // Lokum's flame glyph: hollow when out
    float lokum_flame_hour = 0.0f;
    Color lokum_flame_color;           // sRGB band colour
    float notch_hour = -1.0f;          // L3 hint: a notch glows on the arc at this hour (< 0 none)
};
struct UiKindlePrompt {
    bool visible = false;
    Vec2 anchor;                       // canvas px, above Lokum or the lamp
    UiPromptKind kind = UiPromptKind::None;
    Color tint;                        // sRGB: the lens colour (Lens), the flame's band (Meet)
    float hold = 0.0f;                 // put-out hold progress 0..1
};

// ---- The notebook page (DIRECTION_V2 3; DATA_FORMATS 5.13): the only words of the game.
struct UiNotebookLine {
    std::string text;                  // handwriting, in the voice language (resolved by Game)
    float ink = 0.0f;                  // 0..1 how much of the line has been written
    std::string subtitle;              // the same line in the text language when they differ, else ""
    float subtitle_alpha = 0.0f;
};
struct UiNotebook {
    bool visible = false;
    float alpha = 0.0f;                // page fade
    bool lale_hand = false;            // Lale's closing line (her hand) instead of Grandpa's
    std::string sketch;                // image id, "" = none
    std::vector<UiNotebookLine> lines; // lines started so far
    bool can_close = false;            // show the quiet "continue" glyph
};

struct UiJournalChapter {
    std::string id;
    std::string numeral;
    Vec2 map_pos;                      // 0..1 page space
    bool completed = false;
    bool playable = true;
    std::string lens;                  // lens id if collected
};

struct UiInput {
    float dt = 0.0f;
    InputState input;                  // raw input (menus consume it when open)
    bool world_paused = false;
    // title card (Game sets title_t from 0 when the card starts; < 0 = hidden)
    float title_t = -1.0f;
    std::string title_numeral;
    std::string title_place;           // localised
    std::string title_hour;            // "06:05"
    // prompt
    bool prompt_visible = false;
    Vec2 prompt_anchor;                // canvas px
    std::string prompt_icon;           // image id of the pictogram
    PromptKey prompt_key = PromptKey::Interact;
    bool prompt_satisfied = true;      // false: draw the needed item as a thought bubble
    std::string prompt_need_icon;
    float prompt_hold = 0.0f;          // hold progress ring 0..1
    // bubbles
    std::vector<UiBubble> bubbles;
    // astrolabe
    float astrolabe_blend = 0.0f;      // 0 hidden .. 1 fully shown
    float arc_lo = 0.0f;               // chapter arc (continuous hours)
    float arc_hi = 24.0f;
    float t = 12.0f;
    float goal = 12.0f;
    bool sun_up = true;
    // caption
    std::string caption;               // localised, "" = none
    float caption_alpha = 0.0f;
    // hour-light astrolabe, kindle prompt, notebook (the older astrolabe_* fields above stay
    // for the arc-only drawing; the new widgets read these)
    UiAstrolabe astrolabe;
    UiKindlePrompt kindle_prompt;
    UiNotebook notebook;
    std::vector<UiLensSocket> legend;  // the journal's hour legend: every lens, its colour (CORE_DELTA 4.3)
    // overlays
    float fade = 0.0f;
    Color fade_color = {0.0f, 0.0f, 0.0f, 1.0f};
    float letterbox = 0.0f;
    // journal data
    std::vector<UiJournalChapter> journal_chapters;
    std::string current_chapter;
    std::vector<std::string> sketches;
    std::vector<std::string> postcards;
    std::vector<std::string> lenses;
    // settings shown in the pause menu
    Settings settings;
    // debug
    std::vector<std::string> debug_lines;
};

struct UiOutput {
    bool notebook_closed = false;      // the player closed the notebook page (Interact after can_close)
    bool resume = false;
    bool quit = false;
    bool settings_changed = false;     // settings below differ from the input settings
    Settings settings;
    MenuScreen screen = MenuScreen::None;
    bool blocks_world = false;         // a menu is open: Game freezes the world
};

class Ui {
public:
    void init(const Loc* loc, const TextMeasurer* measurer);
    // intern maps an image id to a FrameView NameId (stable for the chapter).
    void build(const UiInput& in, UiList& out, UiOutput& result, const std::function<NameId(std::string_view)>& intern);
    MenuScreen screen() const { return screen_; }
    void open(MenuScreen s);

private:
    const Loc* loc_ = nullptr;
    const TextMeasurer* measurer_ = nullptr;
    MenuScreen screen_ = MenuScreen::None;
    std::int32_t cursor_ = 0;
    std::int32_t journal_tab_ = 0;
    float menu_alpha_ = 0.0f;
    float prompt_alpha_ = 0.0f;
    float astrolabe_needle_ = 0.0f;
};

// Pure layout helpers (testable): append commands to a list.
void ui_rect(UiList& out, float x, float y, float w, float h, Color c);
void ui_round_rect(UiList& out, float x, float y, float w, float h, float radius, Color c, float thickness);
void ui_line(UiList& out, float x0, float y0, float x1, float y1, float thickness, Color c);
void ui_arc(UiList& out, float cx, float cy, float radius, float a0, float a1, float thickness, Color c);
void ui_circle(UiList& out, float cx, float cy, float radius, Color c, float thickness);
void ui_image(UiList& out, NameId image, float x, float y, float w, float h, Color tint, float angle_deg);
void ui_text(UiList& out, std::string_view utf8, FontId font, float size_px, float x, float y, UiAlign align, Color c,
             float letter_spacing_px);

}  // namespace st
