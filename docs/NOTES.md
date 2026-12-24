# Notes on CoDWaW.exe 1.7.1263 (Steam, 32 bit, base 0x400000)
The code is locked in the file (Steam's wrapper) and readable only in the running game. Nothing of the game is in this repository.

| Address | What |
|---|---|
| 0x594200 | Cbuf_AddText: text in eax, client in ecx |
| 0x5f95b0, 0x5f8e60 | the game's own controller code: XInputGetState(0), XInputGetCapabilities; state at 0x2299178, 0x7c bytes for each controller |
| 0x52d8f0 | script function issplitscreen: always 0 |
| 0x64a4b0 | empty: nosplitscreen, splitscreencontrols, xsigninlive |
| 0x66cd60 | script function getlocalclientpos: always the one player |

- Started directly the game needs SteamAppId=10090 in its environment.
- The built-in controller support works: `exec default_controller.cfg` binds everything as on the console. Only controller 0 is read.
- `set zombiemode 1`, `map nazi_zombie_prototype` starts Nacht der Untoten from the console.
- Left over from the consoles: menus and texts of split screen (also "Vertical Splitscreen"), pictures of Xbox and PlayStation buttons,
  button layouts, default_controller.cfg, gpad_* settings with rumble, scripts as readable text that ask for split screen.
