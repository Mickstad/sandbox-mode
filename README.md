# Sandbox Mode

**English** · [Français](README.fr.md)

A **sandbox** for GTA VI's offline story mode, picked right on the game's start screen. Do anything you like in it: nothing is saved, and your story stays as it was.

![Sandbox on the game's start screen](docs/menu-pad.png)

*A real capture, with the game in French: "BAC À SABLE" is "SANDBOX" in English.*

## What it does

| On the start screen | Your mods | Saves |
|---|---|---|
| **Sandbox**: Square, X, Y or the B key | All of them | Blocked |
| **Story**: Cross or A, as always | None, unless you choose some | As always |

- **Nothing is saved.** The game's autosaves and the pause menu's Save are both blocked until you quit.
- **Your mods stay out of your story.** A mod menu can live in the sandbox only, and a small helper can load in both.
- **A safety copy.** Your saves are copied before the sandbox opens. If a save ever got through, that copy goes back at the next start with ViceHook, and the game tells you. On a launcher ViceHook doesn't know, such as Tequila, the mod makes its own copy in `%LOCALAPPDATA%\SandboxMode\copies` and tells you where it is.
- **It doesn't open when it can't be safe.** If saves can't be blocked or copied on your setup, you get your story and a message.

The button shown follows what you play with, and the text follows the game's language: English, French, German, Italian, Spanish, Portuguese, Polish and Russian.

![The buttons and some of the languages](docs/buttons-and-languages.png)

*Drawn by the mod's own code: PlayStation, Xbox, Switch and keyboard, then French and Russian.*

## Install

You need Windows, a launcher that runs the game, and [ViceHook](https://github.com/0x000NULL/vicehook) 0.32.0 or newer in its mods folder.

1. Download `SandboxMode-0.5.1.zip` from the [releases](../../releases/latest) and unzip it anywhere.
2. Close the game and open **`SandboxModeSetup.exe`**.
3. Pick your launcher's folder and press **Install**. Your mods are moved to the mod's own folder.
4. Tick which mods load in the sandbox and which load in the story.

![The setup program](docs/setup-en.png)

**Uninstall** in the same window puts every mod back where it was. The program isn't signed, so Windows may warn you the first time. Its whole source is here, in [`setup`](setup).

For a menu full of things to do, add [Kerosene](https://github.com/ACDevkit/Kerosene).

<details>
<summary><b>Install by hand</b></summary>

Copy what is in the zip's `Installation manuelle - Manual install\mods` beside `ViceHook.dll`. Then move your `.asi` mods, with their folders, into `SandboxMode\mods`. A mod left beside `ViceHook.dll` loads both ways.

`SandboxMode\SandboxMode.ini` says which mods load. Without a line, all of them load in the sandbox and none in the story:

```ini
[sandbox]
Some Mod.asi = 0
[story]
Some Helper.asi = 1
```

Keep the name `SandboxMode.asi`.

</details>

## Good to know

- **Tested on:** VODKA Continued 1.1.1, Tequila 0.7.1 and larp-more-better 0.9.1 (its native build), Windows 11, game build 1.0.2.1, with a keyboard, and an Xbox-type pad on the first. Other launchers, PlayStation and Switch pads and the other languages haven't been tried in the game yet. [Tell me](../../issues) how it goes on yours.
- To go from the sandbox to your story, quit the game and start it again.
- Keep your own copy of your saves, as with any mod.
- Offline story mode only.

## Something wrong?

- **No "Sandbox" on the start screen:** look for `Sandbox Mode` in `ViceHook.log`, beside `ViceHook.dll`. If the screen can't be drawn on, the mod asks once your game is loaded instead.
- **A mod still loads in the story:** it is still beside `ViceHook.dll`. Open the setup program and press "Move the mods".
- **Anything else:** open an [issue](../../issues) with your launcher's name and `ViceHook.log`. Check the log first: it holds folder names from your PC.

## Build

You need Visual Studio's C++ tools, CMake, Python and Rust, and a checkout of ViceHook with `ViceHook.lib` built.

```powershell
cmake -S . -B build -A x64 -DVICEHOOK=<ViceHook's folder>
cmake --build build --config Release
python tests/run.py build/vhsim/vhsim.exe build/Release/SandboxModeTest.asi
cd setup; cargo build --release
```

The tests run the mod in ViceHook's simulator, without the game.

## Credits

By **Mickstad**, under the [MIT licence](LICENSE). [ViceHook](https://github.com/0x000NULL/vicehook) (MIT) does the hard part: holding and copying the saves. Kerosene is a separate mod by ACDevkit.

Free and unofficial, not affiliated with or endorsed by Rockstar Games or Take-Two Interactive. No game file is included, and the mod reads none.
