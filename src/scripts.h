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
  // A script that takes health from a player takes it from their full health, too. For the Wunderwaffe, fired at one's own feet, nobody had thought
  // of that: from then on health came back only up to what was left, with or without Juggernog.
  if (strstr(text, "tesla_pvp_thread()") && strstr(text, "\"weapon_pvp_attack\""))
    logf("the Wunderwaffe and one's own health: %s", script_swap(text, "if ( self.health - damage < 1 )", "self.health -= damage;\r\n\t\t\t}", 160,
         "full = self.maxhealth; if(self.health-damage<1)self.health=1;else self.health-=damage;self.maxhealth=full;") ? "ok" : "not as expected");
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
