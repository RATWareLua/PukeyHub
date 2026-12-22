// Draws the menu of the hub without the game and saves the frame. Pictures and the frame of the game come from a folder:
// <picture name>.rgba holds the width and the height, 4 bytes each, then RGBA pixels; frame.rgba is the game frame.
// ui_preview.exe <page 0..6, -1: menu closed> <file.bmp> <folder> [action...]
//   click:X:Y   drag:X:Y:X2:Y2   wheel:X:Y:steps   mood:title|bar|toilet|night|cursed|hell|challenge|ending
//   language:en|uk|de-CH   reveal (show every name on the map)
//   wait:frames target:node level:number lives:count drink:drunk:limit (starts a battle)
//   step:battle state   scene:node, as if its script were running   art:how many pictures to give, the rest never come
//   scale:menu size   without:part of the names of pictures the game "does not have"
//   bench:frames, how long the GPU and the CPU work on a frame of the menu
//   in front of the player, in order: shift:level number   drank:amount   earned:coins   lost (a life)   won (a round)
//   fps:frames per second   key:virtual key pressed in the menu; at the end the key of the menu is printed, 0: typing
#include <windows.h>  // ix-lint: allow osapi — a debugging tool, not a part of the DLL

#include <d3d11.h>
#include <dxgi1_6.h>
#include <wrl/client.h>

#include <backends/imgui_impl_dx11.h>
#include <imgui.h>

#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

#include "platform/graphics_dx11.hh"
#include "story/graph.hh"
#include "story/stage.hh"
#include "ui/art.hh"
#include "ui/window.hh"

namespace {

using Microsoft::WRL::ComPtr;
using pukey::game::Place;
constexpr UINT kWidth = 1920;
constexpr UINT kHeight = 1080;

pukey::ui::View sample() {
  pukey::ui::View view;
  auto& s = view.state;
  s.loaded = true;
  s.place = Place::kBattle;
  s.level = 3;
  s.level_wins = 1;
  s.coins = 849;
  s.lives = 1;
  s.max_lives = 3;
  s.alcohol_max = 19;
  s.nights = 1;
  s.won_against_fam = true;
  s.endings = {1, 5, 9, 11};
  s.keys = s.keys_ever = {"KEY_SILVER"};
  s.tips = {"Memo000", "LustSoul", "Memo140"};
  s.unlocked_drinks = {10, 20, 50, 80, 60, 110, 90, 100};
  s.souls = {{"SOULS_SPECIAL_SILVER01", 1}, {"SOULS_UNIQUE_PRIDE04", 1}, {"SOULS_COMMON_GREED05", 3}};
  s.skill_ranks = {{1, 2}, {2, 1}, {8, 1}, {3, 1}, {5, 1}};
  s.hand = {3, 2, 3};
  s.battle = {.active = true, .turn = 4, .fam_rule_gauge = 2, .player = {12, 19}, .fam = {58, 66}};
  s.battle.glasses = {{"Hellquila", 20, 5, 5, 5}, {"Water", 30, -3, -3, -3}, {"Hellspirytus", 40, 9, 9, 9}};
  s.battle.fam_tricks = {{"Chaser", ""}};
  view.slots = {{"before the fork", "22.12 00:40"}, {"before rollback", "22.12 00:31"}};
  view.visited = {"fork", "loss"};
  view.status_number = 1;
  return view;
}

void set_mood(pukey::game::State& s, std::string_view mood) {
  if (mood == "title") s = {};
  if (mood == "bar" || mood == "night" || mood == "cursed" || mood == "femme_away") s.place = Place::kSearchAfterWin;
  if (mood == "toilet") s.place = Place::kSearchAfterLoss;
  if (mood == "cursed") s.souls["SOULS_UNIQUE_ICE01"] = 1;
  if (mood == "hell") s.level = 4;
  if (mood == "femme_away") {
    s.level = s.level_wins = 3;
    s.keys = {"KEY_SILVER", "KEY_GOLD"};
    s.fam_in_room = true;
  }
  if (mood == "challenge") s.level = 5;
  if (mood == "ending") s.running_scripts = {"CS_EVENT_END05_00"};
  for (const auto& node : pukey::story::nodes()) {
    if (mood == "night" && node.id == "night") s.running_scripts = {std::string(node.script)};
  }
  if (mood != "hell" && mood != "challenge") s.battle.active = false;
}

struct Device {
  ComPtr<ID3D11Device> device;
  ComPtr<ID3D11DeviceContext> context;
};

ComPtr<ID3D11Texture2D> load_texture(ID3D11Device* device, const std::string& path, DXGI_FORMAT format) {
  std::ifstream in(path, std::ios::binary);
  UINT size[2] = {};
  if (!in.read(reinterpret_cast<char*>(size), sizeof(size))) return nullptr;
  std::vector<char> pixels(std::size_t{size[0]} * size[1] * 4);
  if (!in.read(pixels.data(), static_cast<std::streamsize>(pixels.size()))) return nullptr;
  const D3D11_TEXTURE2D_DESC desc{size[0], size[1], 1, 1, format, {1, 0}, D3D11_USAGE_DEFAULT,
                                  D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET, 0, 0};
  const D3D11_SUBRESOURCE_DATA data{pixels.data(), size[0] * 4, 0};
  ComPtr<ID3D11Texture2D> texture;
  device->CreateTexture2D(&desc, &data, &texture);
  return texture;
}

void save_bitmap(const char* path, const D3D11_MAPPED_SUBRESOURCE& pixels) {
  BITMAPINFOHEADER info{sizeof(info), static_cast<LONG>(kWidth), -static_cast<LONG>(kHeight), 1, 32, BI_RGB};
  BITMAPFILEHEADER file{0x4D42, sizeof(file) + sizeof(info) + kWidth * kHeight * 4, 0, 0, sizeof(file) + sizeof(info)};
  std::ofstream out(path, std::ios::binary);
  out.write(reinterpret_cast<const char*>(&file), sizeof(file)).write(reinterpret_cast<const char*>(&info), sizeof(info));
  std::vector<unsigned char> row(kWidth * 4);
  for (UINT y = 0; y < kHeight; ++y) {
    const auto* source = static_cast<const unsigned char*>(pixels.pData) + y * pixels.RowPitch;
    for (UINT x = 0; x < kWidth * 4; x += 4) {
      row[x] = source[x + 2];
      row[x + 1] = source[x + 1];
      row[x + 2] = source[x];
    }
    out.write(reinterpret_cast<const char*>(row.data()), kWidth * 4);
  }
}

// GPU time between begin and end. Waits for the answer at once: this is a measurement, not a game.
class GpuTimer {
 public:
  GpuTimer(ID3D11Device* device, ID3D11DeviceContext* context) : context_(context) {
    const D3D11_QUERY_DESC clock{D3D11_QUERY_TIMESTAMP_DISJOINT, 0};
    const D3D11_QUERY_DESC stamp{D3D11_QUERY_TIMESTAMP, 0};
    device->CreateQuery(&clock, &clock_);
    device->CreateQuery(&stamp, &from_);
    device->CreateQuery(&stamp, &to_);
  }
  void begin() {
    context_->Begin(clock_.Get());
    context_->End(from_.Get());
  }
  // Milliseconds; -1: the measurement failed.
  double end() {
    context_->End(to_.Get());
    context_->End(clock_.Get());
    D3D11_QUERY_DATA_TIMESTAMP_DISJOINT clock{};
    UINT64 from = 0;
    UINT64 to = 0;
    wait(clock_.Get(), &clock, sizeof(clock));
    wait(from_.Get(), &from, sizeof(from));
    wait(to_.Get(), &to, sizeof(to));
    return clock.Disjoint || clock.Frequency == 0 ? -1 : 1000.0 * static_cast<double>(to - from) / static_cast<double>(clock.Frequency);
  }

 private:
  void wait(ID3D11Query* query, void* data, UINT size) {
    for (int i = 0; i < 200000 && context_->GetData(query, data, size, 0) != S_OK; ++i) Sleep(0);
  }
  ComPtr<ID3D11DeviceContext> context_;
  ComPtr<ID3D11Query> clock_, from_, to_;
};

// The fastest GPU: the game runs on it too.
ComPtr<IDXGIAdapter> fastest_adapter() {
  ComPtr<IDXGIFactory6> factory;
  ComPtr<IDXGIAdapter> adapter;
  if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory)))) return nullptr;
  factory->EnumAdapterByGpuPreference(0, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&adapter));
  return adapter;
}

void report(const char* what, std::vector<double> times) {
  std::erase_if(times, [](double time) { return time < 0; });
  if (times.empty()) return;
  std::ranges::sort(times);
  std::printf("%s: best %.2f ms, median %.2f ms\n", what, times.front(), times[times.size() / 2]);
}

// An action from the command line: a word and numbers separated by colons.
struct Action {
  std::string kind;
  std::string word;
  float n[4] = {};
};

Action parse(std::string_view line) {
  Action action;
  std::size_t part = 0;
  while (!line.empty()) {  // bound: every pass shortens the line
    const std::string_view piece = line.substr(0, line.find(':'));
    line.remove_prefix(std::min(piece.size() + 1, line.size()));
    if (part == 0) {
      action.kind = piece;
    } else {
      if (part == 1) action.word = piece;
      if (part <= 4) std::from_chars(piece.data(), piece.data() + piece.size(), action.n[part - 1]);
    }
    ++part;
  }
  return action;
}

void happen(const Action& action, pukey::game::State& s) {
  const int number = static_cast<int>(action.n[0]);
  if (action.kind == "shift") s.level = number;
  if (action.kind == "drank") s.battle.player.alcohol += number;
  if (action.kind == "earned") s.coins += number;
  if (action.kind == "lost") --s.lives;
  if (action.kind == "won") ++s.level_wins;
}

// The frames an action needs to happen.
int play(const Action& action, int frame, ImGuiIO& io) {
  if (action.kind == "wait" || action.kind == "bench" || action.kind == "close" || action.kind == "dark") return static_cast<int>(action.n[0]);
  if (action.kind == "shift" || action.kind == "drank" || action.kind == "earned" || action.kind == "lost" ||
      action.kind == "won" || action.kind == "key") {
    return 1;
  }
  if (frame == 0) io.AddMousePosEvent(action.n[0], action.n[1]);
  if (action.kind == "wheel") {
    if (frame == 2) io.AddMouseWheelEvent(0, action.n[2]);
    return 6;
  }
  if (frame == 2) io.AddMouseButtonEvent(0, true);
  if (action.kind == "drag" && frame == 3) io.AddMousePosEvent(action.n[2], action.n[3]);
  if (frame == 5) io.AddMouseButtonEvent(0, false);
  return action.kind == "press" ? static_cast<int>(action.n[2]) : 12;  // press: a click and exactly that many frames
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 4) return 1;
  const std::string folder = argv[3];
  ComPtr<ID3D11Device> device;
  ComPtr<ID3D11DeviceContext> context;
  if (const auto adapter = fastest_adapter(); adapter != nullptr) {
    D3D11CreateDevice(adapter.Get(), D3D_DRIVER_TYPE_UNKNOWN, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, &context);
  }
  for (const D3D_DRIVER_TYPE type : {D3D_DRIVER_TYPE_HARDWARE, D3D_DRIVER_TYPE_WARP}) {
    if (device == nullptr) {
      D3D11CreateDevice(nullptr, type, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, &context);
    }
  }
  if (device == nullptr) return 2;
  constexpr DXGI_FORMAT kFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
  D3D11_TEXTURE2D_DESC desc{kWidth, kHeight, 1, 1, kFormat, {1, 0}, D3D11_USAGE_DEFAULT, D3D11_BIND_RENDER_TARGET, 0, 0};
  ComPtr<ID3D11Texture2D> frame;
  ComPtr<ID3D11Texture2D> copy;
  ComPtr<ID3D11RenderTargetView> target;
  device->CreateTexture2D(&desc, nullptr, &frame);
  desc.Usage = D3D11_USAGE_STAGING;
  desc.BindFlags = 0;
  desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
  device->CreateTexture2D(&desc, nullptr, &copy);
  device->CreateRenderTargetView(frame.Get(), nullptr, &target);
  const ComPtr<ID3D11Texture2D> game = load_texture(device.Get(), folder + "/frame.rgba", kFormat);

  ImGui::CreateContext();
  pukey::ui::Window::setup();
  ImGui_ImplDX11_Init(device.Get(), context.Get());
  ImGuiIO& io = ImGui::GetIO();
  io.DisplaySize = {static_cast<float>(kWidth), static_cast<float>(kHeight)};
  io.DeltaTime = 0.033F;
  std::vector<std::string> wanted;
  const auto graphics = pukey::platform::GraphicsDx11::create(device.Get(), context.Get(),
                                                              [&](std::string asset) { wanted.push_back(std::move(asset)); });
  if (graphics == nullptr) return 4;

  auto view = sample();
  pukey::ui::Preferences preferences{.target = "ending9"};
  std::vector<Action> actions;
  pukey::story::StageMachine stages;
  int most_art = 1000;
  std::string refused;
  for (int i = 4; i < argc; ++i) {
    Action action = parse(argv[i]);
    if (action.kind == "mood") {
      set_mood(view.state, action.word);
    } else if (action.kind == "level") {
      view.state.level = static_cast<int>(action.n[0]);
    } else if (action.kind == "lives") {
      view.state.lives = static_cast<int>(action.n[0]);
    } else if (action.kind == "drink") {
      view.state.place = Place::kBattle;
      view.state.battle.active = true;
      view.state.battle.player = {static_cast<int>(action.n[0]), static_cast<int>(action.n[1])};
    } else if (action.kind == "step") {
      view.state.place = Place::kBattle;
      view.state.battle.active = true;
      view.state.battle.step = action.word;
    } else if (action.kind == "scene") {
      const auto* node = pukey::story::find_node(action.word);
      view.state.battle.active = false;
      if (node != nullptr) view.state.running_scripts = {std::string(node->script)};
      if (action.word == "cursed") view.state = {.loaded = true, .place = Place::kSearchAfterWin, .level = 2, .lives = 2, .max_lives = 3, .souls = {{"SOULS_UNIQUE_ICE01", 1}}};
    } else if (action.kind == "art") {
      most_art = static_cast<int>(action.n[0]);
    } else if (action.kind == "fps") {
      io.DeltaTime = 1 / action.n[0];
    } else if (action.kind == "language") {
      preferences.language = pukey::i18n::language_with(action.word).value_or(preferences.language);
    } else if (action.kind == "reveal") {
      preferences.reveal_all = true;
    } else if (action.kind == "live") {
      preferences.freeze = false;
    } else if (action.kind == "scale") {
      preferences.scale = action.n[0];
    } else if (action.kind == "without") {
      refused = action.word;
    } else if (action.kind == "target") {
      preferences.target = action.word;
    } else {
      actions.push_back(std::move(action));
    }
  }
  const pukey::i18n::Translator tr(preferences.language);
  view.status = tr("status.saved", view.slots.front().name);
  actions.insert(actions.begin(), {.kind = "wait", .n = {30}});
  // An action needs time to take effect; close, dark and press are shot at the very frame asked for.
  const std::string& last = actions.back().kind;
  if (last != "close" && last != "dark" && last != "press") actions.push_back({.kind = "wait", .n = {10}});
  pukey::ui::Window window([&](const pukey::ui::Command& command) {
    if (command.kind == pukey::ui::Command::Kind::kPreferences) std::printf("target: %s\n", command.preferences.target.c_str());
  }, [] {}, preferences);
  const int page = std::atoi(argv[1]);
  if (page >= 0) window.open(static_cast<pukey::ui::Window::Page>(page));

  GpuTimer timer(device.Get(), context.Get());
  std::array<bool, 2> paused{};  // the scene goes and comes back with a delay, as in the game
  bool open = page >= 0;
  std::vector<double> gpu_times;
  std::vector<double> cpu_times;
  for (const Action& action : actions) {
    int frames = 1;
    for (int i = 0; i < frames; ++i) {  // bound: play returns the number of frames of the command
      frames = play(action, i, io);
      happen(action, view.state);
      if (action.kind == "key") window.press(static_cast<int>(action.n[0]));
      stages.step(view.state, io.DeltaTime);
      view.stage = stages.stage();
      view.events = stages.events();
      if (action.kind == "close") open = false;
      if (game != nullptr) context->CopyResource(frame.Get(), game.Get());
      if (paused.back() || action.kind == "dark") {  // dark: no scene, and the menu does not know: what a bug would look like
        constexpr float kBlack[] = {0, 0, 0, 1};
        context->ClearRenderTargetView(target.Get(), kBlack);
      }
      paused = {window.covers_game() && open, paused.front()};
      const auto start = std::chrono::steady_clock::now();
      if (action.kind == "bench") timer.begin();
      ImGui_ImplDX11_NewFrame();
      ImGui::NewFrame();
      window.draw(*graphics, view, open);
      ImGui::Render();
      if (graphics->begin_frame(frame.Get())) graphics->end_frame(target.Get(), ImGui::GetDrawData());
      if (action.kind == "bench") {
        cpu_times.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
        gpu_times.push_back(timer.end());
      }
      for (const std::string& asset : wanted) {
        if (--most_art < 0) break;
        if (!refused.empty() && asset.find(refused) != std::string::npos) {
          graphics->refuse_picture(asset);
          continue;
        }
        const std::string file = asset.substr(asset.rfind('/') + 1);
        const std::string name = asset.ends_with(".png") ? file.substr(0, file.size() - 4) : asset.substr(asset.rfind('.') + 1);
        const auto texture = load_texture(device.Get(), folder + "/" + name + ".rgba", kFormat);
        if (texture != nullptr) graphics->add_picture(asset, texture.Get(), pukey::ui::art::largest_side(asset));
        else graphics->refuse_picture(asset), std::printf("no picture %s\n", name.c_str());
      }
      wanted.clear();
    }
  }
  if (std::ranges::find(actions, "key", &Action::kind) != actions.end()) std::printf("menu key: %d\n", window.menu_key());
  report("GPU", gpu_times);
  report("CPU", cpu_times);
  context->CopyResource(copy.Get(), frame.Get());
  D3D11_MAPPED_SUBRESOURCE pixels{};
  if (FAILED(context->Map(copy.Get(), 0, D3D11_MAP_READ, 0, &pixels))) return 3;
  save_bitmap(argv[2], pixels);
  return 0;
}
