# Notes on CoDWaW.exe 1.7.1263 (Steam, 32 bit, base 0x400000)
The code is locked in the file (Steam's wrapper) and readable only in the running game. Nothing of the game is in this repository.

| Address | What |
|---|---|
| 0x594200 | Cbuf_AddText: text in eax, client in ecx |
| 0x7eb28c.. | XInput 1.3: GetState, GetCapabilities, SetState (0x5de940, 0x5ff1a0.. use it) |
| 0x52d8f0 | script function issplitscreen: always 0 |
| 0x64a4b0 | empty: nosplitscreen, splitscreencontrols, xsigninlive |
| 0x66cd60 | script function getlocalclientpos: always the one player |

- Started directly the game needs SteamAppId=10090 in its environment.
- `set zombiemode 1`, `map nazi_zombie_prototype` starts Nacht der Untoten from the console.
- Left over from the consoles: menus and texts of split screen (also "Vertical Splitscreen"), pictures of Xbox and PlayStation buttons,
  button layouts, default_controller.cfg, gpad_* settings with rumble, scripts as readable text that ask for split screen.
