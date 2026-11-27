// st_game.cpp - Owner: M3. STUB (ARCH): boots, reports "not implemented" on chapter load,
// produces an empty but valid FrameView.
#include "st_game.h"

#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_log.h"

namespace st {

class GameImpl {
public:
    PlatformHooks hooks;
    Settings settings;
    LaunchOptions launch;
    Log log;
    FrameView frame;
    std::vector<PlatformCmd> platform_cmds;
};

Game::Game() : impl_(std::make_unique<GameImpl>()) {}
Game::~Game() = default;

bool Game::init(const PlatformHooks& hooks, const Settings& defaults, std::string_view, const LaunchOptions& launch) {
    impl_->hooks = hooks;
    impl_->settings = defaults;
    impl_->launch = launch;
    impl_->log.set_sink(hooks.log);
    if (!hooks.load_file) {
        impl_->log.error("Game::init: no file loader");
        return false;
    }
    impl_->log.warn("Game is a stub (M3): nothing will load yet");
    return true;
}

bool Game::load_chapter(std::string_view id) {
    impl_->log.error(std::string("load_chapter(") + std::string(id) + "): not implemented yet (M3 stub)");
    return false;
}

void Game::update(float, const InputState&) { ++impl_->frame.frame_index; }

const FrameView& Game::frame() { return impl_->frame; }

void Game::drain_events(std::vector<AudioCmd>& audio, std::vector<PlatformCmd>& platform) {
    audio.clear();
    platform = std::move(impl_->platform_cmds);
    impl_->platform_cmds.clear();
}

bool Game::reload_data() { return false; }
std::string Game::diagnostics() const { return "Sunturn core: stub build (M3 not integrated)\n"; }
const Settings& Game::settings() const { return impl_->settings; }

float Game::eval(std::string_view, bool* ok, std::string* error) {
    if (ok != nullptr) *ok = false;
    if (error != nullptr) *error = "not implemented yet (M3 stub)";
    return 0.0f;
}

GameProbe Game::probe() const {
    GameProbe p;
    p.chapter = impl_->frame.chapter;
    return p;
}

bool Game::debug_teleport(std::string_view) { return false; }

void Game::set_hour_debug(bool) {}

bool Game::navigate_input(std::string_view, InputState& out_input, bool* arrived) {
    out_input = InputState{};
    if (arrived != nullptr) *arrived = false;
    return false;
}

}  // namespace st
