#include "platform/system_library.hh"

#include <windows.h>

#include <d3dcompiler.h>

namespace pukey::platform {

void* find_system_function(const wchar_t* library, const char* name) noexcept {
  const HMODULE module = LoadLibraryExW(library, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
  return module == nullptr ? nullptr : reinterpret_cast<void*>(GetProcAddress(module, name));
}

}  // namespace pukey::platform

// ImGui calls D3DCompile directly. The linker prefers this definition to the one in d3dcompiler.lib,
// and D3DCOMPILER_47.dll, which the game usually lacks, stays out of the import table.
HRESULT WINAPI D3DCompile(LPCVOID source, SIZE_T size, LPCSTR name, const D3D_SHADER_MACRO* defines,
                          ID3DInclude* include, LPCSTR entry, LPCSTR target, UINT flags1, UINT flags2, ID3DBlob** code,
                          ID3DBlob** errors) {
  const auto compile = pukey::platform::system_function<pD3DCompile>(L"d3dcompiler_47.dll", "D3DCompile");
  if (compile == nullptr) return E_NOTIMPL;
  return compile(source, size, name, defines, include, entry, target, flags1, flags2, code, errors);
}
