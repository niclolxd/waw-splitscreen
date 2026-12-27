// Vendetta has no body for a player, there was nobody to see it, so the players wear one of the other soldiers (vendetta.h). The bodies made for players have six bones more: pelvis,
// torso_stabilizer, back_low, back_mid, neck and head. The animations of players turn them, and without them everything above the hips was bent. All other bones are the same, and at rest
// the six add nothing: so a copy of the soldier's body gets them, worked out from the bones it has. The copy is for the players only, the soldiers' own animations need the body as it is.
struct BonesModel {  // the start of a model, 0xe4 bytes in all
  const char* name;
  uint8_t bones, roots, surfaces, ramp;
  uint16_t* names;
  uint8_t* parents;  // how many bones back; none for the roots, nor in the two after it
  int16_t* turns;    // 4 each
  float* places;     // 3 each
  uint8_t* parts;
  float* rest;  // 8 each: turn, place, 2
  uint8_t* surface;  // 0x40 bytes each
  void* materials;
  struct { float distance; int surfaces; uint32_t used[4]; int number; } lod[4];
  int unknown[3];
  float* boxes;  // 10 each
  uint8_t more[0xe4 - 0xa8];
};
static_assert(sizeof(BonesModel) == 0xe4);
constexpr int kBonesWas = 73, kBonesNow = kBonesWas + 6;
constexpr struct { int now, before; const char* name; } kBonesNew[6] = {{2, 1, "pelvis"}, {6, 1, "torso_stabilizer"}, {8, 5, "back_low"}, {14, 10, "back_mid"}, {25, 20, "neck"}, {32, 26, "head"}};  // before: the old bone it sits at
int bones_now(int was) {
  int n = was;
  for (const auto& b : kBonesNew)
    if (n >= b.now) n++;
  return n;
}
const char* bones_string(int id) { return reinterpret_cast<const char*>(at<uintptr_t>(0x3702390) + 4 + uintptr_t(id) * 12); }
void bones_used(uint32_t* bits) {
  uint32_t now[4] = {};
  for (int i = 0; i < kBonesWas; i++)
    if (bits[i >> 5] & 0x80000000u >> (i & 31)) now[bones_now(i) >> 5] |= 0x80000000u >> (bones_now(i) & 31);
  memcpy(bits, now, sizeof now);
}
BonesModel* bones_made(const BonesModel* m) {
  static const struct { int bone; const char* name; } known[] = {{0, "tag_origin"}, {1, "j_mainroot"}, {2, "tag_sync"}, {3, "j_hip_le"}, {4, "j_hip_ri"}, {5, "j_spinelower"}, {10, "j_spineupper"},
                                                               {15, "j_spine4"}, {20, "j_neck"}, {26, "j_head"}, {33, "j_head_end"}};
  if (m->bones != kBonesWas || m->roots != 1) return logf("bones: %s has %d, %d roots", m->name, m->bones, m->roots), nullptr;
  for (const auto& k : known)
    if (strcmp(bones_string(m->names[k.bone]), k.name)) return logf("bones: %s has %s at %d", m->name, bones_string(m->names[k.bone]), k.bone), nullptr;
  int ids[6];
  for (int i = 0; i < 6; i++)
    if (!(ids[i] = reinterpret_cast<int (*)(const char*, int)>(0x68dd50)(kBonesNew[i].name, 0))) return logf("bones: no %s in this mission", kBonesNew[i].name), nullptr;
  auto n = new BonesModel(*m);
  n->bones = kBonesNow;
  n->names = new uint16_t[kBonesNow];
  n->parents = new uint8_t[kBonesNow]();
  n->turns = new int16_t[kBonesNow * 4]();
  n->places = new float[kBonesNow * 3]();
  n->parts = new uint8_t[kBonesNow];
  n->rest = new float[kBonesNow * 8];
  n->boxes = new float[kBonesNow * 10]();
  int parent[kBonesNow] = {};
  for (int i = 0; i < kBonesWas; i++) {
    const int k = bones_now(i);
    n->names[k] = m->names[i], n->parts[k] = m->parts[i];
    memcpy(n->rest + k * 8, m->rest + i * 8, 32), memcpy(n->boxes + k * 10, m->boxes + i * 10, 40);
    if (!i) continue;
    parent[k] = bones_now(i - m->parents[i - 1]);
    memcpy(n->turns + (k - 1) * 4, m->turns + (i - 1) * 4, 8), memcpy(n->places + (k - 1) * 3, m->places + (i - 1) * 3, 12);
  }
  for (int i = 0; i < 6; i++) {
    const int k = kBonesNew[i].now, b = kBonesNew[i].before;
    n->names[k] = uint16_t(ids[i]), n->parts[k] = m->parts[i == 1 ? 5 : b];
    memcpy(n->rest + k * 8, m->rest + b * 8, 32);
    n->turns[(k - 1) * 4 + 3] = 32767;
    parent[k] = bones_now(b);
  }
  // Below the hips hangs from the pelvis, the back from the stabilizer, which stands upright whatever the hips do.
  parent[bones_now(3)] = parent[bones_now(4)] = parent[6] = 2;
  parent[bones_now(5)] = 6, parent[bones_now(10)] = 8, parent[bones_now(15)] = 14, parent[bones_now(26)] = 25, parent[bones_now(33)] = 32;
  const float *hips = m->rest + 8, *back = m->rest + 5 * 8, upright[4] = {0, 0, 0, 1};
  memcpy(n->rest + 6 * 8, upright, sizeof upright);
  for (int i = 0; i < 4; i++) n->turns[5 * 4 + i] = int16_t(lroundf(hips[i] * (i < 3 ? -32767 : 32767))), n->turns[(bones_now(5) - 1) * 4 + i] = int16_t(lroundf(back[i] * 32767));
  for (int i = 0; i < 3; i++) n->places[(bones_now(5) - 1) * 3 + i] = back[4 + i] - hips[4 + i];
  for (int k = 1; k < kBonesNow; k++) n->parents[k - 1] = uint8_t(k - parent[k]);
  for (auto& l : n->lod) bones_used(l.used);
  // The skin: per point the bone, and for every further one bone and share. Bones are counted in steps of 64 there.
  n->surface = new uint8_t[size_t(m->surfaces) * 0x40];
  memcpy(n->surface, m->surface, size_t(m->surfaces) * 0x40);
  for (int s = 0; s < m->surfaces; s++) {
    uint8_t* const f = n->surface + s * 0x40;
    const auto count = reinterpret_cast<const int16_t*>(f + 0x10);
    auto& skin = *reinterpret_cast<uint16_t**>(f + 0x18);
    if (*reinterpret_cast<int*>(f + 0x24)) return logf("bones: %s has stiff parts", m->name), nullptr;
    const int words = count[0] + count[1] * 3 + count[2] * 5 + count[3] * 7;
    auto now = new uint16_t[size_t(words)];
    memcpy(now, skin, size_t(words) * 2);
    skin = now;
    for (int w = 0; w < 4; w++)
      for (int v = 0; v < count[w]; v++, now += 1 + 2 * w)
        for (int b = 0; b <= w; b++) {
          uint16_t& o = now[b ? b * 2 - 1 : 0];
          if (o % 64 || o / 64 >= kBonesWas) return logf("bones: %s, surface %d not as expected", m->name, s), nullptr;
          o = uint16_t(bones_now(o / 64) * 64);
        }
    bones_used(reinterpret_cast<uint32_t*>(f + 0x30));
  }
  logf("bones: %s, %d and 6 for the players", m->name, kBonesWas);
  return n;
}
struct BonesPart { const BonesModel* model; uint16_t bone; uint8_t ignore, unused; };
extern "C" { void* g_bodyOn = nullptr; }
extern "C" void on_body(int who, BonesPart* parts) {  // the figure of somebody is put together from a body, a head and what they wear
  if (!parts || !parts[0].model || g_second < 0 || (who != 0 && who != g_second)) return;
  const BonesModel* const m = parts[0].model;
  if (!m->name || strncmp(m->name, "char_rus_guard_body1_", 21)) return;
  // Every loading of a mission may put other models and other numbers of names in the same places.
  static struct { const BonesModel* from; BonesModel was; uint16_t names[kBonesWas]; BonesModel* now; } made[4] = {};
  static int next = 0;
  if (m->bones != kBonesWas) return;
  for (const auto& k : made)
    if (k.from == m && !memcmp(&k.was, m, sizeof *m) && !memcmp(k.names, m->names, sizeof k.names)) {
      if (k.now) parts[0].model = k.now;
      return;
    }
  auto& k = made[next++ % 4];
  k.from = m, k.was = *m, memcpy(k.names, m->names, sizeof k.names);
  if ((k.now = bones_made(m))) parts[0].model = k.now;
}
__attribute__((naked)) void hook_body() { __asm__("pushal; movl 36(%esp), %ecx; pushl %ecx; pushl %eax; call _on_body; addl $8, %esp; popal; jmp *_g_bodyOn"); }  // 0x59e8f0: who in eax, the parts first on the stack
bool install_bones() {
  static const uint8_t body[] = {0x53, 0x56, 0x57, 0x8b, 0xf8};
  return detour(0x59e8f0, body, sizeof body, reinterpret_cast<void*>(hook_body), &g_bodyOn);
}
