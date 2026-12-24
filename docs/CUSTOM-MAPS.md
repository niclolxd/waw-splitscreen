# Custom maps without another mod

Many custom maps ask for T4M / T4Me. We do not use it ([PRINCIPLES.md](PRINCIPLES.md)) and copy nothing from it (it has no licence); this is what it changes in the game,
read to know what a map may count on, and what we do about it with code of our own.

| What maps get from it | Ours |
|---|---|
| Larger stores: models 1000 -> 1500, pictures 2400 -> 4096, sounds 1600 -> 2400, effects 400 -> 600 | done, larger still (`src/limits.h`) |
| Larger stores: materials 2048 -> 4096, weapons 256 -> 320 | to do; other parts of the game may count on the old numbers, to be checked first |
| Main memory for maps 300 MB -> 406 MB, script memory 15 MB | to do; needs the next line, or there is no room for it |
| The game may use 4 GB instead of 2 | to do, in the setup, on CoDWaW_game.exe; uninstalling takes it back |
| Buffers for moving models 60 -> 120 MB, for flat things 1 -> 3 and 2 -> 4 MB (else models flicker) | to do |
| `mod_ex.ff` of a mod is loaded beside `mod.ff` | to do |
| One script command of its own, `printlnconsole` | to do, small |
| Switches some mods set (`version_t4me`, `gpad_lastinput`, `cg_fov_user`, `perk_weapRateEnhanced`, `perks_phdflopper_engine`, `g_fix_tesla_bug`, `gsc_OverheatMaxAmmo`, ...) | when a map we try needs one |

Good for everybody, not only for maps:

| | Ours |
|---|---|
| Window without a border | to do |
| Sound gets worse when Windows is set above 44.1 kHz | to look at |
| Ammo and names too small above 720p | our HUD has its own size; check at 1080p and 4K |
| Table of points stays after GAME OVER | to check |
| Colours of the Xbox 360, safe area, controller in menus, aim assist | we have our own |
| Reload animations cut to half the time on the PC | to look at |
| DXVK, console clean-up, branding | not needed |
