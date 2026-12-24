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
void scripts_repair(char* text) {
  if (!text) return;
  // A script that takes health from a player takes it from their full health, too. For the Wunderwaffe, fired at one's own feet, nobody had thought
  // of that: from then on health came back only up to what was left, with or without Juggernog.
  if (strstr(text, "tesla_pvp_thread()") && strstr(text, "\"weapon_pvp_attack\""))
    logf("the Wunderwaffe and one's own health: %s", script_swap(text, "if ( self.health - damage < 1 )", "self.health -= damage;\r\n\t\t\t}", 160,
         "full = self.maxhealth; if(self.health-damage<1)self.health=1;else self.health-=damage;self.maxhealth=full;") ? "ok" : "not as expected");
}
