// st_validate_refs.cpp - the chapter's references to data outside it: actor rigs, the clip names
// that actions, schedules, reactions, interactables and rides ask the puppets for, and the loc
// keys of the title card, captions and notebook pages (DATA_FORMATS 6.1). Warnings only while
// placeholders are allowed: at runtime a missing rig becomes the one-joint placeholder and a
// missing clip falls back to "idle". Owner: core fix round (review: no tool checked these).
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_catalog.h"
#include "st_loc.h"
#include "st_rig.h"
#include "st_str.h"
#include "st_validate.h"

namespace st {

namespace {

struct RigEntry {
    std::string id;
    bool ok = false;
    ClipSet clips;
};

class RefChecker {
public:
    RefChecker(const Chapter& c, const FileLoader& loader, const Loc* loc, std::vector<std::string>& warnings)
        : c_(c), loader_(loader), loc_(loc), warnings_(warnings) {}

    // Loads a rig once; warns once when it cannot be read.
    const RigEntry* rig(std::string_view id, std::string_view who) {
        for (const RigEntry& r : rigs_) {
            if (r.id == id) return r.ok ? &r : nullptr;
        }
        rigs_.emplace_back();
        RigEntry& r = rigs_.back();
        r.id = std::string(id);
        Rig scratch;
        std::vector<std::string> errors;
        r.ok = load_puppet_data(loader_, id, scratch, r.clips, errors);
        if (!r.ok) {
            warn(cat({"R1: ", who, ": rig \"", id, "\": ", errors.empty() ? std::string_view("cannot be read") : std::string_view(errors.front())}));
        }
        return r.ok ? &r : nullptr;
    }

    void clip(const RigEntry* r, StrId name, std::string_view where) {
        if (r == nullptr || name == no_str) return;
        const std::string_view n = str_of(c_, name);
        if (n.empty() || r->clips.find(n, std::string_view()) != nullptr) return;
        warn(cat({"R2: ", where, ": clip \"", n, "\" is not in rig \"", r->id, "\"'s clip set (falls back to idle)"}));
    }

    void key(StrId k, std::string_view where) {
        if (loc_ == nullptr || k == no_str) return;
        const std::string_view s = str_of(c_, k);
        if (s.empty() || loc_->has(s, "tr")) return;
        warn(cat({"R3: ", where, ": loc key \"", s, "\" is not in loc/tr.json"}));
    }

private:
    void warn(std::string msg) {
        for (const std::string& w : warnings_) {
            if (w == msg) return;
        }
        warnings_.push_back(std::move(msg));
    }
    const Chapter& c_;
    const FileLoader& loader_;
    const Loc* loc_;
    std::vector<std::string>& warnings_;
    std::vector<RigEntry> rigs_;
};

}  // namespace

void check_chapter_references(const Chapter& c, const Catalog& catalog, const FileLoader& loader, const Loc* loc,
                              std::vector<std::string>& warnings) {
    if (!loader) return;
    RefChecker k(c, loader, loc, warnings);
    const GameInfo& g = catalog.game();
    const std::string_view lale_id = g.player.rig.empty() ? std::string_view("stick") : std::string_view(g.player.rig);
    const std::string_view lokum_id = g.companion.rig.empty() ? std::string_view("stick") : std::string_view(g.companion.rig);
    // the rigs live in a vector that grows while they load: every rig is loaded first, the
    // pointers are taken after that (no load happens later)
    (void)k.rig(lale_id, "the player");
    (void)k.rig(lokum_id, "the companion");
    std::vector<std::string> actor_where(c.actors.size());
    for (std::size_t i = 0; i < c.actors.size(); ++i) actor_where[i] = cat({"actor \"", c.actors[i].id, "\""});
    auto actor_rig = [&](Index a) -> const RigEntry* {
        if (a < 0 || static_cast<std::size_t>(a) >= c.actors.size()) return nullptr;
        const ActorSpec& as = c.actors[static_cast<std::size_t>(a)];
        if (as.rig == no_str) return nullptr;
        return k.rig(str_of(c, as.rig), actor_where[static_cast<std::size_t>(a)]);
    };
    // load every rig first (so that the pointers below stay valid: no load after this loop)
    for (std::size_t i = 0; i < c.actors.size(); ++i) (void)actor_rig(static_cast<Index>(i));
    const RigEntry* lale = k.rig(lale_id, "the player");
    const RigEntry* lokum = k.rig(lokum_id, "the companion");
    for (std::size_t i = 0; i < c.actors.size(); ++i) {
        const ActorSpec& as = c.actors[i];
        const RigEntry* r = actor_rig(static_cast<Index>(i));
        const std::string& w = actor_where[i];
        for (StrId s : as.idle) k.clip(r, s, cat({w, " idle"}));
        for (std::size_t e = 0; e < as.schedule.size(); ++e) {
            const ScheduleEntry& se = as.schedule[e];
            const std::string where = cat({w, " schedule ", fmt_int(static_cast<std::int64_t>(e))});
            k.clip(r, se.clip, where);
            for (StrId s : se.idle) k.clip(r, s, where);
        }
        for (const Reaction& re : as.reactions) k.clip(r, re.clip, cat({w, " reaction"}));
    }
    for (const InteractableSpec& is : c.interactables) k.clip(lale, is.clip, cat({"interactable \"", is.id, "\""}));
    for (const Ride& rd : c.rides) {
        k.clip(lale, rd.lale_clip, cat({"ride \"", rd.id, "\" lale_clip"}));
        k.clip(lokum, rd.lokum_clip, cat({"ride \"", rd.id, "\" lokum_clip"}));
    }
    for (const Action& a : c.actions) {
        const std::string where = cat({"action ", action_name(a.kind), " (line ", fmt_int(static_cast<std::int64_t>(a.line)), ")"});
        switch (a.kind) {
            case ActionKind::ActorPlay:
                if (a.target.kind == EntityKind::Actor) k.clip(actor_rig(a.target.index), a.name, where);
                break;
            case ActionKind::LalePlay: k.clip(lale, a.name, where); break;
            case ActionKind::LokumPlay: k.clip(lokum, a.name, where); break;
            case ActionKind::Caption: k.key(a.name, where); break;
            default: break;
        }
    }
    k.key(c.meta.title, "meta.title");
    k.key(c.meta.place, "meta.place");
    for (const NotebookPage& pg : c.notebook.pages) {
        for (const NotebookLine& ln : pg.lines) k.key(ln.text, cat({"notebook page \"", pg.id, "\""}));
    }
}

}  // namespace st
