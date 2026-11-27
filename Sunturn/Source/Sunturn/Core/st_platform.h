// st_platform.h - everything the platform (Unreal shell, st_sim, previz) hands to the core and
// receives back besides the FrameView. Owner: ARCH. See docs/CORE_ARCHITECTURE.md section 5.
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <string_view>

#include "st_log.h"
#include "st_math.h"

namespace st {

// Reads a whole file below the data root (Content/Sunturn/Data). path uses '/' separators and
// is relative, e.g. "chapters/sandbox.json". Returns false if the file does not exist.
using FileLoader = std::function<bool(std::string_view path, std::string& out_bytes)>;

// Title: letter-spaced capitals; Ui: the serif for everything else set in type; Hand:
// grandfather's hand in the notebook; HandLale (M4, additive): Lale's quick upright hand for
// her closing lines (ART_DIRECTION 10: two different hands). A platform with fewer fonts maps
// a missing one to Hand.
enum class FontId : std::uint8_t { Title, Ui, Hand, HandLale, Count };

// Optional precise text measurement by the platform (Unreal: FSlateFontMeasure). Returns the
// advance width in virtual canvas pixels of utf8 set in font at size_px with the given extra
// letter spacing (px between glyphs). Empty function -> the core's deterministic approximation.
using TextMeasure = std::function<float(FontId font, float size_px, std::string_view utf8, float letter_spacing_px)>;

// Logical buttons. The shell maps keys/gamepad to these by the table of ACTION.md 2.2 (binding
// since 2026-11-27; docs/CORE_STATUS.md "Input" has the full mapping); F1/F2/F5/F9 stay in the
// shell except DebugOverlay which the core also draws.
enum class Button : std::uint8_t {
    Left,         // A / Left arrow / stick left (also menu left)
    Right,        // D / Right arrow / stick right
    Up,           // W / Up / stick up (stairs, doors, menu up)
    Down,         // S / Down / stick down
    Hurry,        // Shift / RT
    Hop,          // legacy alias of Jump (the rail body treats both alike); the shell sends Jump
    Interact,     // keyboard E only: hands first, else the standing fire act (R10); also menu confirm (pad A)
    Companion,    // Q / Y(pad)
    Astrolabe,    // Tab hold / LT hold
    TurnBack,     // LB (astrolabe turn backward while raised)
    TurnForward,  // RB
    Journal,      // N / View(pad): the notebook / journal
    Pause,        // Esc / Start; also menu back
    Back,         // Backspace / B(pad) in menus: menu back, close journal (pad B also sends Hands)
    DebugOverlay, // F1 toggles the overlay drawn by the core
    // ACTION.md 2.2 (M3, additive): polled now, read by the action layer (M3b) later. The core
    // already reads Strike for the fire acts at Lokum and at lamps (kindle, meet; on press) and
    // Hands for the hand interactions; Interact (keyboard E) still does both,
    // hands first. Jump is the action layer's jump (pad A / Space); the rail body treats it like
    // Hop. Cap (pad LB / K / F / right mouse): a tap pinches the hand flame, held 0.6 s within
    // 1.2 m of a lit lamp or Lokum it puts that flame out (the strike never puts out). Strike
    // acts on press. Strike held = Strike in InputState::down (read by M3b).
    Jump,         // A(pad) / Space
    Strike,       // X(pad) / J / left mouse button: fire and contact
    Cap,          // LB(pad) while the astrolabe is lowered / K / F / right mouse button
    Hands,        // B(pad) / E: pick up, open, push, put back (keyboard E = Interact does this too)
    Count
};

constexpr std::uint32_t button_bit(Button b) { return 1u << static_cast<std::uint32_t>(b); }

enum class InputDevice : std::uint8_t { Keyboard, Gamepad };

// Input for one update() call. The platform polls once per rendered frame.
struct InputState {
    float move_x = 0.0f;        // -1..1, analog or digital (A/D, stick X)
    float move_y = 0.0f;        // -1..1, +1 = up (W, stick up)
    float turn = 0.0f;          // -1..1 analog astrolabe turn while raised (stick X / A,D)
    float turn_notches = 0.0f;  // mouse wheel notches since the last update (+ = forward in time)
    std::uint32_t down = 0;     // Button bits held now
    std::uint32_t pressed = 0;  // Button bits that went down since the last update (even if already released)
    InputDevice device = InputDevice::Keyboard;  // last used, selects prompt glyphs
    // Mouse pointer for the menus (M4, additive): position in the virtual 1920x1080 canvas
    // (< 0 = no pointer / hidden) and whether the primary button went down since the last
    // update. The menus select what is under a pointer that moved and activate it on a click.
    float pointer_x = -1.0f;
    float pointer_y = -1.0f;
    bool pointer_click = false;
};

inline bool is_down(const InputState& in, Button b) { return (in.down & button_bit(b)) != 0; }
inline bool was_pressed(const InputState& in, Button b) { return (in.pressed & button_bit(b)) != 0; }
// Menu confirm: keyboard E / Enter (Interact) or pad A (Jump; ACTION 2.2 gives pad A no Interact).
inline bool menu_confirm(const InputState& in) { return was_pressed(in, Button::Interact) || was_pressed(in, Button::Jump); }

// User settings. Persisted inside the save text by the core; the platform only applies them.
struct Settings {
    std::string language = "tr";  // "tr" or "en": every text, and the subtitles of the notebook
    // Language of the notebook's recorded voice ("tr" or "en"). The handwriting on a notebook
    // page is written in this language (what is heard is what is written); when it differs from
    // language, a subtitle line in language appears under the page (DATA_FORMATS 5.13).
    std::string voice_language = "tr";
    bool subtitles = true;        // notebook subtitles when voice_language != language
    std::int32_t quality = 3;     // 1..4 (shell maps to scalability + Lumen)
    float volume_master = 1.0f;   // 0..1
    float volume_music = 0.8f;
    float volume_sfx = 1.0f;
    float volume_ambience = 0.9f;
    float volume_voice = 1.0f;    // the notebook voice-over
    bool on_twos = false;         // puppets animate at 12 fps (off by default since DIRECTION_V2: a film camera)
    bool debug_overlay = false;
    bool safe_mode = false;       // -SunturnSafe: the shell disables enhancement layers (and hour-light cue layers 2-6)
};

// Command-line style overrides from the platform (-SunturnChapter=, -SunturnHour=).
struct LaunchOptions {
    std::string chapter;          // empty = from save / prologue
    float hour = -1.0f;           // < 0 = chapter default
    std::uint64_t seed = 1;       // deterministic seed for st::Rng streams
    bool skip_title = false;      // tests / previz: no title card
};

// Everything the core needs from the platform at init.
struct PlatformHooks {
    FileLoader load_file;         // required
    LogSink log;                  // optional (messages dropped if empty)
    TextMeasure measure_text;     // optional
    // optional: does the platform have this UI image (a notebook sketch, an icon)? Installed as
    // the UI's image query: an image it denies is never sent (no labelled box). Empty: every
    // image is sent and a missing one is the shell's to handle.
    std::function<bool(std::string_view)> has_image;
};

// ---- Events drained once per frame (Game::drain_events) ----

enum class AudioBus : std::uint8_t { Music, Ambience, Sfx, Ui, Voice };  // Voice: the notebook voice-over

// One-shot sound to start now. Continuous sounds (music, ambience, loops) are state in
// FrameView::audio instead.
struct AudioCmd {
    std::string sound;            // audio catalogue id
    AudioBus bus = AudioBus::Sfx;
    bool positional = false;
    Vec3 pos;                     // scene space, when positional
    float gain = 1.0f;            // linear, already includes catalogue base gain and pitch variance
    float pitch = 1.0f;           // playback rate multiplier
};

enum class PlatformCmdKind : std::uint8_t {
    WriteSave,       // text = complete save file contents; write atomically
    ApplyQuality,    // value = 1..4
    Quit,            // the player chose Quit in the pause menu
    ChapterLoaded,   // text = chapter id (informational: e.g. window title, diagnostics)
    Diagnostics      // text = multi-line diagnostics block to append to SunturnDiagnostics.txt
};

struct PlatformCmd {
    PlatformCmdKind kind = PlatformCmdKind::WriteSave;
    std::string text;
    std::int32_t value = 0;
};

}  // namespace st
