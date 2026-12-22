cmake_minimum_required(VERSION 3.25)
project(PukeyHub LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
string(REPLACE "/EHsc" "" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
# Debug info inside .obj: no shared mspdbsrv on which the compilers wait for each other.
set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<$<CONFIG:Debug,RelWithDebInfo>:Embedded>")

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(IxodesFlags)
# Manual map: the loader does not fill the CFG table, so the DLL needs no CFG checks.
list(REMOVE_ITEM _ix_c_hardening /guard:cf)
list(REMOVE_ITEM _ix_cxx_hardening /guard:cf)
list(FILTER _ix_hardening_link EXCLUDE REGEX "[gG][uU][aA][rR][dD]:")

# Manual map: the loader may not prepare TLS or register exception tables. So the code has neither
# thread_local nor throw/catch: exceptions are off, errors are returned as values.
# Thread-safe statics rely on TLS and are off too: every static belongs to one thread
# (hence the disabled warning C4640).
list(REMOVE_ITEM _ix_cxx_flags /w14640)
function(hub_mapper_friendly target)
  target_compile_options(${target} PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/Zc:threadSafeInit- /EHs-c- /wd4577 /we4530>)
  target_compile_definitions(${target} PRIVATE _HAS_EXCEPTIONS=0)
endfunction()

# Our code: every part has the same flags, so it is built once for both the DLL and the tests.
function(hub_target target)
  target_include_directories(${target} PUBLIC src)
  target_compile_definitions(${target} PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
  target_compile_options(${target} PRIVATE /utf-8)
  target_precompile_headers(${target} PRIVATE src/pch.hh)
  ix_apply_flags(${target})
  hub_mapper_friendly(${target})
endfunction()

add_library(vendor STATIC
  vendor/imgui/imgui.cpp vendor/imgui/imgui_draw.cpp vendor/imgui/imgui_tables.cpp vendor/imgui/imgui_widgets.cpp
  vendor/imgui/backends/imgui_impl_dx11.cpp
  vendor/minhook/src/buffer.c vendor/minhook/src/hook.c vendor/minhook/src/trampoline.c
  vendor/minhook/src/hde/hde64.c)
target_include_directories(vendor SYSTEM PUBLIC vendor/imgui vendor/minhook/include)
target_link_libraries(vendor PUBLIC d3d11 dxgi)
# The overlay needs no clipboard, IME or opening of links: fewer imports and system calls.
target_compile_definitions(vendor PUBLIC IMGUI_DISABLE_WIN32_DEFAULT_CLIPBOARD_FUNCTIONS
  IMGUI_DISABLE_WIN32_DEFAULT_IME_FUNCTIONS IMGUI_DISABLE_DEFAULT_SHELL_FUNCTIONS)
hub_mapper_friendly(vendor)

# The shaders are built with the project: an error shows at once, and the game has nothing to compile.
find_program(FXC fxc REQUIRED)
set(shader_headers)
function(hub_shader name profile)
  set(source ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/shaders/${name}.hlsl)
  set(header ${CMAKE_CURRENT_BINARY_DIR}/generated/shaders/${name}.hh)
  add_custom_command(OUTPUT ${header}
    COMMAND ${FXC} /nologo /O3 /WX /T ${profile} /E main /Vn g_${name} /Fh ${header} ${source} > NUL
    DEPENDS ${source} ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/shaders/common.hlsli VERBATIM)
  set(shader_headers ${shader_headers} ${header} PARENT_SCOPE)
endfunction()
file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/generated/shaders)
foreach(effect backdrop liquid brush sway glass veil flame logo decor fields blur layer copy)
  hub_shader(${effect} ps_5_0)
endforeach()
hub_shader(screen vs_5_0)

# Rendering of the menu: used by the DLL and by the interface preview.
add_library(hub_graphics STATIC src/platform/graphics_dx11_win32.cc ${shader_headers})
hub_target(hub_graphics)
target_include_directories(hub_graphics PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/generated)
target_link_libraries(hub_graphics PUBLIC vendor)

# Texts of every language. The tool checks the files and turns them into tables; Language in
# src/i18n/language.hh lists the languages in the same order.
add_executable(make_locales tools/make_locales.cc tools/locale_table.cc)
target_compile_features(make_locales PRIVATE cxx_std_20)
target_compile_options(make_locales PRIVATE /utf-8)
ix_apply_flags(make_locales)
hub_mapper_friendly(make_locales)
set(locale_files locales/en.txt locales/uk.txt locales/de-CH.txt)
list(TRANSFORM locale_files PREPEND ${CMAKE_CURRENT_SOURCE_DIR}/ OUTPUT_VARIABLE locale_paths)
set(locale_output ${CMAKE_CURRENT_BINARY_DIR}/generated/i18n)
file(MAKE_DIRECTORY ${locale_output})
add_custom_command(OUTPUT ${locale_output}/keys.hh ${locale_output}/tables.cc
  COMMAND make_locales ${locale_output}/keys.hh ${locale_output}/tables.cc ${locale_files}
  WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
  DEPENDS make_locales ${locale_paths} VERBATIM)
add_library(hub_i18n STATIC src/i18n/translator.cc src/i18n/problem.cc ${locale_output}/tables.cc ${locale_output}/keys.hh)
hub_target(hub_i18n)
target_include_directories(hub_i18n PUBLIC ${CMAKE_CURRENT_BINARY_DIR}/generated)

# Pure logic without Windows and the engine.
add_library(hub_logic STATIC
  src/story/catalog.cc src/story/souls.cc src/story/graph.cc src/story/advisor.cc
  src/story/navigator.cc src/story/describe.cc src/story/mood.cc src/story/stage.cc
  src/game/checkpoint.cc src/game/bytecode.cc)
hub_target(hub_logic)
target_link_libraries(hub_logic PUBLIC hub_i18n)

add_library(hub_saves STATIC src/saves/slots.cc src/app/preferences_file.cc src/platform/unicode_win32.cc)
hub_target(hub_saves)
target_link_libraries(hub_saves PUBLIC hub_logic)

add_library(hub_ui STATIC
  src/ui/window.cc src/ui/widgets.cc src/ui/skin.cc src/ui/theme.cc src/ui/scenery.cc src/ui/scenes.cc src/ui/art.cc
  src/ui/decor.cc src/ui/companion.cc src/ui/header.cc src/ui/loading.cc src/ui/map_layout.cc src/ui/coin.cc src/ui/shy.cc src/ui/fonts_generated.cc
  src/ui/context.cc src/ui/cheats_tab.cc src/ui/battle_tab.cc src/ui/navigator_tab.cc src/ui/story_tab.cc
  src/ui/collection_tab.cc src/ui/saves_tab.cc src/ui/settings_tab.cc)
hub_target(hub_ui)
target_link_libraries(hub_ui PUBLIC hub_logic vendor)

add_library(PukeyHub SHARED
  src/platform/entry_win32.cc src/platform/game_window_win32.cc src/platform/imgui_input_win32.cc
  src/platform/log_win32.cc src/platform/overlay_dx11_win32.cc src/platform/game_cursor.cc src/platform/process_memory_win32.cc
  src/platform/system_library_win32.cc src/platform/native_texture_win32.cc src/platform/user_language_win32.cc
  src/engine/asset.cc src/engine/call.cc src/engine/object.cc src/engine/record.cc src/engine/texture.cc
  src/game/state_reader.cc src/game/commander.cc src/game/cheats_engine.cc src/game/glass_patch.cc src/game/scene_switch.cc
  src/app/hub.cc src/app/travel.cc src/app/visited.cc src/app/art_loader.cc)
hub_target(PukeyHub)
target_link_libraries(PukeyHub PRIVATE hub_ui hub_graphics hub_saves)
# Compilation is incremental, linking is full: incremental linking adds a jump table to the DLL.
# Only the name of the .pdb goes into the DLL, not its path with the name of the builder's account.
target_link_options(PukeyHub PRIVATE /GUARD:NO /INCREMENTAL:NO /OPT:REF /OPT:ICF /PDBALTPATH:PukeyHub.pdb)

enable_testing()
add_executable(hub_tests tests/main.cc tests/story_test.cc tests/advisor_test.cc tests/util_test.cc tests/slots_test.cc
  tests/navigator_test.cc tests/world_moment_test.cc tests/preferences_test.cc tests/bytecode_test.cc
  tests/theme_test.cc tests/stage_test.cc tests/scenes_test.cc tests/coin_test.cc tests/shy_test.cc tests/game_cursor_test.cc tests/map_layout_test.cc
  tests/locales_test.cc tools/locale_table.cc src/platform/game_cursor.cc)
hub_target(hub_tests)
target_include_directories(hub_tests PRIVATE tools)
target_link_libraries(hub_tests PRIVATE hub_ui hub_saves)
add_test(NAME hub_tests COMMAND hub_tests)
# The ASan library is next to the compiler: this way the test finds it outside of the developer console too.
cmake_path(GET CMAKE_CXX_COMPILER PARENT_PATH compiler_directory)
set_tests_properties(hub_tests PROPERTIES ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${compiler_directory}")

add_test(NAME no_exceptions
  COMMAND ${CMAKE_COMMAND} -DROOT=${CMAKE_CURRENT_SOURCE_DIR} -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/no_exceptions.cmake)

# The finished DLL: only kernel32 and user32 in the imports, no TLS. Otherwise a simple manual mapper cannot load it.
# A sanitizer adds its own library to the DLL, such a build is not mapped.
if(NOT IX_SANITIZER AND NOT CMAKE_CXX_FLAGS MATCHES "sanitize")
  add_executable(image_test tests/image_test.cc)
  hub_target(image_test)
  add_test(NAME image_test COMMAND image_test $<TARGET_FILE:PukeyHub>)
endif()

# A frame of the interface without the game, to check by eye. Built only on request: build.cmd ui_preview
add_executable(ui_preview EXCLUDE_FROM_ALL tests/ui_preview.cc)
hub_target(ui_preview)
target_link_libraries(ui_preview PRIVATE hub_ui hub_graphics)
