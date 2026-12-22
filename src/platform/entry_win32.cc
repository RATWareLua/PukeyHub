#include <windows.h>

#include "app/hub.hh"
#include "platform/game_window.hh"
#include "platform/log.hh"

namespace {

HMODULE g_module = nullptr;

// After a manual map the module is not in the list of the loader: FreeLibrary must not be called for it.
bool is_registered_module() {
  HMODULE found = nullptr;
  constexpr DWORD kFlags = GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT;
  return GetModuleHandleExW(kFlags, reinterpret_cast<LPCWSTR>(&g_module), &found) != 0 && found == g_module;
}

// The DLL may be loaded before the game opens its window. false: asked to unload, or there is still no window.
bool wait_for_game_window(HANDLE unload) {
  constexpr DWORD kPeriodMs = 500;
  constexpr int kMaxChecks = 1200;  // 10 minutes
  for (int i = 0; i < kMaxChecks; ++i) {
    if (pukey::platform::GameWindow::exists()) return true;
    if (WaitForSingleObject(unload, kPeriodMs) == WAIT_OBJECT_0) return false;
  }
  pukey::platform::log("the window of the game did not appear in 10 minutes");
  return false;
}

void run_hub(HANDLE unload) {
  if (!wait_for_game_window(unload)) return;
  pukey::app::Hub hub;
  if (hub.start([unload] { SetEvent(unload); })) WaitForSingleObject(unload, INFINITE);
  hub.stop();
}

DWORD WINAPI hub_thread(void*) {
  pukey::platform::open_log();
  // The hub is unloaded by the button in the menu or from outside, by the same named event.
  const HANDLE unload = CreateEventW(nullptr, TRUE, FALSE, L"Local\\PukeyHubUnload");
  if (unload != nullptr && GetLastError() != ERROR_ALREADY_EXISTS) {
    run_hub(unload);
  } else {
    pukey::platform::log("the hub is already loaded, a second copy is not needed");
  }
  if (unload != nullptr) CloseHandle(unload);
  pukey::platform::close_log();
  if (is_registered_module()) FreeLibraryAndExitThread(g_module, 0);
  return 0;
}

}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, void*) {
  if (reason == DLL_PROCESS_ATTACH) {
    g_module = module;
    if (is_registered_module()) DisableThreadLibraryCalls(module);
    const HANDLE thread = CreateThread(nullptr, 0, hub_thread, nullptr, 0, nullptr);
    if (thread == nullptr) return FALSE;
    CloseHandle(thread);
  }
  return TRUE;
}
