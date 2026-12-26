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

## Player 2's own client game (works in the game: `own_*` in wawss.cpp)
Share the world (entities, effects, scripts, animations), swap only eyes, gun and HUD, and feed it with the server's own picture for client 1.
| Address | What |
|---|---|
| 0x34732b8, 0x15dab8 bytes | client game: +0x18 newest snapshot, +0x24 / +0x28 the two in use (snap, next), +0x2c two buffers of 0x55620 |
| 0x351df2c.. | between the two (0..1), +4 time of the frame, 0x351df34 time; 0x351df50 predicted playerState (0x20ac), 0x351fffc own body, 0x3520338 camera |
| 0x3530420.. | animations and the data of players (0x35b7e48, 0x594 each) and actors (0x35b9498, 0x458 each): shared |
| 0x35d39f0 | entities, 0x2d4 each, numbers below 0x400; 0x339cc40 above, 0x31c each: shared |
| 0x674480 | takes in new snapshots (called at 0x4622e1); 0x673380 next, 0x673030 step on, 0x672e00 the first |
| 0x63a490 | copies snapshot N (stack) to esi |
| 0x666370 | predicts player 1 from the commands (called at 0x4625ef) |
| 0x461170 | moves the animations on (called at 0x462498): once per picture |
| 0x464bf0, 0x465160 | gun in hand; objects 0x1fe58c8 (2 bytes each, the gun from 0x800 on), 0x3463c40 per weapon 0x48 |
Snapshot: +0 flags, +4 ping, +8 time, +0xc playerState, +0x20b8 numbers of entities, players, actors, small things (+0x20c8, 0x2c each),
+0xe4cc entities (0x118), +0x544cc players (0x94), +0x5471c actors (0x78), +0x5561c number of the last message.
Server: frames of a client at +0x11624 + (n & 15) * 0x20dc, n = +0x14: playerState, +0x20ac numbers of entities, players, actors, +0x20b8 their
first ones, +0x20c4 / +0x20c8 small things, +0x20d8 time. Lists of client c (rings): 0x300dc30 + 4c entities (length *0x300dc14), 0x300dc40 players
(*0x300dc18), 0x300dc50 actors (*0x300dc1c), 0x300dc88 + 4c small things (*0x300dc84).
Player 1's own body is not in player 1's list: it comes from player 2's.
0x6f56e0 ends the list of flat things of a view: once for each view, else the first goes on with the list of the second. Behind 0x92c0ec (8 bytes) lie settings, not swapped. The small things stay empty for player 2 (marks on the shared bodies, 0x672560).

HUD: 0x47a1c0 (structure in edi; x, y, w, h on the stack) fills the placement 0x957318 for a picture of that size; 0x957360 and 0x9573a8 are those for
the whole screen. Tried: a whole match of Nacht der Untoten (90 s) until game over, both players down, back in the menu.

Sizes of script texts (31 in the playerState from +0xbd4, 0xac each, size at +0x14) travel as (size - 1) * 10 in six bits; `take_snapshot` does the same.
Weapons: 0x8f6770 list of definitions, +0x154 kind (0 gun, 1 grenade, 2 item, 3 second mode), bag at playerState +0x7fc (bits), chosen one 0x352b584.
Start: `wawss.exe -game FOLDER -split -map nazi_zombie_prototype`. Pads: src/pads.h, first one found is player 1's.

Texts: 0x6f5f10 draws (colour in ecx), 0x6e8da0 measures (text in eax), 0x5c7530 names the key of a command (room in eax): src/buttons.h puts our button
pictures there. The game keeps numbers in xmm registers across such calls: put them back.
Menus: they follow the pointer only. Does an entry show now ("visible when")? 0x5ce930, entry in eax, client in edi. 0x208e920 (+0x834 open ones, +0x874 how many), entries at menu +0x11c (+4 place, +0x4c, +0x50, +0xb4 type, +0xfc action);
0x475890 key event. Bit 0x10 of 0x3058424: a menu is open. The pause shows the picture of who paused, on the full screen.

Start: Steam's wrapper unlocks the code from the front to the end while the program begins: check places up to the end before patching. Several threads ask
Windows for messages (0x5fec60, also while files load); the main loop is the oldest thread. In fullscreen the game sleeps until it is in front.
Run in short tests: nazi_zombie_prototype, _asylum, _sumpf, _factory.

0x92c088 (4 numbers, x y w h from 0 to 1): the part of the saved screen that belongs to a picture, for the effects after an explosion (flat commands 2, 0xf,
0x10). Without it player 2 saw player 1's world while hurt. Aim assist 0x4036c0, its knowledge at 0x8e8690 and 0x8e9a80; commands of the prediction 0x30fd700,
their number 0x30ff300. A step of the server sets a client's last command time back: keep an own note. cl_paused *0x1f552c4, sv_paused *0x1f9645c (+0x10).

Menus: list at 0x208e920+0x30, number +0x830, open ones +0x834 (number +0x874). An item: name +0, rectangle +4 (x y w h, alignment +20 +24), a second one +0x1c.
"main_online" is COOPERATIVE: the lines from "hostlan" on are moved down by 24, SPLIT-SCREEN stands below HOST ONLINE as on the console.

## Pictures, effects and layouts (2026-12-24)

| Address | What |
|---|---|
| 0x35203c0.. (refdef) | film settings of the picture: brightness +0x3d8, contrast +0x3dc, desaturation +0x3e0, tint of the dark +0x3cc, switch +0x3e5. Contrast x 1.17 and brightness + 0.034 give the console's picture (measured on Nacht der Untoten only) |
| 0x6e8439 | clears the one picture of depths, whole: the second view may clear its own half only |
| 0x6dc4e0, called at 0x6dd33f | the sheet that sets a view's depths to "far away" before they are drawn; slot by number of the player (4 of 0x30 at 0x4676298), placed from the corner of the screen but drawn from that of the view |
| 0x16a3b98, 0x16a2068 | fx_cull_elem_spawn (on), fx_cull_effect_spawn: effects out of sight of the LAST camera do not begin. Off in split screen, or hits of player 1 leave no holes and no dust |
| 0x4aec0b | holes only within 1500 (0x8af7a4) of that camera |
| 0x4a9800, 0x4a8740 | draws the holes in the world; asks for a new one. List begins at 0x16aa54e, 0xffff is empty |
| 0x6e81b0, called at 0x6e8a09 | the flat things and finishing of a view, in turn. With 0x6e8b90 the order can be turned: the later view covers the earlier |
| 0x6f6c90, called at 0x478ddb | begins what covers the whole screen, before the menus: the background of the classic layout |
| 0x44c070 | place of a line of the scripts; kind in edx, lowest 3 bits up/down (1 from the top) |
| 0x6e9c00 | a material by name |

`splitscreen_sidebars(_wide)` still lies among the game's pictures: the console's background. Test help: `!on NAME 0/1` sets a switch the console protects
(r_showFloatZDebug shows the depths), `WAWSS_POWERS=1` starts Insta-Kill and Double Points.

What the server tells one player alone (texts in client +0x33c*4 + (n & 127) * 0x208, read by 0x45ac30 for player 1): `d NUMBER LENGTH TEXT` a config string of their own (hex; 0x588 0x589 0xbb3
0xbb4 0xbb5 colours, 9 fog, text by number of the player), `{ }` hands shown, hidden, `|` `A` blur, `4` double vision, `0` water, `X` shaking, `a` weapon, `v` settings. Untouched single player is the measure:
`!compare 1` writes the state of both side by side, `!mod FOLDER|MAP` runs a map for one.

| Address | What |
|---|---|
| client +0xc, +0x14, +0x50, +0x1161c | last message confirmed, number of the next, parts not sent yet, when the next is due. Unconfirmed, every picture is packed whole: 58 instead of 134 a second with 512 things |
| picture (0x3dcb498) +0x13b130 | which lights throw shadows, once for a picture: with two views the last one's |
| picture +0x92f00, +0x13b154 | orders to draw and their number (0x8000 at most); place in the list of parts (from +0, number +0x13b158, 0x40000 bytes) in the low 16 bits |
| 0x3bf39d8, 0x82a858 | age of the saved picture; table of the flat commands |
| 0xd04cb0 + n * 0x4c, 0x9bd454 | names of the files in memory; 1 while one is read |

`_callbackglobal.gsc` announces everyone but the first player half a second late ("spawned_player"); maps take that for a second life.

## The campaign (v0.2.0)
- `IsSplitScreen()` 0x52d8f0 always says no in the PC game; the scripts still hold the console's rules (next mission, leaving out those for one player). We answer yes for `coopGame()` (behind
  the call stand 5b 01) and once `ui_nextMission` is 1, no elsewhere (fog, view distance, water, drones).
- `arcademode` (bool) is taken back at each start that is not online: set again in states 5 to 8. 0x636a30 (points or online?) is asked only by the saving: no for a mission for two, or the saves stay in memory.
- Jump points of the developers: `set start NAME` while the mission loads (add_start in the scripts); that of Downfall's end stays black without the mod, too.
- Menus of scripts: names 0x305d5fc + [0x305cfc4 + 4 i], open 0x5bbb40, close 0x459a40, keys in the menu at +0xd4 (key, action, next), answer = notify "menuresponse" (0x1f33d92).
- HUD of the missions: ui/hud_splitscreen.txt (compass_ss, stance_ss, weaponinfo_ss ..) lies in common.ff; the name of the file is the argument at 0x66344b (ui/hud.txt otherwise). Its parts reach 52 units
  below the safe edge. `hiDef` 0 brings the large variant for old televisions.

## Scenes, and what each player has alone (v0.2.2)
| Address | What |
|---|---|
| 0x635df0 (called at 0x6360bb) | makes up commands for a client without a line, buttons at random: not for player 2 |
| client data 0x46de3b0 + 0x87a28 + n * 0x594, +0x520 | the thing a player is tied to; the server sends it to that player alone, and what it is to play, too. Both are added to player 1's snapshot (0x674436) |
| snapshot +0x20c4 / +0x20c8 | orders to play animations, 0x2c each: slot, kind, time, number, thing at +0x10, animation. Carried out in 0x672560, ticked off at 0x35c1fa0 + slot * 0x2c |
| 0x460420 | puts the view on that thing; notes of the last picture at 0x35ce804 (0x18): one per player |
| 0x436f20, 0x4decbb4 | the black that fades; when it was last drawn: one per player |
| 0x60f990 at 0x46262b | moves one's own body on; player 2's is in player 1's list already |
| 0x473c70 (called at 0x5c9265) | draws a message window; 2 is what people say. The text comes in at 0x63b4d0 |
| 0x22c3408, 0x38 each | playing animations: +2 next, +4 first child, +8 number, +0xa a leaf, +0xc its data (name first), +0x10 time, +0x24 weight, +0x28 speed. Root: *(tree + 4) |

## Settings for one player (v0.2.3)
- `SetClientDvar` is message `v NAME "VALUE" ..`; the client puts it into the one set of settings (0x45a870). Player 2's lie in `src/told.h` and are in place while their half is made. A setting: flags
  +8 (0x4000 made by a map), kind +0xa (0 yes/no, 1 number, 5 whole number, 7 text), value +0x10. Left out: what server or renderer read (`r_`, `bg_`, `perk_`, `player_`), and `cg_fov`.
- 0x47a300 (x alone) and 0x47a450 (x, y, w, h) turn units into pixels; kinds 1 left, 2 middle, 3 right.
- Aim assist, compared with the program of the PS3 version: all 41 settings (aim_..) have the same values and the stick curves (view_input_N.graph) are the same; only aim_lockon_enabled is off on the PC. Missing on the PC is the code for aim_autoaim (0x402e60 only clears its notes): see auto_aim. The picture size the areas are measured against (0x8e8690 + 0x74, + 0x78) is noted once on the PC and for each picture on the PS3. gpad_stick_deadzone_min: 0.2 on the PC, 0.15 on the PS3.
- Elements of maps go through 0x44c070 instead (structure in eax, kinds in edx: bits 3 to 5 across, 0 to 2 down); kind 0, the 4:3 area, is worked out right there.
- Client scripts run for player 1 only. What the server tells them ("9 0 WORD", setClientSysState) comes for player 2 as well; WORD as the name of a vision set is set for player 2 by the mod.
- 0x94c9a0: the line being put together for the developer window, 512 characters, the count at 0x94cba0; without a line break it grew until the game crashed (guard at 0x471656; "!lines 400 0" in a test build shows it).
- The menus a map opens are the 32 of `asked_name`; the server must go on while one is open, or its answer never arrives.
- The game does not take a view of exactly 90 degrees from player 1 in tests that set it; 91 works.
- Tests: the clean-up of one run closes the game of the next if that starts too soon. Wait for the script, not only for the program.
- A script that runs 2500 ms without a wait is ended (0x6962e8, looked at only when a loop jumps back) and the game stands still meanwhile: "potential infinite loop in script" on channel 0x17
  (0x59a170). Test builds log it with the places of its callers in the code (base [0x3882bb8], calls [0x3bd470c], 0x18 each); `WAWSS_LIMIT` sets the time. A list that is not there
  makes `for (i = keys.size - 1; i >= 0; ..)` endless.
