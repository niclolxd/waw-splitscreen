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

## A second player on the same machine (tried in the game)
Before the map: `sv_maxclients 4` (1..4 possible), `party_joinInProgressAllowed 1`. Join as soon as client 0 is in the world, later ones only watch until the next round.
| Address | What |
|---|---|
| 0x2547090 | clients, 0x58d30 each: +0 state (2 connected, 3 loading, 4 in the world), +4 state of their machine (10 = map loaded; the scripts wait for it), +0x11108 last command, +0x110f0/0x110f4 messages sent / received, +0x11544 entity, +0x11548 name, +0x11614 last heard of, +0x52bfc test client |
| 0x594d50 | takes a command line apart (text in ecx) |
| 0x62e3a0 | lets a player in; address (24 bytes) on the stack, type 0 = without network |
| 0x62f500 | sends the state of the game (client on the stack) |
| 0x62fc30 | into the world (client in eax, command on the stack) |
| 0x630bf0 | carries out one command of 0x38 bytes (client in eax, command on the stack) |
| 0x52e910 / 0x52e9e0 | getnumexpectedplayers / getnumconnectedplayers |
| 0x23d4ae8 + n * *0x23d4aec | playerState: +4 kind (0 playing, 4 watching), +0x20 place, +0x7c angles of the server, +0xfc grenade, +0x104 weapon, +0x124 view, +0x134 height of the eyes |
| 0x2547084 | time of the server; 0x234fc08 its state (2 = running) |
