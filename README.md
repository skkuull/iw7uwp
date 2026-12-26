<p align="center">
  <img src="assets/iw7uwp.png?raw=true" alt="IW7UWP" />
</p>

<p align="center">
  <b>A client for the Microsoft Store version of Call of Duty®: Infinite Warfare that plays with <a href="https://github.com/auroramod/iw7-mod">IW7-Mod</a> on Steam.</b>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/status-experimental-orange" alt="status: experimental" />
  <img src="https://img.shields.io/badge/platform-Microsoft%20Store%20(UWP)-0078D4?logo=microsoft" alt="platform: Microsoft Store" />
  <img src="https://img.shields.io/badge/crossplay-IW7--Mod-yellow" alt="crossplay: IW7-Mod" />
</p>

> [!WARNING]
> **IW7UWP is experimental.** Expect crashes, missing features and things that change from one commit to the next. It is not a finished product, so please don't treat it like one.

# IW7UWP

Plenty of players own Infinite Warfare through the Microsoft Store or Xbox app rather than Steam, and that copy is a different build of the game (a UWP app, IW7 6.22, while Steam has 6.23). IW7-Mod only runs on the Steam version, which left those players with no way in.

IW7UWP brings IW7-Mod's features to the Microsoft Store version, starting with the one that matters most: **playing together**. A Microsoft Store player can join an IW7-Mod server on Steam, so both communities end up in the same lobbies.

***You must legally own Call of Duty®: Infinite Warfare on the Microsoft Store*** to use IW7UWP. Unlicensed or cracked copies are **not** supported and will not be given assistance.

<p align="center">
  <img src="assets/github/crossplay.webp?raw=true" width="800" alt="IW7UWP (Microsoft Store) and IW7-Mod (Steam) in the same match" />
  <br />
  <i>Crossplay: IW7UWP on the Microsoft Store version (front window) and IW7-Mod on Steam (behind it), in the same match on Frontier.</i>
</p>

## Project goal

Make the Microsoft Store version a first-class IW7-Mod platform:

- **Crossplay** between the Microsoft Store and Steam (IW7-Mod) versions.
- **The IW7-Mod experience** on the Microsoft Store version: private matches, dedicated servers, the console, dvars, mods and the rest.
- **No hoops to jump through:** start the game from one `iw7uwp.exe`, the way IW7-Mod starts from `iw7-mod.exe`.

## Status

| Feature | State |
| --- | --- |
| `iw7uwp.exe` launcher (Developer Mode, registering the game, launch arguments) | ✅ Works |
| Joining an IW7-Mod server from the Microsoft Store version | ✅ Works (tested on a private match) |
| In-game console, dvars, commands, branding | ✅ Works |
| Hosting a match that IW7-Mod players join | 🧪 Ported, not tested yet |
| Playing in the same match as IW7-Mod players | ✅ Works (players see each other in-game) |
| Full gameplay between 6.22 and 6.23 (weapons, kills, assets) | 🧪 Being tested |
| Demonware emulation (online menus, stats) | 🚧 Not started |
| Map and mod downloads | 🚧 Not started |
| Dedicated servers | 🚧 Not started |

## How it works

The Microsoft Store version can't be started from its `.exe`: Windows has to start it as an app. IW7UWP works with that instead of fighting it:

- **The client is a `d3d11.dll` proxy.** The game loads it from its own folder, and from there IW7UWP patches the game the same way IW7-Mod patches the Steam version.
- **`iw7uwp.exe` starts the game the way the Start menu does.** It turns on Developer Mode if it is off, registers your game folder with Windows if it isn't already, then launches the game. Anything you pass to it, such as `iw7uwp.exe +set fs_game mods/mymod`, is handed to the game.
- **Crossplay speaks IW7-Mod's language.** The connect handshake and player IDs are ported from IW7-Mod, so a Steam server sees a Microsoft Store player like any other IW7-Mod player.

## Install

1. Have an unpacked copy of the Microsoft Store game in a folder of your own, with `iw7uwp_ship.exe` and `AppxManifest.xml` in it.
2. Build IW7UWP (see below), or download a build, and put `d3d11.dll` and `iw7uwp.exe` in that folder.
3. Start `iw7uwp.exe`. The first time, it may ask to turn on Developer Mode (this needs administrator rights) and register the game.
4. To join a server, open the console with <kbd>~</kbd> in the Multiplayer menu and type `connect <ip>:<port>`.

## Compile from source code

- Clone the Git repo via [Git](https://git-scm.com/install/windows) or [GitHub Desktop](https://desktop.github.com/download/). **Do not download it as a ZIP**: the dependencies are Git submodules and won't be included.
- Run `generate.bat` to generate the project solution.
- Build the solution in `build\iw7uwp.sln` with Visual Studio 2022. It builds the client (`d3d11.dll`) and the launcher (`iw7uwp.exe`).
- Optional: create `premake5.local.lua` next to `premake5.lua` with `iw7uwp_game_dir = "C:\\path\\to\\your\\game"` to have every build copied into your game folder and debugged from there. The file is ignored by Git.

## Credits

- [IW7-Mod](https://github.com/auroramod/iw7-mod): the codebase this builds on and the client it plays with
- [s1x-client](https://git.alterware.dev/alterware/s1-mod) *(now **s1-mod**)* and [h1-mod](https://github.com/auroramod/h1-mod): codebase and research
- [immersive-host](https://github.com/nta/immersive-host) by [NTAuthority](https://github.com/nta): research into hosting UWP apps
- [momo5502](https://github.com/momo5502): Arxan research

## Disclaimer

This software has been created purely for the purposes of academic research. It is not intended to be used to attack other systems. Project maintainers are not responsible or liable for misuse of the software. Use responsibly.

IW7UWP is not affiliated with or endorsed by Activision, Infinity Ward or Microsoft. Call of Duty® is a registered trademark of Activision Publishing, Inc.
