# What to look for next

For whoever works on this, person or AI. The aim: find faults before a player does, and fix each one everywhere at once.

## How to go about it

1. **Say which kind it is.** *Universal*: in the engine or a shared script; fix it there, once, for all missions. *Per game*: the three mods (World at War, MW2, MW3) are separate
   programs; a fault found in one is likely in the other two, so check them the same day. *One scene*: a mission's own script; only then fix the mission.
2. **Search instead of waiting.** Nearly every fault so far was one of these:
   - a script uses `level.player`, `get_players()[0]` or entity 0 (distance, looking at, touching, rumble, who is the target)
   - the engine does something for local client 0 only, or keeps ONE value for both halves (a timer, a list, a fade, a sound channel): the second half uses it up or overwrites it
   - the game believes the second player sits at another computer and waits for a message from there, or sends one there
   - something is worked out from player 1's camera (sound, fog, shadows, effects, level of detail)
3. **Test the players apart.** Player 1 stays at the start, player 2 goes far ahead alone; then the other way round. Side by side nearly everything looks right.
4. **Measure before and after** with a line in the log of a test build, and count. "Sounds right" is not a result.
5. Write down what was not tried, here and in the changelog. Take a line out only when it was seen in play.

## Known open in World at War

- [x] The two faults of MW2 and MW3 are not in this game (read in the code 2026-12-27, not measured): the shouts already go by the nearest player (`nearestPlayer`), and no spoken line is held back for "the other computer"
- [ ] Shared scripts that look only at player 1, found by searching, not looked at closely: `combat_utility` lines 158, 557, 1497, 1507 (whether to throw or fire near a player), `battlechatter` 1774, `_spawner` 2975 and 4405 (whom new soldiers follow),
      `_flak88` 426, `_utility` 6050, 6097, 6821
- [ ] The scripts of the campaign missions have not been searched for `players[0]`, `get_players()[0]` and `level.player` yet: do that next, mission by mission
- [ ] see1: both players stand inside each other in the opening (`play_player_anim_intro`: player 2 needs a place of their own)
- [ ] see1 after Vendetta: brown fog for player 1 (started directly it is right)
- [ ] Black Cats straight after Eviction: it failed at once (player 2 drowned, fixed 2026-12-28), and the user came past it only because the second try was quicker. Try the start again coming from another mission
- Slow motion after a failed mission: fix seen working 2026-12-28 (speed 1 at once after the restart)
- Eviction and Ring of Steel played through by player 2 on 2026-12-28, no crash
- [ ] Ring of Steel, the gun on the tank (user, 2026-12-28): "the overheat smoke coming out of the barrel was overkill". An MG42 on its stand makes one flash effect per shot with player 1 (105 in 9.5 s, not doubled); the gun on the tank is not measured yet, nor where its bullets land. It fired 11:06:09 to 11:06:47 in the log
- [ ] Mounted guns: shots started too low and beside the eye (both players; fixed 2026-12-28, measured with player 1 on the MG in Ring of Steel). Player 2 has yet to try it, best at the MG42 on the balcony in Vendetta
- [ ] Panzerschreck of player 2: something is off, not found yet
- [ ] Vendetta: player 2 stuck behind player 1 in the fountain; Reznov says one line twice
- [ ] Shadows for player 2
- [ ] Banzai grab seen by the other player: the attacker rose some 20 units off the ground (seen 2026-12-28 in Breaking Point; the movement is made for the eyes of the one held). Let down in the other half now, not tried yet. Look at: his feet on the ground, no jump at the start and end, shooting him off where he is seen, the view of the one held unchanged, the one held not floating either.
- [ ] Heart of the Reich: starts for two again (seen 2026-12-28). Both wake up with a blur that ends for both: not tried yet.
- [ ] One sound for each reload and each thing picked up, for player 1 and 2 (changed 2026-12-28, not tried yet).
- [ ] Small things far away (the benches of the Reichstag, Heart of the Reich): no popping in side by side and classic, and still enough pictures a second. Changed 2026-12-28, tried only by changing the setting in the running game.
- [x] A banzai attacker can be shot off the other player at any moment, also after the stab: tried by the user (2026-12-28).
- [x] Banzai attack seen by the other player (Breaking Point): attacker on the ground, the one held lies on the floor; one sound per reload; Heart of the Reich begins and the blur ends for both (2026-12-28).
- [x] End of Downfall: the slide to the whole screen for the one with the flag, side by side, above each other and classic, either player, up to the raised flag (2026-12-28).
- [x] End of Downfall for two: the German shoots and fights with Reznov, seen in both halves (2026-12-28).
- [ ] The driver of the boat in Little Resistance (arms out, floating): perhaps the same cause, repaired with it. Look again.
- [ ] Mounted guns of player 2: the holes were where player 1 looked (pictures of 2026-12-28, Breaking Point); fixed the same day, to be looked at with player 2 at a gun
- [ ] Changed, not tried: detonator kept after player 2's last satchel charge, cross/A from prone, the L1 hint that stayed, fog of the last mission for player 2, a banzai attacker does not grab a player who is down,
      the anti-aircraft gun, the whole flight of Black Cats
- [ ] Solo missions for two apart from Vendetta and Black Cats
- [ ] Steam Machine: this version

## The same list for every mission (tick per mission, players apart)

- [ ] Start, checkpoint, restart, both down, mission end, on to the next one: nothing left over (fog, messages, hints, sounds)
- [ ] Each player: every weapon kind, mounted guns, grenades, knife, picking up, swapping; bullet holes, shells, muzzle flash, sound of both
- [ ] Each player: hints and buttons of their own pad, objective markers, compass, stance, ammo, hit marks, damage arrows
- [ ] Enemies: shout, see, chase and shoot whichever player is near; areas that send enemies also react to player 2 alone
- [ ] Vehicles, companions, doors: do they wait for player 1 only?
- [ ] Rumble, shaking, slow motion, flash, blur, water, night vision: in the right half, and both when both are hit
- [ ] Radio and speech: every line once, none missing, the mission goes on after it

## Found while playing on 2026-12-28 (test build after v0.3.0), still open

- Little Resistance, boat ride: the driver of the players' boat stands with his arms out and floats instead of sitting and driving. The script gives him one looping animation right after he is made (`drive_idle`,
  `crew_lvt4_peleliu1_driver`), so perhaps that order was lost, as it was for the things players are tied to (`on_orders`). To find out: do both halves show it, and does the game without the mod?
- Little Resistance, on the beach: player 2 (30 health) died at once from a hit of 37 instead of going down. The kind of damage was not known; the test build writes it down now ("player 2 hit").
- Player 1's Start did nothing after leaving the options with B (simulated controller, the game not in front): to be tried with a real one.
- Done the same day: Semper Fi and Little Resistance played through from beginning to end by player 2 (easiest difficulty, side by side in the second one), with revives, the rockets by radio
  and the hidden ray gun, no crash. Player 1 was moved by a test script.
- Hard Landing played through by player 2 the same day, no crash. Failed once at the AA guns: down, and the test script for player 1 did not manage to revive.
- Vendetta (from the duel with the sniper on) and Their Land, Their Blood played through by player 2 the same day, no crash, the next mission came by itself. Riding on a tank and getting off works for player 2; both players on a tank each: not tried
- Burn 'em Out and the mission after it (pel1b) played through by player 2 the same day, no crash.
- Blood and Iron played through by player 2 the same day, no crash.
- Blood and Iron: player 1's tank tried with controller input (drive, reverse, steer, turret, cannon, aim, flamethrower): all work. The game reads player 1's controller only while its window is in front; player 2's is read directly.
- Blood and Iron, "the cannon does not reach far targets" (user): no fault of the mod. The game's own settings of the cannon (see2_ot34_turret, destabilizeDistance) let the shell swerve at random after a distance; the setting is 1800 units; 132 of player 2's shells recorded, 17 flew off the map; the two long ones whose whole path was recorded went straight for about 2000 units and then swerved. Player 1's cannon was not compared over a distance
- [ ] Blood and Iron: "flickering" seen by the user, not found for certain. Each shot of the cannon makes the half of the one who fires dark in one picture (0.56 to 0.27) and light again over about 20, for both players; compare with the game alone
