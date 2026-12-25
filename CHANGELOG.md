# Changes

## v0.1.2 (not yet out)

- Maps made by players: install one as its maker says, and it stands in MISSION SELECT under COMMUNITY MAPS. No other mod is needed. Long lists have pages (LB / RB).
  Which ones were tried: docs/COMMUNITY-MAPS.md
- More room for them: up to 384 MB of map memory, pictures only on the graphics card (`save_memory 0` in wawss.cfg switches that off), more models, sounds, effects and materials
- Player 2 now gets what a map shows to one player alone: grey when down (missing on the game's own maps, too), fog, hands put away and shown again, blur, drops of water, the grey after a
  shock. A scene that holds the view leaves both looking the same way.
- No crash where only one of the two has the sun in sight, and none when things vanish on large maps
- A field of view of 80 for both at the start; saved settings stay
- After a match the lobby is there again, also after one map after the other; a map that breaks off at the start is tried once more, then its message is shown

Not tried, or known:
- Drops of water, shaking, burning and electric effects of player 2 have not been seen in a match yet
- Ripples of water sometimes show for player 1 only (Leviathan)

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
