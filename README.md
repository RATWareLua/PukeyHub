# PukeyHub

An in-game companion menu for the single-player game **PUKEY GODDESS SHOT TRICK** (*Drunken Goddess Reflux*):
a guide to all of its endings, a story map, a battle advisor, save slots and cheats. It is a DLL that draws its
menu over the game with Dear ImGui and DirectX 11, in the style of the game itself.

The menu speaks English, Ukrainian and Swiss German. It starts in the language of Windows and can be switched in
the settings.

## What it does

- **Navigator**: pick an ending or an event and get the steps that lead to it from where you are now.
- **Story map**: every story node, the choices between them and their conditions. Names you have not reached stay
  hidden as `????` until you reveal them.
- **Battle**: what each glass does to you and to Femme, and which one is the best to take.
- **Collection**: endings, notes, tricks and souls, with the places to look for the missing ones.
- **Saves**: named copies of the save file. The current save is copied before every rollback and, unless you switch it
  off in the settings, before every travel along the story.
- **Cheats**: endless stamina, coins, lives and searches, visible glasses, game speed and more.

The game counts wins with cheats as normal ones, achievements included.

## Build

You need Windows, Visual Studio 2022 with the C++ workload and a Windows SDK (for `fxc`), and CMake 3.25 or newer
with Ninja; both come with Visual Studio.

```bat
build.cmd              & rem PukeyHub.dll and the tests, into build\
build\hub_tests.exe
build\image_test.exe build\PukeyHub.dll
build.cmd ui_preview   & rem draws the menu without the game, see tests\ui_preview.cc
```

## Use

Load `PukeyHub.dll` into the running game. It works both with `LoadLibrary` and with a manual mapper: it imports
only `kernel32` and `user32`, and the code has no TLS, SEH or C++ exceptions. **Insert** opens and closes the menu;
the settings page lets you choose another key and has a button that unloads the hub.

Engine offsets are written for the game build of 2026-12-17 (`src/engine/layout.hh`) and verified at start. With
another build the hub may refuse to start and say why in its log.

The settings, the cheats you left on, the save slots and the log are kept in `Documents\PukeyHub`. If Windows does not let
the game write there, the hub uses `%LOCALAPPDATA%\PukeyHub`.

## Translations

All texts are in `locales/`, one `key = text` per line, and `en.txt` is the reference. The build stops when a language
lacks a key, has an unknown one or changes the values inside `{}`. In the code a text is `tr("some.key")`, and a wrong
key does not compile.

To add a language:

1. Copy `locales/en.txt` and translate it.
2. Add the file to `locale_files` in `CMakeLists.txt`.
3. Add the language to `src/i18n/language.hh`, in the same order.

The built-in fonts have Latin-1, basic Cyrillic and common punctuation. `hub_tests` reports letters they lack and map
captions that are too long.

## Layout

| Folder | What is inside |
| --- | --- |
| `src/story` | the story graph, the navigator and the battle advisor: plain logic, no Windows and no engine |
| `src/engine` | reading Unreal Engine objects through reflection |
| `src/game` | the state of the game, commands and cheats |
| `src/ui` | the menu |
| `src/platform` | everything that calls Windows and Direct3D, and the shaders |
| `src/saves` | save slots |
| `src/app` | the hub itself: puts the parts together |
| `src/i18n`, `tools` | texts, and the tool that turns `locales/` into tables |

## License

PukeyHub is under the [BSD 3-Clause License](LICENSE). It includes:

- [Dear ImGui](https://github.com/ocornut/imgui), MIT, `vendor/imgui/LICENSE.txt`
- [MinHook](https://github.com/TsudaKageyu/minhook), BSD 2-Clause, `vendor/minhook/LICENSE.txt`
- Oswald and Noto Serif, SIL Open Font License 1.1, `licenses/`

This is an unofficial fan project, not affiliated with the developers of the game. The game, its names and its texts
belong to their owners. The repository has no art of the game: the menu takes pictures from the running copy.
