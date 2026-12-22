#include "app/hub.hh"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <format>
#include <functional>
#include <optional>
#include <thread>
#include <utility>

#include "app/art_loader.hh"
#include "app/preferences_file.hh"
#include "app/travel.hh"
#include "app/visited.hh"
#include "engine/object.hh"
#include "game/cheats_engine.hh"
#include "game/commander.hh"
#include "game/scene_switch.hh"
#include "game/state_reader.hh"
#include "platform/game_window.hh"
#include "platform/log.hh"
#include "platform/overlay.hh"
#include "platform/user_language.hh"
#include "saves/slots.hh"
#include "story/graph.hh"
#include "story/stage.hh"
#include "ui/window.hh"
#include "util/spsc_queue.hh"
#include "util/triple_buffer.hh"

namespace pukey::app {
namespace {

using Clock = std::chrono::steady_clock;
using i18n::Problem;
using i18n::Translator;
constexpr auto kTickPeriod = std::chrono::milliseconds(100);
constexpr auto kArtPeriod = std::chrono::milliseconds(8);  // while pictures load, the game thread is needed every frame

}  // namespace

struct Hub::Impl {
  // The game thread: reads and changes the game.
  Translator tr;
  game::StateReader reader;
  game::Commander commander{reader};
  Travel travel{commander};
  game::CheatsEngine cheats{reader};
  game::SceneSwitch scene{reader};
  ArtLoader art;
  saves::SlotStore slots{platform::game_save_directory(), platform::data_directory() / "slots"};
  story::StageMachine stages;
  bool copy_before_travel = true;
  Clock::time_point last_read;
  double longest_read = 0;  // milliseconds of the longest read of the game: this is how long the hub held up its frame
  Visited visited{platform::data_directory() / "visited.txt"};
  std::filesystem::path preferences_file = platform::data_directory() / "settings.txt";
  ui::View next;
  bool attached = false;
  Problem attach_problem;

  // The bridge between the threads, without locks.
  util::TripleBuffer<ui::View> views;
  util::SpscQueue<ui::Command, 16> commands;
  util::SpscQueue<std::string, 256> wanted_art;
  util::SpscQueue<LoadedArt, 16> ready_art;
  std::atomic<bool> art_wanted = false;    // there is something to load
  std::atomic<bool> scene_covered = false;  // the menu covers the whole screen
  std::atomic<bool> close_requested = false;
  std::atomic<bool> closed = false;  // the cheats are off, the hub may be unloaded

  // The render thread: draws.
  std::optional<ui::Window> window;
  Clock::time_point last_tick;

  platform::GameWindow game_window;
  platform::Overlay overlay;

  void game_tick() {
    if (closed) return;
    if (close_requested) {
      overlay.return_mouse();
      scene.set_paused(false);
      if (attached) cheats.undo();
      platform::log(std::format("the longest read of the game: {:.1f} ms", longest_read));
      closed = true;
      return;
    }
    if (!attached && !attach()) return;
    update_scene();
    step_art();
    const auto now = Clock::now();
    if (now - last_read < kTickPeriod) return;
    const double since_last = std::chrono::duration<double>(now - std::exchange(last_read, now)).count();
    next.state = reader.read();
    stages.step(next.state, since_last);
    next.stage = stages.stage();
    next.events = stages.events();
    while (auto command = commands.pop()) execute(*command);  // bound: capacity of the queue
    if (travel.active()) {
      if (const auto outcome = travel.step(next.state, reader.moment())) report_arrival(*outcome);
    }
    next.busy = travel.active();
    if (!travel.active()) cheats.step(next.state);
    if (next.state.loaded) visited.update(next.state);
    next.visited = visited.ids();
    views.publish(next);
    longest_read = std::max(longest_read, std::chrono::duration<double, std::milli>(Clock::now() - now).count());
  }

  // Travel waits for real scenes, those are always drawn.
  void update_scene() {
    scene.set_paused(scene_covered && platform::Overlay::is_menu_open() && !travel.active() && !close_requested);
  }

  bool handle_input(unsigned message, unsigned long long w, long long l) {
    const bool taken = overlay.handle_input(message, w, l);
    if (attached && !closed) update_scene();  // the menu has closed: the scene is needed in this very frame, not a tick later
    return taken;
  }

  void step_art() {
    while (auto asset = wanted_art.pop()) art.request(std::move(*asset));  // bound: capacity of the queue
    art.step([this](LoadedArt loaded) { return ready_art.push(std::move(loaded)); });
    art_wanted = !art.idle();
  }

  std::optional<std::pair<std::string, platform::NativeTexture>> next_picture() {
    auto loaded = ready_art.pop();
    if (!loaded) return std::nullopt;
    return std::pair(std::move(loaded->asset), std::move(loaded->texture));
  }

  bool attach() {
    Problem problem = engine::attach();
    attached = !problem;
    if (!attached && problem == attach_problem) return false;
    next.status = i18n::describe(problem, tr);
    platform::log(attached ? "attached to the game" : "engine: " + i18n::describe(problem, Translator{}));
    attach_problem = std::move(problem);
    next.slots = slots.list();
    if (!attached) views.publish(next);
    return attached;
  }

  void execute(const ui::Command& command) {
    using Kind = ui::Command::Kind;
    const std::string& slot = command.argument;
    Problem problem;
    Message success;
    switch (command.kind) {
      case Kind::kSaveSlot:
        problem = slots.save(slot);
        success = [&](const Translator& say) { return say("status.saved", slot); };
        break;
      case Kind::kRestoreSlot:
        problem = slots.restore(slot, tr("slot.before_rollback"));
        if (!problem) problem = commander.reload_save();
        success = [&](const Translator& say) { return say("status.restored", slot); };
        break;
      case Kind::kDeleteSlot:
        problem = slots.remove(slot);
        success = [&](const Translator& say) { return say("status.deleted", slot); };
        break;
      case Kind::kTravel:
        problem = begin_travel(command.argument);
        success = [](const Translator& say) { return std::string(say("status.travelling")); };
        break;
      case Kind::kCheatAction:
        problem = cheats.act(command.action, next.state);
        success = [](const Translator& say) { return std::string(say("status.done")); };
        break;
      case Kind::kPreferences:
        use(command.preferences);
        if (save_preferences(preferences_file, command.preferences)) return;
        problem = {"problem.settings"};
        break;
    }
    report(problem, success);
    next.slots = slots.list();
  }

  void use(const ui::Preferences& preferences) {
    tr = Translator(preferences.language);
    cheats.set(preferences.cheats);
    copy_before_travel = preferences.travel_slot;
  }

  // The player reads the outcome in the chosen language, the log is always in English.
  using Message = std::function<std::string(const Translator&)>;
  void report(const Problem& problem, const Message& success) {
    const auto say = [&](const Translator& language) {
      return problem ? language("status.problem", i18n::describe(problem, language)) : success(language);
    };
    next.status = say(tr);
    ++next.status_number;
    platform::log(say(Translator{}));
  }

  void report_arrival(const Travel::Outcome& outcome) {
    const story::Node& node = *outcome.node;
    report(outcome.problem, [&](const Translator& say) {
      if (!node.checkpoint.script.empty()) return say("status.arrived_scene", say(node.title));
      return say("status.arrived", say(node.title), say(node.checkpoint.then));
    });
  }

  Problem begin_travel(std::string_view node_id) {
    const story::Node* target = story::find_node(node_id);
    if (target == nullptr) return {"problem.unknown_point"};
    if (travel.active()) return {"problem.travel_busy"};
    if (copy_before_travel) {
      if (Problem problem = slots.save_numbered(tr("slot.before_travel"))) return problem;
    }
    platform::log(std::format("a trip to {}", target->id));
    return travel.start(*target, reader.moment());
  }

  void request_tick() {
    const auto now = Clock::now();
    if (now - last_tick < (art_wanted ? kArtPeriod : kTickPeriod)) return;
    last_tick = now;
    game_window.request_tick();
  }
};

Hub::Hub() : impl_(std::make_unique<Impl>()) {}
Hub::~Hub() = default;

bool Hub::start(std::function<void()> request_unload) {
  Impl& hub = *impl_;
  const ui::Preferences preferences = load_preferences(hub.preferences_file, {.language = platform::user_language()});
  hub.use(preferences);
  hub.window.emplace([&hub](ui::Command command) { (void)hub.commands.push(std::move(command)); },
                     std::move(request_unload), preferences);
  if (!hub.game_window.attach([&hub] { hub.game_tick(); },
                              [&hub](unsigned message, unsigned long long w, long long l) {
                                return hub.handle_input(message, w, l);
                              })) {
    platform::log("ERROR: the window of the game was not found");
    return false;
  }
  const std::string problem = hub.overlay.start(
      hub.game_window.handle(),
      {.on_setup = [] { ui::Window::setup(); },
       .on_frame = [&hub] { hub.request_tick(); },
       .on_draw =
           [&hub](ui::Graphics& graphics) {
             hub.window->draw(graphics, hub.views.latest(), platform::Overlay::is_menu_open());
             hub.scene_covered = hub.window->covers_game();
             platform::Overlay::set_menu_key(hub.window->menu_key());
           },
       .on_key = [&hub](int key) { hub.window->press(key); },
       .on_picture_wanted = [&hub](std::string asset) { hub.art_wanted = hub.wanted_art.push(std::move(asset)); },
       .next_picture = [&hub] { return hub.next_picture(); }});
  if (!problem.empty()) platform::log("ERROR: " + problem);
  return problem.empty();
}

// The cheats are taken off by the game thread: nobody else touches its objects. If the game hangs, wait a little
// and leave.
void Hub::stop() {
  constexpr int kMaxWaits = 100;
  impl_->close_requested = true;
  for (int i = 0; i < kMaxWaits && !impl_->closed; ++i) {
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
  }
  impl_->game_window.detach();
  impl_->overlay.stop();
  platform::log("the hub has stopped");
}

}  // namespace pukey::app
