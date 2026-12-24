// More room for custom maps. The game keeps every kind of thing a map brings (models, pictures, sounds, effects) in a store of fixed size, and finds stores
// and limits through two tables only. Before it sets them up (0x48d340) some are exchanged for larger ones.
#pragma once
bool limits_raise() {
  constexpr struct { int kind; uint32_t size, was, now; const char* name; } kStores[] = {
      {5, 0xe4, 1000, 2000, "models"}, {8, 0x24, 2400, 4096, "pictures"}, {10, 0xc, 1600, 3200, "sounds"}, {26, 0x24, 400, 800, "effects"}};
  if (at<uint8_t>(0x46de3b7)) return logf("limits: the stores are in use already"), false;
  for (const auto& s : kStores) {
    uint32_t& limit = at<uint32_t>(0x8dc5d0 + s.kind * 4);
    if (limit != s.was) return logf("limits: %s are %u, not as expected", s.name, limit), false;  // another mod has been here
  }
  for (const auto& s : kStores) {
    void* const room = VirtualAlloc(nullptr, 4 + size_t(s.size) * s.now, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!room) return false;
    at<void*>(0x8dc828 + s.kind * 4) = room;
    at<uint32_t>(0x8dc5d0 + s.kind * 4) = s.now;
  }
  return true;
}
