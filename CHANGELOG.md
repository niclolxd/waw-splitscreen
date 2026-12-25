# Changes

## v0.2.1 (2026-12-25)

- The campaign for two has the console's own HUD: the strip compass with the objectives and how far they are, the stance, grenades above the ammo, points, D-pad, the state of the tank. It was
  still among the files of the PC game, unused, and is taken from there. The name over the partner's head is as small as on the console.
- Zombies keep the HUD they had
- Seen in four missions (Hard Landing, Little Resistance, Their Land, Their Blood, Blood and Iron), not in the others

## v0.2.0 (2026-12-25)

- **The campaign for two.** In the lobby, GAME MODE changes between Nazi Zombies and Cooperative Campaign, as on the console: 13 missions, difficulty, competitive scoring. A mission leads on
  to the next one, a failed one goes back to the last checkpoint, both can go down and be revived, and in Blood and Iron each drives a tank. Vendetta and Black Cats are for one player in the
  game itself and are left out.
- Maps made by players begin and end without the main menu of their mod: a black picture with the name of the map, then the match, and afterwards the lobby. Its music stays silent, too.
- Questions of a map that ask for the number keys ("1 Normal, 2 Hard, 3 Survival") are answered with the controllers, by each player for themselves (tried with TMG Castle Defence)
- Leviathan: with both dead it sometimes ended with "All stances disallowed for linked player"
- New on the list of tried maps: TMG Castle and TMG Castle Defence

Not tried, or known:
- The campaign is new. All 13 missions were started, five of them fought in for four minutes each by a test program, and four ways on to the next mission seen. **Nobody has played a mission from
  its beginning to its end yet.** Please report what is off, with `wawss.log`.
- The campaign for two uses the same place for its saves as the one for one player: what RESUME offers there can be the mission you played together
- The known points of v0.1.2 below still stand
- On a Steam Machine this version has not been tested
## v0.1.2 (2026-12-25)

- Maps made by players: install one as its maker says, and it stands in MISSION SELECT under COMMUNITY MAPS. No other mod is needed. Long lists have pages (LB / RB).
  Which ones were tried: docs/COMMUNITY-MAPS.md
- More room for them: up to 384 MB of map memory, pictures only on the graphics card (`save_memory 0` in wawss.cfg switches that off), more models, sounds, effects and materials
- Player 2 now gets what a map shows to one player alone: grey when down (missing on the game's own maps, too), fog, hands put away and shown again, blur, drops of water, the grey after a
  shock. A scene that holds the view leaves both looking the same way.
- Crashes gone: where only one of the two has the sun in sight, when things vanish on large maps, a grenade of player 2 whose hands come from the character, the way back to the lobby after
  a second map
- Effects are left out only when neither player sees them
- Runs on SteamOS (tried on a Steam Machine with Proton 11): 60 pictures a second at 2560 x 1440. The questions of the game that need a mouse are answered there. It has an
  installer: `bash waw-splitscreen-linux-installer-v0.1.2.sh`, everything is inside that file
- A field of view of 80 for both at the start; saved settings stay
- After a match the lobby is there again, also after one map after the other; a map that breaks off at the start is tried once more, then its message is shown

Not tried, or known:
- Drops of water, shaking, burning and electric effects of player 2 have not been seen in a match yet
- Ripples of water sometimes show for player 1 only (Leviathan)
- In one night of tests the game stood still for two and a half seconds now and then on one PC, on several maps, later not at all: the cause is not known
- A rare crash in the effects (sparks, explosions) was seen twice before the last changes and not since; its cause was not proven
- On SteamOS nobody has played with real controllers yet

## v0.1.1 (2026-12-24)

- Der Riese and Shi No Numa were too dark with "Console Picture" on.
- More room for custom maps (models, pictures, sounds, effects). Custom maps themselves have not been tried yet.

## v0.1.0 (2026-12-24)

First public test version: Nazi Zombies for two players on one screen, on all four maps.

- A lobby under COOPERATIVE > SPLIT-SCREEN, with MISSION SELECT and settings for both players
- Three layouts: Top and Bottom, Side by Side, and Classic, which looks as on the console
- Who pauses gets the whole screen for the menu; when one player dies the other gets it until the next round
- The console's contrast and shadows (can be switched off), its button pictures, points and ammo
- A setup that lets Play in Steam start the mod, and takes everything back again
- Put right in the game itself: the Wunderwaffe fired at one's own feet no longer lowers one's health for good

Not tried, or known:
- Two people have played it only for a short time so far; most was checked with made-up controllers. Please report how aim assist, vibration
  and tap/hold of the reload button feel.
- The contrast was measured on Nacht der Untoten; the other maps use the same values.
- Linux and SteamOS have not been tried.
- No campaign co-op and no custom maps yet.
