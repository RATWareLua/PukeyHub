#include "platform/overlay.hh"

#include <windows.h>

#include <d3d11.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

#include <MinHook.h>
#include <imgui.h>
#include <backends/imgui_impl_dx11.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <format>
#include <memory>
#include <string_view>
#include <thread>
#include <utility>

#include "platform/game_cursor.hh"
#include "platform/graphics_dx11.hh"
#include "platform/imgui_input.hh"
#include "platform/log.hh"
#include "platform/system_library.hh"
#include "ui/art.hh"

namespace pukey::platform {
namespace {

using Microsoft::WRL::ComPtr;

using PresentFn = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain*, UINT, UINT);
using Present1Fn = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain1*, UINT, UINT, const DXGI_PRESENT_PARAMETERS*);
using ResizeFn = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain*, UINT, UINT, UINT, DXGI_FORMAT, UINT);
using SetCursorPosFn = BOOL(WINAPI*)(int, int);
using ClipCursorFn = BOOL(WINAPI*)(const RECT*);

struct Originals {
  PresentFn present = nullptr;
  Present1Fn present1 = nullptr;
  ResizeFn resize = nullptr;
  SetCursorPosFn set_cursor_pos = nullptr;
  ClipCursorFn clip_cursor = nullptr;
  GameCursor::Set set_cursor = nullptr;
};

struct Renderer {
  ImVec2 size{};
  std::chrono::steady_clock::time_point last_frame;
  ComPtr<ID3D11Device> device;
  ComPtr<ID3D11DeviceContext> context;
  ComPtr<ID3D11Texture2D> frame;
  ComPtr<ID3D11RenderTargetView> target;
  std::unique_ptr<GraphicsDx11> graphics;
  bool ready = false;
};

// Hooked functions carry no context, so there is one overlay state per process.
struct State {
  Originals original;
  Overlay::Callbacks callbacks;
  HWND window = nullptr;
  GameCursor cursor;
  InputQueue input;  // the game thread writes, the render thread reads; only the renderer touches ImGui
  Renderer renderer;
  std::atomic<bool> menu_open = true;
  std::atomic<int> menu_key = 0;  // the first frame sets it
  std::atomic<bool> stopping = false;
  std::atomic<int> calls_inside = 0;
};
std::unique_ptr<State> g_state;

class InsideGuard {
 public:
  InsideGuard() { ++g_state->calls_inside; }
  ~InsideGuard() { --g_state->calls_inside; }
  InsideGuard(const InsideGuard&) = delete;
  InsideGuard& operator=(const InsideGuard&) = delete;
};

bool succeeded(HRESULT result, std::string_view step) {
  if (SUCCEEDED(result)) return true;
  log(std::format("{}: {:#010x}", step, static_cast<unsigned>(result)));
  return false;
}

void release_renderer(State& state) {
  if (state.renderer.ready) ImGui_ImplDX11_Shutdown();
  state.renderer = {};
}

bool create_renderer(State& state, IDXGISwapChain* chain) {
  Renderer& renderer = state.renderer;
  DXGI_SWAP_CHAIN_DESC desc{};
  if (FAILED(chain->GetDesc(&desc)) || desc.OutputWindow != state.window) return false;
  if (!succeeded(chain->GetDevice(IID_PPV_ARGS(&renderer.device)), "GetDevice(ID3D11Device)")) return false;
  renderer.device->GetImmediateContext(&renderer.context);
  renderer.graphics = GraphicsDx11::create(renderer.device.Get(), renderer.context.Get(), state.callbacks.on_picture_wanted);
  if (renderer.graphics == nullptr) return false;
  if (!ImGui_ImplDX11_Init(renderer.device.Get(), renderer.context.Get())) return false;
  renderer.ready = true;
  log(std::format("the menu is ready: {}x{}, format {}", desc.BufferDesc.Width, desc.BufferDesc.Height,
                  static_cast<int>(desc.BufferDesc.Format)));
  return true;
}

bool create_target(Renderer& renderer, IDXGISwapChain* chain) {
  if (FAILED(chain->GetBuffer(0, IID_PPV_ARGS(&renderer.frame)))) return false;
  D3D11_TEXTURE2D_DESC desc{};
  renderer.frame->GetDesc(&desc);
  renderer.size = {static_cast<float>(desc.Width), static_cast<float>(desc.Height)};
  return SUCCEEDED(renderer.device->CreateRenderTargetView(renderer.frame.Get(), nullptr, &renderer.target));
}

// Copying pictures to video memory takes time, so at most three are taken per frame.
void receive_pictures(State& state) {
  constexpr int kPerFrame = 3;
  for (int i = 0; i < kPerFrame; ++i) {
    const auto picture = state.callbacks.next_picture();
    if (!picture) return;
    const auto& [asset, texture] = *picture;
    if (texture) {
      state.renderer.graphics->add_picture(asset, static_cast<ID3D11Texture2D*>(texture.get()), ui::art::largest_side(asset));
    } else {
      state.renderer.graphics->refuse_picture(asset);
    }
  }
}

void begin_frame(State& state) {
  constexpr float kMinStep = 0.0001F;
  constexpr float kMaxStep = 0.1F;
  Renderer& renderer = state.renderer;
  const auto now = std::chrono::steady_clock::now();
  const float step = std::chrono::duration<float>(now - std::exchange(renderer.last_frame, now)).count();
  ImGuiIO& io = ImGui::GetIO();
  io.DisplaySize = renderer.size;
  io.DeltaTime = std::clamp(step, kMinStep, kMaxStep);
  io.MouseDrawCursor = state.menu_open;
  feed_input(state.input, io, state.callbacks.on_key);
  // Mouse messages come through the game thread and lag behind this frame: the cursor would trail the hand.
  POINT mouse{};
  if (state.menu_open && GetCursorPos(&mouse) && ScreenToClient(state.window, &mouse)) {
    io.AddMousePosEvent(static_cast<float>(mouse.x), static_cast<float>(mouse.y));
  }
}

void draw_overlay(IDXGISwapChain* chain) {
  State& state = *g_state;
  if (state.stopping) return;
  state.callbacks.on_frame();
  if (!state.renderer.ready && !create_renderer(state, chain)) {
    release_renderer(state);
    return;
  }
  if (state.renderer.target == nullptr && !create_target(state.renderer, chain)) return;
  receive_pictures(state);
  ImGui_ImplDX11_NewFrame();
  begin_frame(state);
  ImGui::NewFrame();
  GraphicsDx11& graphics = *state.renderer.graphics;
  state.callbacks.on_draw(graphics);
  ImGui::Render();
  if (graphics.begin_frame(state.renderer.frame.Get())) {
    graphics.end_frame(state.renderer.target.Get(), ImGui::GetDrawData());
  }
}

HRESULT STDMETHODCALLTYPE hooked_present(IDXGISwapChain* chain, UINT interval, UINT flags) {
  const InsideGuard inside;
  if ((flags & DXGI_PRESENT_TEST) == 0) draw_overlay(chain);
  return g_state->original.present(chain, interval, flags);
}

HRESULT STDMETHODCALLTYPE hooked_present1(IDXGISwapChain1* chain, UINT interval, UINT flags,
                                          const DXGI_PRESENT_PARAMETERS* parameters) {
  const InsideGuard inside;
  if ((flags & DXGI_PRESENT_TEST) == 0) draw_overlay(chain);
  return g_state->original.present1(chain, interval, flags, parameters);
}

// All references to the back buffers have to go before a resize, or ResizeBuffers fails.
HRESULT STDMETHODCALLTYPE hooked_resize(IDXGISwapChain* chain, UINT count, UINT width, UINT height, DXGI_FORMAT format,
                                        UINT flags) {
  const InsideGuard inside;
  // The engine resizes only when the frame queue is empty: Present is not running at that moment.
  g_state->renderer.target.Reset();
  g_state->renderer.frame.Reset();
  return g_state->original.resize(chain, count, width, height, format, flags);
}

// While the menu is open, the game must not centre the cursor or lock it in the window.
BOOL WINAPI hooked_set_cursor_pos(int x, int y) {
  const InsideGuard inside;
  return g_state->menu_open ? TRUE : g_state->original.set_cursor_pos(x, y);
}

BOOL WINAPI hooked_clip_cursor(const RECT* area) {
  const InsideGuard inside;
  return g_state->original.clip_cursor(g_state->menu_open ? nullptr : area);
}

// Scenes with a choice turn the game cursor on under the open menu too.
HCURSOR WINAPI hooked_set_cursor(HCURSOR wanted) {
  const InsideGuard inside;
  return g_state->cursor.request(wanted);
}

struct Targets {
  void* present = nullptr;
  void* present1 = nullptr;
  void* resize = nullptr;
};

void* method(IUnknown* object, std::size_t index) { return (*reinterpret_cast<void***>(object))[index]; }

// Method addresses come from a temporary swap chain: virtual tables are shared by the whole process.
bool find_targets(HWND window, Targets& out) {
  const auto create_device =
      system_function<PFN_D3D11_CREATE_DEVICE_AND_SWAP_CHAIN>(L"d3d11.dll", "D3D11CreateDeviceAndSwapChain");
  if (create_device == nullptr) return false;
  ComPtr<ID3D11Device> device;
  ComPtr<IDXGISwapChain> chain;
  ComPtr<IDXGISwapChain1> chain1;
  DXGI_SWAP_CHAIN_DESC desc{};
  desc.BufferDesc.Width = desc.BufferDesc.Height = 8;
  desc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
  desc.SampleDesc.Count = 1;
  desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
  desc.BufferCount = 2;
  desc.OutputWindow = window;
  desc.Windowed = TRUE;
  desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
  if (!succeeded(create_device(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &desc,
                               &chain, &device, nullptr, nullptr),
                 "D3D11CreateDeviceAndSwapChain") ||
      !succeeded(chain.As(&chain1), "IDXGISwapChain1")) {
    return false;
  }
  out = {method(chain1.Get(), 8), method(chain1.Get(), 22), method(chain1.Get(), 13)};
  return true;
}

bool find_targets(Targets& out) {
  const HWND window = CreateWindowExW(0, L"STATIC", L"", WS_POPUP, 0, 0, 8, 8, nullptr, nullptr, nullptr, nullptr);
  if (window == nullptr) return false;
  const bool found = find_targets(window, out);
  DestroyWindow(window);
  return found;
}

template <typename Function>
bool hook(std::string_view name, void* target, Function detour, Function& original) {
  MH_STATUS status = MH_CreateHook(target, reinterpret_cast<void*>(detour), reinterpret_cast<void**>(&original));
  if (status == MH_OK) status = MH_EnableHook(target);
  if (status != MH_OK) log(std::format("hook {}: {}", name, MH_StatusToString(status)));
  return status == MH_OK;
}

// The original is needed before the hook starts to work: the game may call SetCursor at any moment.
bool hook_cursor(State& state) {
  void* const target = reinterpret_cast<void*>(&SetCursor);
  MH_STATUS status = MH_CreateHook(target, reinterpret_cast<void*>(&hooked_set_cursor),
                                   reinterpret_cast<void**>(&state.original.set_cursor));
  state.cursor.use(state.original.set_cursor);
  if (status == MH_OK) status = MH_EnableHook(target);
  if (status != MH_OK) log(std::format("hook SetCursor: {}", MH_StatusToString(status)));
  return status == MH_OK;
}

}  // namespace

std::string Overlay::start(void* window, Callbacks callbacks) {
  Targets targets;
  if (!find_targets(targets)) return "the functions of DirectX 11 were not found";
  g_state = std::make_unique<State>();
  g_state->window = static_cast<HWND>(window);
  g_state->callbacks = std::move(callbacks);
  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  g_state->callbacks.on_setup();
  if (MH_Initialize() != MH_OK) return "MinHook did not start";
  running_ = true;
  Originals& original = g_state->original;
  const bool hooked =
      hook<PresentFn>("Present", targets.present, hooked_present, original.present) &&
      hook<Present1Fn>("Present1", targets.present1, hooked_present1, original.present1) &&
      hook<ResizeFn>("ResizeBuffers", targets.resize, hooked_resize, original.resize) &&
      hook<SetCursorPosFn>("SetCursorPos", reinterpret_cast<void*>(&SetCursorPos), hooked_set_cursor_pos,
                           original.set_cursor_pos) &&
      hook<ClipCursorFn>("ClipCursor", reinterpret_cast<void*>(&ClipCursor), hooked_clip_cursor, original.clip_cursor) &&
      hook_cursor(*g_state);
  return hooked ? std::string{} : "the hook was not installed";
}

void Overlay::stop() {
  if (!std::exchange(running_, false)) return;
  g_state->stopping = true;
  MH_DisableHook(MH_ALL_HOOKS);
  constexpr int kMaxWaits = 500;
  for (int i = 0; i < kMaxWaits && g_state->calls_inside > 0; ++i) {
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  }
  // A call may have decreased the counter already and still not have returned from our code.
  std::this_thread::sleep_for(std::chrono::milliseconds(200));
  MH_Uninitialize();
  release_renderer(*g_state);
  ImGui::DestroyContext();
  g_state.reset();
}

bool Overlay::is_menu_open() noexcept { return g_state != nullptr && g_state->menu_open; }

void Overlay::set_menu_key(int key) noexcept { g_state->menu_key = key; }

void Overlay::return_mouse() {
  if (g_state == nullptr) return;
  g_state->menu_open = false;
  g_state->cursor.show();
}

bool Overlay::handle_input(unsigned message, unsigned long long w, long long l) {
  if (g_state == nullptr || g_state->stopping) return false;
  State& state = *g_state;
  constexpr long long kWasDown = 1LL << 30;
  // Windows sends F10 as a system key.
  if (w == VK_F10 && message == WM_SYSKEYDOWN) message = WM_KEYDOWN;
  if (const int key = state.menu_key; message == WM_KEYDOWN && key != 0 && static_cast<int>(w) == key) {
    if ((l & kWasDown) == 0) {
      state.menu_open = !state.menu_open;
      if (state.menu_open) {
        ClipCursor(nullptr);
        state.cursor.hide();
      } else {
        state.cursor.show();
      }
    }
    return true;
  }
  if (!state.menu_open) return false;
  const bool over_game = message == WM_SETCURSOR && LOWORD(l) == HTCLIENT;
  if (over_game || !state.cursor.hidden()) state.cursor.hide();
  if (over_game) return true;
  push_input(state.input, message, w, l);
  const bool mouse = message >= WM_MOUSEFIRST && message <= WM_MOUSELAST;
  const bool keyboard = message >= WM_KEYFIRST && message <= WM_KEYLAST;
  // Key releases go to the game, so that its movement does not get stuck.
  const bool release = message == WM_KEYUP || message == WM_SYSKEYUP;
  const bool system = message == WM_SYSKEYDOWN || message == WM_SYSCHAR;  // Alt+F4, Alt+Tab
  return message == WM_INPUT || mouse || (keyboard && !release && !system);
}

}  // namespace pukey::platform
