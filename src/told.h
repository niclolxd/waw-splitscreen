// Settings a map tells one player alone (SetClientDvar, message "v NAME "VALUE" .."): what their HUD shows, where their gun is held. Leviathan does its hints ("Press and hold X to
// pick up ..."), ammo and equipment that way, Shi No Mori and others parts of theirs. The PC program has every setting once, player 1's; player 2's lie here and are in place while
// their half is made.
#pragma once
uintptr_t setting(const char* name);
struct Told {
  char name[64], value[160];
  uint8_t was[16];  // player 1's
  bool in;
};
std::vector<Told> g_told;
bool told_for_one(const char* name, uintptr_t v) {  // whether it is about one player's picture. What the server or the renderer reads is about both
  if (!_stricmp(name, "cg_fov")) return false;       // each player has their own in the settings of the mod
  if (at<uint16_t>(v + 8) & 0x4000) return _strnicmp(name, "plr_", 4) && _strnicmp(name, "playFX_", 7);  // made by the map; these two are for its client scripts, which know player 1 only
  return !_strnicmp(name, "cg_", 3) || !_strnicmp(name, "hud_", 4) || !_stricmp(name, "ui_hud_hardcore") || !_stricmp(name, "ammoCounterHide") || !_stricmp(name, "compass") ||
         !_stricmp(name, "miniscoreboardhide");
}
void told_message(const char* p) {  // behind the "v "
  const auto word = [&](char* to, size_t room) {
    while (*p == ' ') p++;
    if (!*p) return false;
    const bool quoted = *p == '"';
    if (quoted) p++;
    size_t n = 0;
    for (; *p && (quoted ? *p != '"' : *p != ' '); p++)
      if (n + 1 < room) to[n++] = *p;
    to[n] = 0;
    if (quoted && *p) p++;
    return true;
  };
  Told t{};
  while (word(t.name, sizeof t.name) && word(t.value, sizeof t.value)) {
    auto same = std::find_if(g_told.begin(), g_told.end(), [&](const Told& o) { return !_stricmp(o.name, t.name); });
    if (same != g_told.end()) strcpy(same->value, t.value);
    else if (g_told.size() < 400) g_told.push_back(t);
  }
}
#ifdef WAWSS_TEST
bool g_toldOff = false;
#endif
void told_in() {
#ifdef WAWSS_TEST
  if (g_toldOff) return;
#endif
  for (Told& t : g_told) {
    t.in = false;
    const uintptr_t v = setting(t.name);
    if (!v || !told_for_one(t.name, v)) continue;
    const uintptr_t to = v + 0x10;
    memcpy(t.was, reinterpret_cast<void*>(to), sizeof t.was);
    switch (at<uint8_t>(v + 10)) {
      case 0: at<uint8_t>(to) = atoi(t.value) != 0; break;
      case 1: at<float>(to) = float(atof(t.value)); break;
      case 5: at<int>(to) = atoi(t.value); break;
      case 7: at<const char*>(to) = t.value; break;
      default: continue;
    }
    t.in = true;
  }
}
void told_out() {
  for (Told& t : g_told)
    if (const uintptr_t v = t.in ? setting(t.name) : 0) memcpy(reinterpret_cast<void*>(v + 0x10), t.was, sizeof t.was), t.in = false;
}
