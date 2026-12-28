# WaW Split-Screen

Local 2-player split-screen (Nazi Zombies and the campaign) with controllers for the PC version of Call of Duty: World at War (2008, Steam, version 1.7). The
console versions had it, the PC version did not.

**Status: early test version.** See [CHANGELOG.md](CHANGELOG.md).
- SPLIT-SCREEN in the game's own COOPERATIVE menu, with a lobby and all four maps: Nacht der Untoten, Zombie Verrückt, Shi No Numa, Der Riese
- the campaign for two, from v0.2.0 on: 15 missions with checkpoints, difficulty and competitive scoring (new: nobody has played one from beginning to end yet)
- one above the other, side by side, or "Classic": the two pictures just as on the console
- each player with their own controller (with vibration), gun, HUD, points and settings
- button pictures as on the consoles (inside the mod; pictures of your own in `<game>\glyphs\xbox` or `<game>\glyphs\ps3` are used instead when they are there)
- the look of the console: contrast and shadows, the slides when somebody pauses, dies or returns, button pictures in menus and hints
- played offline; nothing is sent to other players
- maps made by players, from v0.1.2 on: [tested ones with download pages](docs/COMMUNITY-MAPS.md)

Sister projects: [mw2-splitscreen](https://github.com/niclolxd/mw2-splitscreen), [mw3-splitscreen](https://github.com/niclolxd/mw3-splitscreen).

## Install

Download `waw-splitscreen-setup` from the newest [release](https://github.com/niclolxd/waw-splitscreen/releases) and run it: it finds the game
through Steam, installs the mod and lets you choose: start with Play in Steam, with an icon of its own (Play then starts the plain game), or both. Windows may warn that it does not know the program (it is not
signed). Controls and settings: [packaging/README.txt](packaging/README.txt).

So that Play starts the mod, if you choose that, the setup renames the game's program to `CoDWaW_game.exe` and puts a small launcher in its place. Uninstalling
turns that back. Multiplayer (`CoDWaWmp.exe`) is not touched.

Linux (SteamOS, Steam Machine, Steam Deck): download `waw-splitscreen-linux-installer` from the same place and run it in a terminal, `bash waw-splitscreen-linux-installer-VERSION.sh`.
Everything is inside the file; started again it updates or uninstalls. Tried on a Steam Machine.

## How it works

- `src/launcher.cpp`: starts the game and loads `wawss.dll`.
- `src/wawss.cpp` and the headers beside it (`wawss.dll`): hook the game. Player 2 is a second client of the game's own co-op mode, hosted
  locally with no network; the picture is made once per player.
- `src/setup.cpp`: the setup program.
- `docs/NOTES.md`: what is known about the game's code. `docs/CONSOLE-LOOK.md`: how the console version looks and behaves.
- Build: `sh build.sh` (llvm-mingw), with test commands: `sh build.sh test`. Package: `sh tools/package.sh VERSION`.

This repository holds only original code and notes. It contains no game files: you need your own copy of World at War on Steam.

The mod stands on its own feet: [docs/PRINCIPLES.md](docs/PRINCIPLES.md).

## Bug reports

Please use [Issues](https://github.com/niclolxd/waw-splitscreen/issues) and add the file `wawss.log` from the game folder.

## Contributions

This is a personal project and does not accept outside contributions (pull requests are not reviewed or merged).
