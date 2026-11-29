// st_breath_show.h - the breath made visible (feel lab pass M, stage M-2 "the spectacle"): the ember ribbon,
// the place's answers, the exhale's answer of the lamps, the heat her body takes from the links, the vault's pole
// bend and whip, and the camera's breath. Brief: docs/handoff/briefs/feel_lab_passM_breath.md (stage M-2);
// design: docs/design/ACTION.md A4, A7.6, A7.7, A7.9, A7.10, 6.3.
//
// Presentation only (A7.12, K7): it reads the breath (Core/st_breath.h), the strike and the world after a lab step
// and keeps its own state; nothing here is read by a rule, an event, a record or a digest. The lab steps it on every
// step (a hit-stop step too: "everything holds but the fire": the motes go on shimmering, nothing moves), so that a
// style switched on mid-run shows the truth at once. Deterministic: its only noise is a hash of the step.
//
// What it shows:
// - The ember ribbon (A7.6): the path of the pole's tip, kept as points that each remember the hour of the flame
//   that shed them (the director's addition: evening amber, morning pale gold; a lamp's hour taken mid-breath
//   colours the ribbon from there on, the older part keeps its own). Drawn as motes along the last `ribbon`
//   metres of that path (0.35 m a link, 2.5 m at most: st_breath's own length). After the exhale it hangs where it
//   was drawn for the breath's hang (0.6 s), then every mote drifts down as a spark and dies on the stone. A capped
//   pole sheds no fire: the trail is a faint grey of the same length, with no glow and no sparks.
// - The place answers (A7.7) at 4, 8, 12, 16, each once a breath: the signs swing one after another outward from
//   her; pigeons lift off the wall's top and wheel out of the frame; the bells stir by themselves; at 16 all of it.
// - The exhale's answer (A7.9, the director's addition): a breath of three links or more ends and the lamps she
//   lit in it swell once, one after another, in the order she lit them.
// - Heat (0 .. 1) for her body: links / 8, eased in; after the exhale it cools over 0.8 s. The exhale's size
//   (A7.9: 1 for 0 to 2 links, 2 for 3 to 5, 3 for 6 and more) and its age.
// - The vault: the pole's bend through the pivot (more when the held jump is judged perfect), the whip at the
//   release (a spring that overshoots straight), a burst of sparks at the tip on a perfect release.
// - The camera (6.3, A7.9; switchable off): the breath dolly (2 % a link from link 3, 4 % at most) and, in a
//   breath of three links or more, the frame rising to hold her apex.
//
// Portable C++17/20 (TECH_SPEC 4.1).
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "Core/st_body.h"     // lint-allow(header): the portable core (see st_feel_lab.h)
#include "Core/st_breath.h"   // lint-allow(header): the portable core (see st_feel_lab.h)
#include "Core/st_math.h"     // lint-allow(header): the portable core (see st_feel_lab.h)
#include "Core/st_strike.h"   // lint-allow(header): the portable core (see st_feel_lab.h)

namespace stdemo {

// Round 2 (the engine's stills: everything that glows burned to white): ONE gain on every glow of the breath's layer
// (the ribbon, its strands, the sparks, the hits' rings and flashes, the exhale), for the next PC round to trial.
constexpr float show_glow_gain = 1.0f;
constexpr std::int32_t show_path_points = 160;   // the tip's path (about 6 m at 0.04 m apart)
constexpr std::int32_t show_max_motes = 74;      // motes drawn along the ribbon (pass O round 2: a thin band of 0.9 m, 0.024 m apart, then a wake of small embers; 4.1 m at link 16)
constexpr std::int32_t show_max_strand = 12;     // pass N: motes of each fine strand beside it (from link 8, 12)
constexpr std::int32_t show_max_hits = 6;        // pass N: hits answered at once (the ring, the struck thing's answer)
constexpr std::int32_t show_hit_glows = 20;      // pass N: glows of one hit (its ring, its flash, its dust)
constexpr std::int32_t show_max_sparks = 48;     // falling sparks (the exhaled ribbon, each link's spit, the bursts)
constexpr std::int32_t show_max_birds = 7;       // the answer's pigeons
constexpr std::int32_t show_streak = 10;         // round 2: the wheel's streak (the tip's last positions)
constexpr std::int32_t show_max_chain = 16;      // lamps remembered in the order she lit them in one breath
constexpr std::int32_t show_trail = 9;          // pass O: the weapon's trail (the tip's last steps: a tenth of a second)
constexpr std::int32_t show_trail_sub = 4;       // glows between two of its points
constexpr std::int32_t show_tongue = 9;          // pass O: glows of the taken flame's tongue along the pole
constexpr std::int32_t show_wave = 7;            // pass O: the landing's wave: glows of each of its two streaks

struct ShowMote {
    st::Vec3 pos;
    float size = 0.05f;
    float r = 1.0f;
    float g = 0.6f;
    float b = 0.3f;
    float intensity = 0.0f;   // 0: hidden
    bool dust = false;        // pass N: a puff of dust, not a light
    float height = 0.0f;      // pass O: a glow's own height (a line of light on the lane); 0: square
};

struct ShowBird {
    st::Vec3 pos;
    float wing = 0.0f;        // the wing beat's phase (radians)
    float dir = 1.0f;         // which way it flies (+x / -x)
    bool on = false;
};

struct BreathShowInput {
    const st::BreathState* breath = nullptr;
    const st::BreathEvents* breath_events = nullptr;    // this step's
    const st::StrikeEvents* strike_events = nullptr;    // this step's
    const st::StrikeState* strike = nullptr;
    const st::StrikeWorld* world = nullptr;
    const st::FeelStrike* numbers = nullptr;
    const st::Collision* collision = nullptr;
    st::Vec2 pole_tip;        // the figure's pole tip (the drawn one)
    st::Vec2 pole_foot;       // pass O: its butt (the drawn one): the taken flame runs down the pole toward it
    bool snap = false;        // pass O: a step of the strike's snap (the press to the contact): its arc leaves the trail
    st::Vec2 feet;
    st::Vec2 vel;
    bool grounded = true;
    bool frozen = false;      // a hit-stop step: everything holds but the fire
    std::uint32_t step = 0;
};

class BreathShow {
public:
    void reset();
    void step(const BreathShowInput& in);

    // ---- read (drawing) ----
    std::int32_t mote_count() const { return mote_count_; }
    const ShowMote& mote(std::int32_t i) const { return motes_[static_cast<std::size_t>(i)]; }
    // Pass N, the hit read with the sound off: for each hit still answering, its glows (the ring that opens from
    // the contact in the hour of the flame she carried, the flash, a bollard's dust): hit_glow(h, j) for j below
    // show_hit_glows (intensity 0: none).
    ShowMote hit_glow(std::int32_t h, std::int32_t j) const;
    // The struck thing's own answer by its kind: how much a lamp's glass flares, a bell's mouth shows, a bollard's
    // cap flashes (0 none .. 1 the top of it).
    float point_flare(std::int32_t point) const;
    std::int32_t hits_shown() const { return hits_shown_; }       // hits answered since reset (measures)
    std::int32_t ribbon_tier() const { return tier_; }            // 0 .. 4: the ribbon's state (links 4, 8, 12, 16)
    std::int32_t exhale_links() const { return exhale_links_; }   // the links of the last exhale
    std::int32_t spark_count() const { return show_max_sparks; }
    // A spark as a mote (intensity 0: none in that slot).
    ShowMote spark(std::int32_t i) const;
    ShowMote spark_tail(std::int32_t i) const;
    // Round 2: the flame's streak as the pole wheels after an exhale (the first strike's wheel): j below show_streak.
    ShowMote streak(std::int32_t j) const;   // round 2: its tail along its velocity (intensity 0: none)
    // The exhale's flash (round 2): a warm pool of light where the breath ended, sized by its links (intensity 0: none).
    ShowMote exhale_glow() const;
    // Pass O: the weapon's trail (the arc the tip drew in its fast steps, gone in a tenth of a second): j below
    // show_trail * show_trail_sub; and the landing's wave along the lane's edge (two streaks running out from her feet,
    // gone in a third of a second): j below 2 * show_wave. Intensity 0: none.
    ShowMote trail(std::int32_t j) const;
    ShowMote wave(std::int32_t j) const;
    // Pass O (item 3, the first strike says what the game is): what her pole takes from a lamp is that lamp's hour. On
    // the contact a tongue of the lamp's flame, in that hour, runs out along the last half metre of the pole and draws
    // back to its tip, where it stays as the pole's ember (j below show_tongue); the lamp dips for a moment and comes
    // back (it gave a copy, it lost nothing): lamp_dip, 0 .. 1.
    ShowMote tongue(std::int32_t j) const;
    float lamp_dip(std::int32_t lamp) const;
    std::int32_t takes_shown() const { return takes_shown_; }
    std::int32_t waves_shown() const { return waves_shown_; }
    const ShowBird& bird(std::int32_t i) const { return birds_[static_cast<std::size_t>(i)]; }
    // The answers' swing added to a sign's or a bell's own (radians); 0 for any other point.
    float point_swing(const st::StrikeWorld& w, std::int32_t point) const;
    // Round 2: the struck thing's jolt (m, added to its hanging point): a lantern, a bell, a sign shudder.
    st::Vec2 point_jolt(std::int32_t point) const;
    // Stage 2 (the kit: a post and a bollard are pieces now, no longer statics): a struck post's iron or a struck
    // bollard rings for the length of its answer (point_flare's: 20 steps), a damped shudder the way the pole went:
    // x (+-1 at its first swing) and y (+-0.4), unit amplitude; the lab scales it (a post's top a few millimetres,
    // a bollard's jolt a little more). (0, 0) for any other point, or after the answer.
    st::Vec2 iron_answer(std::int32_t point) const;
    // The exhale's answer: how much a lamp's flame swells now (0 none .. 1 the top of its swell).
    float lamp_swell(std::int32_t lamp) const;
    float heat() const { return heat_; }
    float ribbon_shown() const { return shown_len_; }          // metres of ribbon drawn this step
    std::int32_t exhale_size() const { return exhale_size_; }  // A7.9: 0 none yet, 1, 2, 3
    std::int32_t exhale_age() const { return exhale_age_; }    // steps since the last exhale
    // The vault: the pole's bend now (m of bow at its middle; negative: the whip past straight), where its butt is
    // planted, and whether this vault is judged perfect so far.
    float pole_bend() const { return bend_; }
    st::Vec2 vault_point() const { return vault_point_; }
    std::int32_t vault_step() const { return vault_step_; }    // 1 .. 32 inside a vault, 0 otherwise
    bool vault_perfect() const { return vault_perfect_; }
    std::int32_t release_age() const { return release_age_; }  // steps since the last vault release (1000: long ago)
    bool release_perfect() const { return release_perfect_; }
    // The camera's breath (6.3): its distance factor (1 .. 1.04) and the frame's rise over her ground (m).
    float camera_dolly() const { return dolly_; }
    float camera_rise() const { return rise_; }
    std::int32_t answers_shown() const { return answers_shown_; }   // answers begun since reset (measures)

private:
    struct PathPoint {
        st::Vec2 at;
        float r = 1.0f;
        float g = 0.6f;
        float b = 0.3f;
        bool grey = false;
        std::int32_t moved = 0;     // pass O round 3: the count of moving (unfrozen) steps when it was kept (the band's age)
    };
    struct Spark {
        st::Vec2 at;
        st::Vec2 v;
        float r = 1.0f;
        float g = 0.6f;
        float b = 0.3f;
        float floor = 0.0f;
        std::int32_t age = 0;
        std::int32_t dead_at = 0;   // the step of its age it touched the stone (0: still falling)
        float fall = 2.6f;          // m/s^2 it falls by (an ember shed by a long ribbon floats: less)
        std::int32_t life = 0;      // pass O round 3: a contact's spark burns out in this many steps (0: it falls to the stone)
        bool on = false;
    };
    struct Hit {
        std::int32_t point = -1;
        std::int32_t kind = 0;      // 0 a lamp's port, 1 a bell, 2 a sign, 3 a bollard, 4 a post's iron
        st::Vec2 at;
        float floor = 0.0f;         // the ground under it (a bollard's dust)
        float side = 1.0f;          // the way the pole was going (+x / -x): a sign kicks that way
        float r = 1.0f;
        float g = 0.8f;
        float b = 0.6f;
        bool lit = true;            // the pole carried a flame (a capped pole's tock is paler)
        std::int32_t age = 0;
        st::Vec2 burst_at;          // pass O round 3: the contact's burst (the point; past it, away from her, if she is close)
        std::int32_t release = -1;  // the age at which its hit-stop let go (-1: not yet)
        bool froze = false;         // a hit-stop step was seen since the contact
        bool on = false;
    };
    void push_path(st::Vec2 at, float r, float g, float b, bool grey);
    void build_motes(const BreathShowInput& in, st::Vec2 head, bool hanging);
    void shed_sparks(const BreathShowInput& in);
    void add_spark(st::Vec2 at, st::Vec2 v, float r, float g, float b, float floor, float fall = 2.6f, std::int32_t life = 0);
    void begin_answer(std::int32_t links, const BreathShowInput& in);
    void begin_hit(const st::StrikeEvent& e, const BreathShowInput& in);
    void add_strand_motes(const BreathShowInput& in, std::int32_t main_count);
    void step_sparks();

    std::array<PathPoint, show_path_points> path_ = {};
    std::int32_t path_head_ = 0;    // index of the newest point
    std::int32_t path_count_ = 0;
    std::int32_t moved_ = 0;        // pass O round 3: moving (unfrozen) steps since reset: the band's clock
    bool hanging_ = false;          // the exhaled ribbon hangs where it was drawn
    bool fallen_ = false;           // pass O round 2: the landing's ribbon fell as embers: nothing more is kept or hung till the next breath
    float hang_len_ = 0.0f;         // its length while it hangs
    std::array<ShowMote, show_max_motes + 2 * show_max_strand> motes_ = {};
    std::int32_t mote_count_ = 0;
    float shown_len_ = 0.0f;
    std::array<Spark, show_max_sparks> sparks_ = {};
    std::int32_t spark_next_ = 0;
    std::array<ShowBird, show_max_birds> birds_ = {};
    std::array<st::Vec2, show_max_birds> bird_v_ = {};
    std::int32_t bird_age_ = 100000;
    std::int32_t sign_age_ = 100000;   // steps since the signs' wave began
    std::int32_t bell_age_ = 100000;
    float sign_from_x_ = 0.0f;         // where she was when the wave began (it runs outward from there)
    std::int32_t answers_shown_ = 0;
    std::array<std::int32_t, show_max_chain> chain_ = {};
    std::int32_t chain_count_ = 0;
    std::array<std::int32_t, show_max_chain> swell_ = {};   // the lamps swelling now, in order
    std::int32_t swell_count_ = 0;
    std::int32_t swell_age_ = 100000;
    std::array<std::int32_t, 64> lamp_hour_ = {};   // each lamp's hour last step (-1 unlit)
    bool lamps_seen_ = false;
    float heat_ = 0.0f;
    float heat_target_ = 0.0f;
    std::int32_t exhale_size_ = 0;
    std::int32_t exhale_age_ = 100000;
    float bend_ = 0.0f;
    float bend_v_ = 0.0f;
    st::Vec2 vault_point_;
    std::int32_t vault_step_ = 0;
    bool vault_perfect_ = false;
    std::int32_t release_age_ = 1000;
    bool release_perfect_ = false;
    float dolly_ = 1.0f;
    float rise_ = 0.0f;
    float rise_v_ = 0.0f;
    float apex_hold_ = 0.0f;
    std::int32_t links_now_ = 0;
    // round 2 (the jury: growth must read, the end must pay off)
    std::int32_t glow_links_ = 0;     // the count the ribbon is drawn for (the breath's now; the ended one's while it hangs)
    std::int32_t link_age_ = 1000;    // steps since the last link (the head flares)
    std::int32_t flash_age_ = 1000;   // steps since the exhale's flash began
    std::int32_t flash_links_ = 0;
    st::Vec2 flash_at_;
    // pass N (the hit and the flow)
    std::array<Hit, show_max_hits> hits_ = {};
    std::int32_t hit_next_ = 0;
    std::int32_t hits_shown_ = 0;
    st::Vec2 last_tip_;               // the pole's tip last step (its travel)
    bool have_tip_ = false;
    std::int32_t tier_ = 0;           // the ribbon's state: 1 from link 4, 2 from 8 (a second strand), 3 from 12 (a third), 4 at 16
    std::int32_t pulse_age_ = 1000;   // steps since a pulse began to run down the ribbon (the answer at 4, 8, 12, 16)
    std::int32_t exhale_links_ = 0;
    float flash_r_ = 1.0f;
    float flash_g_ = 0.5f;
    float flash_b_ = 0.18f;
    // round 2: the wheel's streak
    std::array<st::Vec2, show_streak> streak_ = {};
    std::int32_t streak_n_ = 0;
    float streak_k_ = 0.0f;           // 0 .. 1 how much it shows (the tip's speed, the exhale's age)
    float streak_r_ = 1.0f;
    float streak_g_ = 0.5f;
    float streak_b_ = 0.18f;
    // pass O: the weapon's trail: the tip's positions on the last steps and how fast it went there
    std::array<st::Vec2, show_trail> trail_at_ = {};
    std::array<float, show_trail> trail_k_ = {};     // 0 .. 1: how much of a trail each step leaves (its speed)
    float trail_r_ = 1.0f;
    float trail_g_ = 0.85f;
    float trail_b_ = 0.6f;
    // pass O: the landing that ends a breath: the wave along the lane, the lamps beside her that swell
    bool was_grounded_ = true;
    std::int32_t land_age_ = 100000;  // steps since she came down inside a breath (with a link)
    std::int32_t land_links_ = 0;
    std::int32_t wave_age_ = 100000;  // steps since the wave began
    st::Vec2 wave_at_;
    float wave_size_ = 1.0f;          // 0.35 a small one (one or two links) .. 1
    float wave_r_ = 1.0f;
    float wave_g_ = 0.5f;
    float wave_b_ = 0.18f;
    std::int32_t waves_shown_ = 0;
    std::array<float, 64> wave_lamp_x_ = {};   // each lamp's flame (x), for the wave's swell
    // pass O: the taking of a flame
    std::int32_t take_age_ = 100000;
    std::int32_t take_lamp_ = -1;
    float take_r_ = 1.0f;
    float take_g_ = 0.5f;
    float take_b_ = 0.18f;
    st::Vec2 take_tip_;
    st::Vec2 take_back_;              // from the tip toward her hand along the pole (unit)
    std::int32_t takes_shown_ = 0;
};

}  // namespace stdemo
