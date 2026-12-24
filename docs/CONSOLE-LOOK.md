# How the console version looks in split screen (seen in the original, for rebuilding it)
Our halves fill the screen (top/bottom or side by side); the HUD and the behaviour follow the console.

- Lobby: START MATCH, SETTINGS (mission select, game mode, game rules); list on the right: "Player", "Press (X) to join" -> "Player 2".
- Options: Graphic Content, Look Inversion, Aim Assist, Stick Layout (Default, Southpaw, Legacy, Legacy Southpaw), Button Layout
  (Default, Tactical, Lefty, and each Flipped), Sensitivity (Low, Medium, High, Custom), Player Name Indicator, Game Volume, Subtitles.
- HUD of each half, bottom right: points on a red smear (player 1 white, player 2 light blue), gun name, grenade with count, ammo "8 | 32"
  (low numbers red). Round marks bottom left. "Round" + mark in the middle at the start, white -> red, then to the bottom left.
- Points gained: small yellow +10 / +100 left of the points, the number counts up.
- Hints in the middle of the half, with the button picture: "Press & hold [] to buy Kar98k [Cost: 200]", "... to Rebuild Barrier", "[] Reload".
- Teammate: small arrow at the edge pointing to them, name above their head. Down: "Player 2 needs to be revived" and a REVIVE marker with
  arrow, yellow -> orange -> red as time runs out.
- Going down: red flash, then the picture is grey and washed out.
- Pause: the picture of the one who paused grows from its half to the full screen in about 0.15 s, even speed, menu already on it; blurred
  at the end. MISSION OBJECTIVES / PAUSED; RESUME CARNAGE, OPTIONS, RESTART LEVEL (grey for player 2), QUIT.
- Teammate dead (bled out): the other one has the full screen. On respawn it shrinks back in about 0.9 s, even speed; the other half lies
  behind it, its HUD comes after the slide.
- Game over: "GAME OVER / You Survived 1 Round" and the table (points, kills, headshots) in each half; each half has its own end camera.
- Not seen yet: the progress bar while reviving.
- Bleeding out: the picture of the one who is down gets darker and darker. At the end their half shows the teammate's view, and the
  teammate's picture grows over it to the full screen in about 1 s (only seen with the slow recorder, player 2 dying). Assumed to be the same
  the other way round: whoever is alive has the full screen.
- Measured: the slide when the teammate dies takes just under 1 s; their half shows the survivor's view meanwhile, their HUD is gone at once,
  the REVIVE marker goes when the slide ends. The survivor's points dropped by about 10 % (2000 -> 1800), counting down during the slide.
- Seen the other way round too (player 1 bled out): player 2's picture grows from its half to the full screen.
- Game over while one player is already dead: once, on the full screen (no slide back). Both down at the same time: in each half.
- Classic layout, in 1280 x 720: 640 x 458 each, player 1 left, 77 from the top; player 2 right, 181. Background `splitscreen_sidebars_wide`. Same height of view as
  the full picture, less at the sides. HUD in units of 458/480, about 13.5 % further inside at both sides. Who gets the screen grows evenly from there over the other,
  who stays in place and loses their HUD at once.
- The selected line of every menu has the button beside it: left, in the pause menu right.
