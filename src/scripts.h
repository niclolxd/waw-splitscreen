// Mistakes in the game's own scripts, put right while it reads them. Its files stay as they are; the new text takes the room of the old.
#pragma once
// from the first "from" up to and including the next "to" behind it; most: how far that may be
bool script_swap(char* text, const char* from, const char* to, size_t most, const char* now) {
  char* a = strstr(text, from);
  char* b = a ? strstr(a, to) : nullptr;
  if (!b) return false;
  const size_t room = size_t(b - a) + strlen(to), n = strlen(now);
  if (room > most || n > room) return false;
  memcpy(a, now, n);
  for (size_t i = n; i < room; i++)
    if (a[i] != '\r' && a[i] != '\n') a[i] = ' ';
  return true;
}
bool match_for_two();  // wawss.cpp
extern "C" int g_splitMission;
void scripts_repair(char* text) {
  if (!text) return;
#ifdef WAWSS_TEST
  if (getenv("WAWSS_POWERS") && strstr(text, "insta_kill_on_hud( drop_item )") && strstr(text, "watch_for_drop()"))  // Insta-Kill and Double Points by themselves, for a look at their lines
    logf("power-ups for the test: %s", script_swap(text, "score_to_drop = (", "wait( 0.5 );", 1200,
         "flag_wait(\"all_players_connected\"); wait 22; level thread insta_kill_powerup(level.zombie_powerups[\"insta_kill\"]); wait 2; "
         "level thread double_points_powerup(level.zombie_powerups[\"double_points\"]); while(1){ wait 0.5;") ? "ok" : "not as expected");
#endif
#ifdef WAWSS_TEST
  if (getenv("WAWSS_QUEST")) {  // the quest of Leviathan with short waits, and its voice replaced by lines for the log
    if (strstr(text, "ee_step_3_tank_fill_up()")) {
      bool ok = true;
      for (int i = 1; i < 8; i++) {
        char from[60], to[60];
        snprintf(from, sizeof from, "play_sound_2d(\"vox_uwb_ee_step_%d\");", i), snprintf(to, sizeof to, "iprintln(\"QUEST %d\");", i);
        ok = (script_swap(text, from, from, 200, to) || i == 4) && ok;  // 4 has no voice
      }
      ok = script_swap(text, "level.tank_filled ++;", "level.tank_filled ++;", 40, "level.tank_filled+=9;") && ok;
      ok = script_swap(text, "souls_collected > 20)", "souls_collected > 20)", 60, "souls_collected > 1)") && ok;
      ok = script_swap(text, "level.collcetors_filled >= collectors.size", "level.collcetors_filled >= collectors.size", 60, "level.collcetors_filled >= 1") && ok;
      ok = script_swap(text, "//iprintln(\"step 4 begin\");", "//iprintln(\"step 4 begin\");", 60, "iprintln(\"QUEST 4\");") && ok;
      ok = script_swap(text, "level.ee_step_8_trigs_hacked = 0;", "level.ee_step_8_trigs_hacked = 0;", 80, "level.ee_step_8_trigs_hacked=0;") && ok;
      logf("the quest for the test: %s", ok ? "ok" : "not as expected");
    }
    if (strstr(text, "watch_ee_step_8_hack()"))
      logf("the last panels cheaper: %s", script_swap(text, "who.score >= 5000", "who.score >= 5000", 40, "who.score >= 5") && script_swap(text, "who.score >= 10000", "who.score >= 10000", 40, "who.score >= 5") &&
           script_swap(text, "minus_to_player_score( 10000 )", "minus_to_player_score( 10000 )", 60, "minus_to_player_score( 10 )") ? "ok" : "not as expected");
    if (strstr(text, "level.modelspawnersStep5[i].origin) < 175"))  // two of the panels are hit through windows, from afar
      logf("the panels from afar: %s", script_swap(text, "level.modelspawnersStep5[i].origin) < 175", "175", 80, "level.modelspawnersStep5[i].origin) < 600") ? "ok" : "not as expected");
    if (strstr(text, "get_valid_digger()"))
      logf("the first digger at once: %s", script_swap(text, "= 6;", "= 6;", 10, "= 1;") && script_swap(text, "= 3;", "= 3;", 10, "= 0;") && script_swap(text, "= 240;", "= 240;", 10, "= 30;") &&
           script_swap(text, "valid_diggers = array_randomize(valid_diggers);", "valid_diggers = array_randomize(valid_diggers);", 80, "") ? "ok" : "not as expected");
  }
#endif
  // A script that takes health from a player takes it from their full health, too. For the Wunderwaffe, fired at one's own feet, nobody had thought
  // of that: from then on health came back only up to what was left, with or without Juggernog.
  if (strstr(text, "tesla_pvp_thread()") && strstr(text, "\"weapon_pvp_attack\""))
    logf("the Wunderwaffe and one's own health: %s", script_swap(text, "if ( self.health - damage < 1 )", "self.health -= damage;\r\n\t\t\t}", 160,
         "full = self.maxhealth; if(self.health-damage<1)self.health=1;else self.health-=damage;self.maxhealth=full;") ? "ok" : "not as expected");
  // With two players and many zombies near, a character is to shout ("vox_oh_shit"). A map without such a sound has an empty list then, which only an assert looks at (nothing in the
  // finished game), and array_remove() below never ends with it: the game stood still for 2.5 seconds, until it ended the script (0x6962e8), over and over.
  if (strstr(text, "create_and_play_dialog(") && strstr(text, "assertex( num_variants > 0"))
    logf("voices a map does not have: %s", script_swap(text, "assertex( num_variants > 0", ");", 160, "if( num_variants <= 0 ) return;") ? "ok" : "not as expected");
  if (strstr(text, "array_remove( ents, remover, keepArrayKeys )"))
    if (char* const a = strstr(text, "\narray_remove( ents, remover, keepArrayKeys )"))
      logf("lists that are not there: %s", script_swap(a, "newents = [];", "// if this array is a simple numbered array", 120, "newents = [];if(!isdefined(ents))return newents;//") ? "ok" : "not as expected");
  // Shi No Mori: looks for a player in a list they are not in yet, without a wait. Its display of names and points was ended for that player, and the game stood still for 2.5 seconds.
  if (strstr(text, "get_player_array( player_0 )") && strstr(text, "while( players[ 0 ] != player_0 )"))
    logf("the points display of Shi No Mori: %s", script_swap(strstr(text, "get_player_array( player_0 )\r") ? strstr(text, "get_player_array( player_0 )\r") : text, "players = get_players();", "players = array_randomize( players );", 200,
         "players=get_players();while(players[0]!=player_0){wait .05;players=array_randomize(get_players());}") ? "ok" : "not as expected");
  // Nuketown (zm_nuked) was published with a help for makers of maps switched on: "replace all specular maps with .. gray". Hands, guns and cars shone like chrome, white in the sun.
  for (char* p = text; (p = strstr(p, "\"r_specularMap\", 3")); p++)
    p[17] = '1', logf("everything like chrome (r_specularMap): put right");
  // Backlot: player 2 is there before they have points, "none" counts as 45000 of them, and the challenge was theirs at once (with a wait of 2.5 seconds, as its flag did not exist yet).
  if (strstr(text, "if(self.score_total >= level.zombie_vars[\"points_challenge\"])"))
    logf("the points challenge of Backlot: %s", script_swap(text, "if(self.score_total >= level.zombie_vars[\"points_challenge\"])", "flag_set(\"points_complete\");", 600,
         "if(isdefined(self.score_total)&&self.score_total>=level.zombie_vars[\"points_challenge\"]){self iPrintLnBold(\"^2Points Challenge Complete!\");"
         "iPrintLn(self.playername+\" completed the points challenge!\");self playsound(\"flytrap_hit\");flag_set(\"points_complete\");") ? "ok" : "not as expected");
  // A banzai attacker throws the player to the ground, who can still win with a stab: only with one player ("get_players().size > 1" in may_knockdown). In a mission for two it
  // happens to both, each with their own view.
  if (g_splitMission && strstr(text, "may_knockdown( attacker, player )") && strstr(text, "get_players().size > 1"))
    logf("banzai attackers knock down in a mission for two: %s", script_swap(text, "get_players().size > 1", "get_players().size > 1", 60, "get_players().size > 9") ? "ok" : "not as expected");
  // Whoever is down hears a heartbeat and little else, but with two at one screen the game leaves the sound as it is ("No busing modifications in split screen"). On the PC
  // getlocalplayers() counts one, and the other player heard nothing but that heart.
  if (match_for_two() && strstr(text, "last_stand_thread(clientNum)"))
    for (int i = 0; i < 2; i++) logf("the sound stays while one is down: %s", script_swap(text, "getlocalplayers().size == 1", "getlocalplayers().size == 1", 60, "getlocalplayers().size == 9") ? "ok" : "not as expected");
  // Everyone but the first player is announced half a second after they have spawned, for the sake of slow connections. Ours has none, and maps take the late word
  // for a second life: in Leviathan player 2 went through the opening twice.
  if (match_for_two() && strstr(text, "self notify( \"spawned_player\" )") && strstr(text, "if( self != get_players()[0] )"))
    logf("player 2 is announced at once: %s", script_swap(text, "if( self != get_players()[0] )", "wait( 0.5 );", 60, "if( 0 )\r\n\t{\r\n\t\twait( 0.5 );") ? "ok" : "not as expected");
}
