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

## Two views (tried in the game)
| Address | What |
|---|---|
| 0x4621e0 | CG_DrawActiveFrame: time in eax; client, 0, 0, 0, running. Called at 0x478d71. Does once-per-frame work only for client 0 |
| 0x438b10 | hands the finished camera (refdef 0x3520338: x y w h, tan x y, eye +0x1c, axes +0x2c) to the renderer, called at 0x462918 |
| *0x3dcb498 | frame being built: +0x144dcc last view, +0x144dd0 number of views, +0x144dd4 views of 0x6d80 bytes, +0x58cc in each: its flat things |
| *0x3dcb4cc | the same for the drawing part |
| 0x6e8b90 | prepares and draws the 3D part of one view; the game does it for the last only (0x6fc112, 0x6fc4f8) |
| 0x72bb30 | clear (device, what, depth, stencil); 0x6e858d clears the whole screen for every view |
| 0x6dd4ce | empties the buffer of batched triangles (*0x42c2030) for every view |
