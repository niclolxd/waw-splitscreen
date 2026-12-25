// More room for custom maps. The game keeps every kind of thing a map brings (models, pictures, sounds, effects) in a store of fixed size, and finds stores
// and limits through two tables only. Before it sets them up (0x48d340) some are exchanged for larger ones. The other sizes are numbers in its code.
#pragma once
int g_materials = 0;
using List_t = uint64_t (*)(int, uint32_t*);
uint64_t materials_list(int kind, uint32_t* out) {  // instead of 0x48df60 where the list is made
  const auto list = reinterpret_cast<List_t>(0x48df60);
  static uint32_t all[8192];
  const int n = int(list(kind, nullptr));
  if (n > g_materials) logf("limits: %d different materials, 2048 can be drawn", g_materials = n);
  if (n <= 2047) return list(kind, out);
  if (n <= 8192) list(kind, all), memcpy(out, all, 2047 * 4);  // the rest is drawn wrongly, but nothing is overwritten
  return 2047;
}
bool patch_call(uintptr_t site, uintptr_t was, void* now);
bool limits_stores() {
  constexpr struct { int kind; uint32_t size, was, now; const char* name; } kStores[] = {
      {5, 0xe4, 1000, 2000, "models"}, {8, 0x24, 2400, 4096, "pictures"}, {10, 0xc, 1600, 3200, "sounds"}, {26, 0x24, 400, 800, "effects"}, {6, 0x70, 2048, 4096, "materials"}};
  if (at<uint8_t>(0x46de3b7)) return logf("limits: the stores are in use already"), false;
  for (const auto& s : kStores) {
    uint32_t& limit = at<uint32_t>(0x8dc5d0 + s.kind * 4);
    if (limit != s.was) return logf("limits: %s are %u, not as expected", s.name, limit), false;  // another mod has been here
  }
  for (const auto& s : kStores) {
    auto* const room = static_cast<uint8_t*>(VirtualAlloc(nullptr, 32 + size_t(s.size) * s.now, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!room) return false;
    at<void*>(0x8dc828 + s.kind * 4) = room + at<uintptr_t>(0x8dc828 + s.kind * 4) % 16;  // as far off a round address as before
    at<uint32_t>(0x8dc5d0 + s.kind * 4) = s.now;
  }
  return patch_call(0x70578a, 0x48df60, reinterpret_cast<void*>(materials_list)) && patch_call(0x719f58, 0x48df60, reinterpret_cast<void*>(materials_list));
}
// Drawing knows a material by its place in a list of 2048 (eleven bits). There may be more in store, as mods bring many of the game's anew, but not more different
// ones: the game would write past the end of the list.
struct SizeInCode { uint32_t at, was, now; };
template <size_t N> bool sizes_put(const SizeInCode (&sizes)[N], const char* what) {  // all of them or none
  for (const auto& s : sizes)
    if (at<uint32_t>(s.at) != s.was) return logf("limits: %s: %x at %x", what, at<uint32_t>(s.at), s.at), false;
  for (const auto& s : sizes) {
    DWORD old;
    VirtualProtect(reinterpret_cast<void*>(s.at), 4, PAGE_EXECUTE_READWRITE, &old);
    at<uint32_t>(s.at) = s.now;
    VirtualProtect(reinterpret_cast<void*>(s.at), 4, old, &old);
  }
  return true;
}
bool limits_buffers() {  // what a picture may need at most. With two halves everything is needed twice. Windows keeps up to seven of each: 24 MB
  // for the moving models took 170 MB of the 2 GB.
  constexpr uint32_t MB = 1 << 20;
  static const SizeInCode sizes[] = {
      {0x70ec1d, MB, 2 * MB}, {0x70ec42, MB, 2 * MB}, {0x70ed2d, MB, 2 * MB},                                      // flat and other passing things: corners
      {0x70ecfb, MB, 2 * MB}, {0x70eda7, 2 * MB, 4 * MB}, {0x70ee1f, 2 * MB, 4 * MB},                              // their order: number of 2 bytes, bytes
      {0x70eded, MB, 2 * MB}, {0x70ee7e, 2 * MB, 4 * MB},                                                          // that of water and the like
      {0x70ec78, 6 * MB, 12 * MB}, {0x71dd97, 6 * MB, 12 * MB}, {0x71dd7e, 0x480000, 9 * MB}, {0x6f52a8, 6 * MB, 12 * MB}};  // moving models; from 3/4 on it warns
  if (at<uintptr_t>(0x3bf3b08)) return logf("limits: the picture is set up already"), false;
  return sizes_put(sizes, "buffers");
}
bool limits_memory() {  // the memory maps are loaded into, in one piece
  // The game has 2 GB in all. (More needs a mark in its program file, and then Steam's copy protection ends it: tried, and left alone.) So as much more as leaves
  // the rest its room, and only if there is a free piece of that size now.
  if (at<uint8_t>(0x46e5079)) return logf("limits: the memory is in use already"), false;
  constexpr uint32_t was = 0x12c00000, now = 0x18000000;  // 300 MB, 384 MB
  size_t largest = 0;
  MEMORY_BASIC_INFORMATION m;
  for (uintptr_t a = 0x10000; VirtualQuery(reinterpret_cast<void*>(a), &m, sizeof m) && a < 0x7fff0000; a = uintptr_t(m.BaseAddress) + m.RegionSize)
    if (m.State == MEM_FREE && m.RegionSize > largest) largest = m.RegionSize;
  logf("limits: the largest free piece is %u MB", unsigned(largest >> 20));
  if (largest < now + 0x20000000) return true;  // stays as it was
  static const SizeInCode sizes[] = {{0x5f5492, was, now}, {0x5f54d1, was, now}, {0x5f54db, was, now}, {0x5e3cd7, 0xa00000, 0x1400000}};  // the last: strings and scripts, 10 -> 20 MB
  return sizes_put(sizes, "memory");
}
void limits_raise() { logf("more room for maps: stores %s, buffers %s, memory %s", limits_stores() ? "ok" : "no", limits_buffers() ? "ok" : "no", limits_memory() ? "ok" : "no"); }
