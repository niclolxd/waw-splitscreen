# Changes

## Not released yet

- Nacht der Untoten Reimagined: hands, watch and guns glared white and orange outdoors, for both players. The shine is off in this map only; the setting itself and all other maps stay as they are (compared side by side in the map)
- Steam Machine, Steam Deck, Linux: many sounds were silent, among them the boards with their cha-ching, the start of a dog round and "Fetch me their souls": Proton cannot play their format (xWMA). The mod now reads these sounds itself, with a decoder written after FFmpeg (LGPL 2.1 or later, see src/wma.h and docs/LGPL-2.1.txt). Boards checked in a recording of the game; Windows is unchanged

## v0.3.3 (2026-12-28)

- Taking aim no longer swings the sight onto an enemy, with any gun, in any map, for both players: slower and shorter pulls were tried in play and none felt right. The slower turning while an enemy is near the crosshair stays

## v0.3.2 (2026-12-28)

- Aim assist: taking aim could yank the sight by up to 22 degrees, most of all with a wide FIELD OF VIEW: the area in which it grabs an enemy was measured on the screen. It now covers no more than the console's angle, one pull is at most 7 degrees up or down and 9 sideways, and it is about a third as fast as before
- Aiming ends a sprint, for both players, as in MW2 and MW3; the PC version kept running until the sprint was over (confirmed in play)
- Select shows the score board in zombies, for both players: the game had it for online matches only, and player 2's Select did nothing (seen side by side, in a map made by a player)

## v0.3.1 (2026-12-28)

- Mounted guns: the bullet holes of player 2 were always where player 1 looked, however player 2 turned the gun
- Campaign: player 2 keeps the detonator in hand after throwing the last satchel charge; it was swapped for a gun (not tried yet)
- Shooting a banzai attacker off the other player did nothing one could see: the place aimed at was wrong and he died only when the struggle was over. Now a hit on his body, or a stab close by, kills him at once, at any moment of the struggle, and the player is free. Who has been stabbed already goes down all the same and can be revived
- Campaign: a banzai attacker grabbed a player who was already down, who then sank into the floor (fixed, not tried yet)
- Campaign: to the other player, a banzai attacker rose off the ground while he had a player down. He stays on it now and is hit where he is seen, and the one he holds lies on the floor instead of half in it
- Campaign: Heart of the Reich did not start for two ("Server script compile error"): one of its scripts was taken for one of Vendetta
- Campaign: player 2 stayed blurred from the start of Heart of the Reich on
- A reload of player 2 was heard twice, the second time with the sound for somebody else (the same for all pistols) and late; picking up a gun or ammunition as well
- Benches, lamps and other small things vanished nearer than in the normal game with the views side by side, and popped in and out. Now they stay farther than in the normal game, in all layouts (fixed, not tried yet)
- Campaign: figures of a scene that are shown after it has begun stood with their arms out or were not seen at all: the German on the roof at the end of Downfall, whom Reznov fights
- Campaign: in the last scene of Downfall the picture of the one with the flag slides over the whole screen, as when the other has died: meant that way on the console, left out of the PC game. In all layouts
- Black Cats, begun after another mission of the campaign, failed in the first second: player 2 begins in the sea and drowned at once, because the clock runs on from mission to mission (not tried yet)
- Mounted machine guns, both players: many shots left from about 8 units below and 7 beside the eye and could hit the wall the gun stands on. The game keeps a wrong position of the gun when something asks for it at the wrong moment; now it is worked out anew. Measured with player 1 on a gun: every shot starts where it should
- After a failed mission the game stayed in slow motion at the checkpoint
- The difficulty chosen for the campaign was never taken over: every mission was played on Regular. Now it is the one chosen (not tried yet)
- Player 2's view no longer tilts to and fro on the boats of Little Resistance; it did by up to 2.7 degrees, 20 times a second
- After calling in the rockets with the radio player 2 was left with the pistol; now they get back the gun they had
- Player 2 could end up with an empty grenade in the hand after going back to a checkpoint: the gun they had before was remembered from the mission before (not tried yet)
- The click of an empty gun was heard twice for player 2 (not tried yet)
- Vendetta: the deadly shot of the enemy sniper was up to eight bullets at once, heard as several shots (now one)
- Vendetta, under the burning beam: player 2 is burnt and shaken like player 1, and their view no longer jerks to the side when one animation of the scene follows another
- Vendetta: the scene in the burning house ran once for every player, all at the same time: two beams in one, everybody burnt twice, and Reznov said lines twice ("We need to find a way out!"). Now it runs once (not tried yet)

## v0.3.0 (2026-12-28)

- The setup asks how the game shall start with the mod: with Play in Steam (as so far), with an icon of its own while Play starts the plain game, or both. Run again it changes that.
  Not tried: starting the game from the new icon on Linux
- **Black Cats and Vendetta for two.** Both are missions for one player in the game; the mod makes them missions for two and puts them where they belong in the campaign.
  - Black Cats: you sit across from each other in the flying boat, one at each window, or at the front and the rear gun, and change over with six seconds' notice. Player 2 opens the hatch,
    falls out of the plane and climbs back in; both pull sailors aboard and both have enemies on their side. Not flown through
    from beginning to end by two players since the last changes
  - Vendetta: two snipers. Both wake up in the fountain and both get a rifle; the German sniper hunts whoever shot last; both lie under the beam, jump out of the window, are thrown down by the tank and
    end up in the river. Whoever is left behind a closed way is brought along
- The film before the next mission of the campaign ran on over both halves while the mission had begun already. Now it is shown once over the whole screen, the mission waits, and either player skips it with a button
- Campaign: when a dog has thrown one player down and the other shoots it, the gun comes back (the game knew no second player there)
- With many soldiers around, player 2's gun and hands could disappear until they were revived: a list of the engine (128 things drawn in a special way) was full with two views. Things drawn alike share a place now (measured: 5 of 128 in use at the start of a mission; the long fight in which it happened has not been played again)
- Player 2 hears the shots, voices and explosions around them, not only their own gun (measured, not yet listened to by a second player)
- The scripts for background sounds and breathing ran up to three times too fast with two views: the panting of a hurt player was heard double
- Campaign: player 2 can throw satchel charges, and can sprint again without letting go of the stick first
- Campaign: the D-pad beside the satchel charge is the one of the player's own pad, and the number beside it is no longer cut off in the classic view
- The flame of a flamethrower came from two guns in turn (the one before the eye and the one the figure holds); now from the one a player sees. Its roar was missing for both players
- Doors of wrecked trucks no longer float beside them, moving as the players move: the joints of figures belong to the eye of the last picture, not to a player
- Bunkers, bushes, grass and sandbags no longer vanish in player 2's half where much is in sight: the engine can light 3072 pieces of scenery at once, both views share them, and now there is room for 7168
- Campaign: a banzai attacker who has one player down can be shot off by the other
- Player 2's compass shows the objectives, on every map; it had none
- The scope of player 2 was black while aiming
- Every shot of player 2 was heard twice
- Player 2, lying down: circle or B goes up to a crouch, cross or A stands up; it was the other way round (cross or A not tried yet)
- The button of a hint that goes away by itself stayed on the screen ("Press L1 to throw molotovs"; not tried yet)
- Player 2 took fog and colours of the last mission along into the next one (not tried yet)
- Player 2 can hold their breath to steady the scope
- Vendetta: under the beam neither player sees the arms and the body of the other in themselves (not tried yet)
- Vendetta: player 2 rolls as player 1 does after the jump out of the window; their camera jerked (not tried yet)
- Vendetta: the hint to crouch or lie down goes for each player when they have done it
- Vendetta: the players' bodies are no longer bent out of shape. The mission has no body made for a player; the one they borrow now gets the six bones it lacked. Seen lying, crawling and prone with the rifle; crouching, running and aiming not looked at yet
- Player 2 hears the full sound of a machine gun on its stand and of an anti-aircraft gun they sit at (the anti-aircraft gun has not been tried yet)
- Black Cats: swimmers move smoothly, boats far away stay in the picture longer, and nobody is hit by a boat they cannot see (these three have not been tried yet)
- Back at a checkpoint that was saved while a scene had the guns put away, player 2 had no gun any more
- Player 2's view no longer jumps ahead for single pictures (seen on every map, most of all while moving fast)
- Aim assist as on the PS3, compared with that version setting by setting. The pull of v0.2.2 (slow, against the stick, "spongy") is gone. Instead, in zombies and in the campaign:
  - at the moment you take aim the sight goes to an enemy near the middle, four times as fast as before, within the range of the weapon, and your stick counts beside it
  - the areas around an enemy in which the aim slows down and follows have the right size in both halves (in the classic view player 1's were half as wide as they should be, player 2's had another size)
  - the sticks have the console's dead zone (PlayStation pads 15 %, Xbox pads 20 %), round for player 2 as well (it was about 25 %, each direction by itself)
  - the sight goes to an enemy only for a controller, not when player 1 takes aim with the mouse
  - all of it is off with "Aim assist: off", except the dead zone
- The round Xbox buttons are as large as the PlayStation ones (in the console's fonts they are a tenth smaller)
- Maps that paint the frame of their whole HUD as one picture (Abandoned School): it was stretched, and round and ammo stood beside their boxes. Both players see it as on the full screen now
- Menus of maps: with a controller the selection went to entries that were hidden at the moment (Comosea)
- Maps without a list of their own (mod.arena): the largest file is the map. Of Comosea the wrong one was taken
- A map that breaks off at its start with "Could not find .." is started once more by itself, as with the other error of this kind (not seen at work yet: it happened once in six starts of Abandoned School)
- Buttons have the size they have on the consoles, measured in the fonts of the console versions; the D-pad beside the mines, too
- Zombies, classic view: "Press & hold .. to .." and "Reload" are as large and in the same place as in pictures of the PS3 version
- Lobby and settings: the text stands in the middle of the highlighted line
- Button pictures: after about three of them on the screen everything drawn later was missing, texts too (each was made of hundreds of small rectangles, and the game's list of things
  to draw was full). Each is one picture now
- Zombies: the D-pad beside the mines is the one of the player's own pad with the direction lit, instead of a tiny one in brackets
- The simple drawn buttons of older versions are gone; if a picture cannot be read, the name of the button stands there
- Things a map shows to one player only (the symbols of Abandoned School) are each player's own: player 2 saw those of player 1, or none
- A menu that a map opens no longer stops the game behind it: the choice was lost (Comosea: "Objectives: Yes" did nothing). The pause menu stops it as before
- Player 2 sees the lightning over the picture in an electric trap
- Maps that change the colours through their client script (UGX Cabin): player 2 has them, too
- A crash of the game after some minutes in maps whose script keeps reporting a mistake (UGX Cabin, after eight): the line for these messages ran over its end
- Texts of maps that begin left of the middle part of a wide screen (subtitles of UGX Cabin) lost their first letters in a half
- Tried with a test program: all 27 buttons in four sizes, an Xbox pad and a PlayStation pad for either player
- Walked through for two, with test commands that move the players and give points and weapons: the quest of Abandoned School, the objectives of Comosea, the escape from UGX Cabin, Electric Cherry in Der Berg and its Mule Kick lift (all three teleporters linked, bought by player 2), the hidden songs of Abandoned School and UGX Cabin, the radios of Empty Walls and Nacht der Untoten

Not tried:
- Black Cats and Vendetta by two people: an earlier state of Black Cats was played through by two people, the present one flown from start to end by a test program; of Vendetta each scene was tried by itself. How hard they are for two only a real round can tell
- The recorded voices speak to one soldier, also where player 2 is meant ("Locke!")
- The new aim assist with real controllers in real hands (tried with a test program for both players: beside zombies and in the mission in the Reichstag the sight went to the enemy)
- Those quests played by hand from start to end; the tune Der Berg plays by chance in its first round
- Known: in the classic view long objective lines of Comosea are cut off at the right edge; at the end of a match the table of points stands in the left half only

## v0.2.4 (2026-12-25)

- **The buttons in hints, menus and labels are pictures, as on the consoles**: the mod carries a picture of every button, in an Xbox set and a
  PlayStation set, and draws the one that belongs to the controller in that player's hands (DualSense or DualShock 4: cross, circle, square, triangle,
  L1..R3; Xbox pads and the Steam Controller: A, B, X, Y, LB..RT). With two different pads each half follows its own.
- A picture of your own is used instead when it lies in `<game>\glyphs\xbox\...` or `<game>\glyphs\ps3\...` (same file names, PNG). None is needed:
  the mod works without that folder.

Not tried:
- The PlayStation pictures were seen in the lobby and the Xbox ones in the lobby and hints; the D-pad cross of the equipment row is drawn by the
  zombie HUD, not looked at with the new pictures


## v0.2.3 (2026-12-25)

- **Leviathan's quest works for two, from its beginning to "You escaped Leviathan".** Its four buttons that count for 3.5 seconds each want no four players: each takes the two of one long side of the room
- What a map tells one player alone is player 2's own now: the hints of Leviathan ("Press and hold X to pick up ..."), its ammo and equipment, how the gun is held, and parts of the HUD of other
  maps. Player 2 saw player 1's before
- Hints that a map puts in the middle by counting from the edge of a wide screen stand in the middle of each half
- Classic layout: the name of the weapon covered the ammo in maps with a HUD of their own
- **The game no longer stands still for 2.5 seconds, over and over, on some maps.** With two players and more than four zombies near, a character is to shout something. Where a map has no such
  recording a script of the game ran in circles until the game ended it (seen on Backlot, 91 pictures a second there now without a gap)
- Backlot: player 2 was given the points challenge at the very beginning
- Shi No Mori: a script searched for player 2 without an end at the start (2.5 seconds again), and their names and points were not shown afterwards
- Nuketown (zm_nuked): hands, guns and cars shone like chrome, white in the sun, for one player as well. The map was published with a help for makers of maps switched on (`r_specularMap 3`,
  "replace all specular maps"); it is off now
- Classic layout: mines and what else lies on the D-pad stand in the middle at the lower edge, with the cross beside them, where the console has them

Not tried, or known:
- The quest was played by a test program that stood at each place at once and shortened the waits (the digger, the souls, the price of the last panels), not by people. Two of the three panels of
  step 5 have to be hit through windows; that throw was made easier for the test
- None of the scripts of the other maps asks for more than two players for a quest; those were read, not played

## v0.2.2 (2026-12-25)

Found by playing the campaign for two by hand, most of it in zombies as well:
- Player 2 can hold a grenade. They threw all of them at once, and in between the gun was gone or changed: the game made up commands for players without a line, with buttons pressed at random
- After a checkpoint player 2 stood in a red picture with the view on the ground and no gun, and reviving them seemed to do nothing. Both begin properly now
- Scenes that hold the players (the opening of Semper Fi): player 2's picture shook, and player 1 fell back into the hut before its end. Player 2 is dazed after it, too
- Player 2's body moved twice as fast as it should in player 1's picture, most of all when sprinting
- While one is down the other hears everything, not only the heartbeat
- Taking aim pulls the sight to an enemy near it, as on the consoles. It goes with AIM ASSIST of each player
- What people say stands once, larger, at the lower edge of the screen, in one or two lines
- Banzai attackers knock players down in the campaign for two as well
- The box of the score is as high as its number
- Player 2's picture fades in at the start of a match instead of being black
- Opening a menu or going back clicks once
- Own music for the dog rounds: Der Riese has no howl now and its song begins where the script of the game has it; a loop marker in the WAV file ("smpl") is followed

Not tried, or known:
- **Nobody has played a mission from its beginning to its end yet.** Fights in four missions by a test program, one failed eight times and went back to its checkpoint each time
- Banzai: seen for player 2 only, and nobody has fought one off yet. Losing that fight ends the mission
- The sound of a bayonet that hits was not tested; the knife of player 2 is heard
- How strong the pull of the sight should be is a first guess
- On a Steam Machine this version has only been installed, not played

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
