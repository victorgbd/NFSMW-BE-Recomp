# Need for Speed: Most Wanted Black Edition for Xbox One / Xbox Series

An unofficial port of the original Xbox version of *Need for Speed: Most Wanted* (Black Edition) to Xbox One and Xbox Series consoles in **Developer Mode**, as a UWP app. It also runs on a Windows 10/11 PC.

The game's x86 code is statically recompiled ahead of time to C++ with [XboxXBE-Recomp](https://github.com/TGP482/XboxXBE-Recomp) and built as a native x64 UWP executable. Drawing goes through Direct3D 12, sound through XAudio2 and controllers through Windows.Gaming.Input. No emulator is involved. The project is a fork of [MostWanted-Android](https://github.com/RanggaCasper/MostWanted-Android): the recompiled game, the SDK's runtime and the game-specific code (`src/`) are shared with it, and the Android host is replaced with a UWP one (`uwp/`).

> [!NOTE]
> This project does not include any game assets. You must provide the files from your own legally acquired copy of the game to build or play.

> [!WARNING]
> Work in progress. It builds and plays on a Windows PC; it has not been tested on a real console yet. See [Status](#status).

## Features

### Launcher
A controller-driven launcher opens before the game, laid out as the [Xbox 360 port](https://github.com/victorgbd/NFSMW-Recompiled-Mobile)'s:
- **Choose game**: a file browser over the app's folder, USB drives and (on a PC) drive letters. Pick a disc image (`.iso`) or a folder with `default.xbe` and the disc's `NFS` folder. **Browse...** opens the system's file picker. The image is checked against the supported `default.xbe`.
- **Graphics**: output resolution (automatic, or 720p to 4K in 16:9, 16:10, 21:9 and 32:9), upscaling (bilinear, AMD FSR 1.0 or sharpen only) with the FSR sharpness, frame rate cap, V-Sync, anisotropic filtering and the FPS counter.
- **Saves**: `.zip` backups of your saves, on the console or on a USB drive, and restoring them (the current saves are backed up first).
- **Start directly next time**: the last game starts after 3 seconds unless a button is pressed.
- Ten languages: English, Spanish, Brazilian Portuguese, Italian, German, French, Polish, Japanese, Korean and Traditional Chinese. The console's language is used unless you pick one.

### In game
- **XBOX OPTIONS** in the game's own OPTIONS menu (main menu and pause menu): render resolution, output resolution, upscaling, quality switches (car and road reflections, shadows, particles, rain, screen raindrops, yellow tint, motion blur, night mode), shader preloading, controller bindings, skip movies and more.
- **Widescreen** (Hor+) for any screen shape, with the front end and HUD reaching the edges.
- **AMD FSR 1.0** (EASU + RCAS) at the present, for render resolutions below the output's.
- **Performance overlay** (View + X, or F2): frame rate, frame times, worst frame and 1% low, CPU per thread and GPU time.
- **Cheats panel** (press both sticks): infinite nitrous, infinite speedbreaker, max cash, no police, unlock all, no traffic and auto shift in drag races.
- A **shader cache** on disk and **pipeline preloading**, so shaders are compiled once and stutter less on later runs.
- Saves are checked at every start: a changed save is backed up, and one whose writing was cut short is put back from its last good copy.

### Controls
- Launcher: D-pad or left stick to move, A select, B back, LB / RB tabs (as the Xbox 360 port's launcher).
- Game: the Xbox controller as on the original console; LB / RB are the game's White / Black buttons. Bindings can be changed in XBOX OPTIONS.
- B never closes the app.

## Installation (Xbox Developer Mode)
1. Activate Developer Mode on the console (the *Dev Mode Activation* app), open *Dev Home* and enable the *Device Portal*.
2. Download the `.msix` from the [latest release](https://github.com/victorgbd/NFSMW-BE-Recomp/releases).
3. In the Device Portal choose **Add** and upload the `.msix`. If it asks for a dependency, the console needs `Microsoft.VCLibs.140.00` for x64.
4. In *Dev Home*, set the app's type to **Game** (View details → App type), so it gets a game's memory and GPU share. Installing through the Device Portal sets it back to App, so check this after every install.
5. Put your `.iso` on a USB drive (exFAT or NTFS; at the root or in a `MostWanted` folder), start the app and choose it in the launcher.

To update, install the new package on top. **Do not uninstall the app**: that deletes its data folder, with your saves.

### On a Windows PC
Install the release's `.cer` into *Local Machine → Trusted People*, then open the `.msix` to install it.

### Building the package yourself
See [Building](#building), then `powershell -ExecutionPolicy Bypass -File uwp\package.ps1 -Sign` makes a signed `out\build\xbox-uwp\mostwanted.msix`. To try it on the same PC instead: `uwp\package.ps1 -Register` (needs Windows' developer mode).

Settings, saves, backups and logs are kept in the app's `LocalState` folder.

The supported disc is the USA Black Edition (`default.xbe` SHA-1 `f636a16af04171089f879a4bed646e185c734233`).

## Building
Building requires a Windows PC.

1. Clone this repository.
2. Put the disc image (`.iso`) in `iso/`, or `default.xbe` in `assets/`.
3. Install [Visual Studio 2022](https://visualstudio.microsoft.com/downloads/) or newer with the C++ tools, its Clang component and the Windows SDK 10.0.26100, and [Python 3](https://www.python.org/).
4. Run `build_xbox.bat`. It extracts `default.xbe`, builds the recompiler, recompiles the xbe into `generated/game`, then builds `out\build\xbox-uwp\mostwanted.exe` and the package folder.
   - `build_xbox.bat recomp`: only up to `generated\game`.
   - `build_xbox.bat app`: only the executable and the package, after changing `uwp\`, `src\` or `sdk\`.

The first build compiles the whole recompiled game (128 partitions) and takes a while. The executable is built with Clang against the Store CRT and linked with `WindowsApp.lib`; `uwp\package.ps1` checks that every import is allowed, as the console won't load it otherwise.

The full guide, in Spanish, is [docs/xbox.md](docs/xbox.md).

## Status
Working on a Windows PC: the launcher, boot, menus, races, sound, controllers, the D3D12 renderer with FSR, the shader cache and the overlay. On an Xbox One (as a Game in Dev Home): the launcher, boot, menus and races, at 25 to 60 fps.

Still to do:
- Some graphics switches from the Android renderer are not in the D3D12 backend yet: CAR REFLECTIONS / ROAD REFLECTIONS / SHADOWS off do not do everything, and texture packs and the cinematic mode's photos and video are missing.
- Mirroring saves to a USB drive after every save.
- My Music.
- Checking that the console has the Japanese, Korean and Chinese fonts the launcher uses (without them it falls back to English).
- `XLaunchNewImage` (the game asking for another xbe) closes the app.

Logs are in `LocalState\logs`. Please include `mostwanted.log` when reporting a problem.

## Credits
- [MostWanted-Android](https://github.com/RanggaCasper/MostWanted-Android) by RanggaCasper: the port this project is forked from, with the game-specific work (options menu, quality switches, widescreen, cheats, saves and more) it shares.
- [XboxXBE-Recomp](https://github.com/TGP482/XboxXBE-Recomp) by TGP482: the static recompiler and the portable runtime (Xbox kernel, XDK libraries, Direct3D 8 and the Direct3D 12 backend) this port is built on.
- [Black-Android](https://github.com/RanggaCasper/Black-Android) and [ShaolinMonks-Android](https://github.com/RanggaCasper/ShaolinMonks-Android) by RanggaCasper: the Android host MostWanted-Android is built from.
- [NFSMW-Recompiled-Mobile](https://github.com/victorgbd/NFSMW-Recompiled-Mobile), the Xbox 360 port: the launcher's layout, texts, icons and the performance overlay.
- [AMD FidelityFX Super Resolution 1.0](https://github.com/GPUOpen-Effects/FidelityFX-FSR): the EASU and RCAS upscaling algorithms.
- Zukiru: the HDR screen filter.
- [bagasromadon](https://github.com/bagasromadon): Button Design.
- [SDL](https://github.com/libsdl-org/SDL), [glslang](https://github.com/KhronosGroup/glslang), [toml++](https://github.com/marzer/tomlplusplus) and [Dear ImGui](https://github.com/ocornut/imgui).
- [xemu](https://github.com/xemu-project/xemu) and [Cxbx-Reloaded](https://github.com/Cxbx-Reloaded/Cxbx-Reloaded), which XboxXBE-Recomp used as references for Xbox hardware and API behavior.
- [Apache Commons Compress](https://commons.apache.org/proper/commons-compress/), [XZ for Java](https://tukaani.org/xz/java.html) and [libarchive for Android](https://github.com/zhanghai/libarchive-android), which open the add-on cars' archives in the Android version.
- The authors of the add-on cars on [NFSAddons](https://nfsaddons.com/).

## License
This project is licensed under the [GNU General Public License v3.0](LICENSE). The SDK in `sdk/` keeps its own MIT license (`sdk/LICENSE`), and the libraries above keep theirs.

*Need for Speed* is a trademark of Electronic Arts Inc. *Xbox* is a trademark of Microsoft Corporation. This project is not affiliated with or endorsed by them.
