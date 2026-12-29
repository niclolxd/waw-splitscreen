// The sounds of the game in the format xWMA, for Proton, which plays them as silence (see wma.h): the game gets them as
// ordinary WAV files instead. On Windows nothing is changed.
#pragma once
#include <list>
#include "wma.h"

namespace sounds {
constexpr uintptr_t kVoices = 60;  // of loaded sounds; above are those streamed from a file, which come in pieces
constexpr size_t kRoom = 64u << 20;
struct Sound { uint64_t key; std::unique_ptr<wma::File> file; volatile LONG filling = 0; };
std::list<Sound> g_all;  // the one used last is in front
const Sound* g_playing[kVoices]{};
SRWLOCK g_lock = SRWLOCK_INIT;
size_t g_size = 0;
unsigned g_made = 0;

DWORD WINAPI fill(void* p) {
  auto* const s = static_cast<Sound*>(p);
  while (s->file->more()) {}
  InterlockedExchange(&s->filling, 0);
  return 0;
}
void make_room() {  // never what a voice has got: it may still play, or be a loop
  for (auto i = g_all.end(); g_size > kRoom && i != g_all.begin();) {
    --i;
    if (i->filling || std::find(std::begin(g_playing), std::end(g_playing), &*i) != std::end(g_playing)) continue;
    g_size -= i->file->wav.size();
    i = g_all.erase(i);
  }
}
}  // namespace sounds

extern "C" const uint8_t* sound_data(const uint8_t* riff, uintptr_t voice) {  // what to play instead, or null
  using namespace sounds;
  if (voice >= kVoices) return nullptr;
  AcquireSRWLockExclusive(&g_lock);
  const struct Free { ~Free() { ReleaseSRWLockExclusive(&g_lock); } } atTheEnd;
  g_playing[voice] = nullptr;
  if (!riff || memcmp(riff, "RIFF", 4) || memcmp(riff + 8, "XWMA", 4)) return nullptr;
  uint32_t size;
  memcpy(&size, riff + 4, 4);
  uint64_t key = 0xcbf29ce484222325ull ^ size;  // by what is in it: another map puts other sounds at the same place
  for (uint32_t k = 8; k + 4 <= size; k += 4) {
    uint32_t v;
    memcpy(&v, riff + k, 4);
    key = (key ^ v) * 0x100000001b3ull;
  }
  auto i = std::find_if(g_all.begin(), g_all.end(), [&](const Sound& s) { return s.key == key; });
  if (i == g_all.end()) {
    g_all.push_front({key, std::make_unique<wma::File>(riff)});
    i = g_all.begin();
    g_size += i->file->wav.size();
    if (i->file->wav.empty()) logf("sounds: cannot read one of %u bytes", size);
    // the beginning now, the rest while it plays: a long one takes 20 ms and more
    bool more = true;
    for (int n = 0; more && n < 3; n++) more = i->file->more();
    if (more) {
      i->filling = 1;
      if (const HANDLE t = CreateThread(nullptr, 0, fill, &*i, 0, nullptr)) CloseHandle(t);
      else fill(&*i);
    }
    if (!g_made++) logf("sounds: this system cannot play xWMA, the mod does it");
#ifdef WAWSS_TEST
    logf("sounds: %u read, %u KB in all, this one %u KB", g_made, unsigned(g_size >> 10), unsigned(i->file->wav.size() >> 10));
#endif
  } else if (i != g_all.begin()) {
    g_all.splice(g_all.begin(), g_all, i);
  }
  if (i->file->wav.empty()) return nullptr;
  g_playing[voice] = &*i;
  make_room();
  return i->file->wav.data();
}
__attribute__((naked)) void hook_sound_data() {  // 0x6bbb8f, instead of 0x6bd120: the file in eax, its size in edx (-1: as it says itself), the voice in esi
  __asm__("pushal; pushl %esi; pushl %eax; call _sound_data; addl $8, %esp; testl %eax, %eax; jz 1f; movl %eax, 28(%esp); movl $-1, 20(%esp); 1: popal; pushl $0x6bd120; ret");
}
bool install_sounds() {
  if (!GetProcAddress(GetModuleHandleA("ntdll.dll"), "wine_get_version")) return logf("sounds: Windows plays all of them"), true;
  return patch_call(0x6bbb8f, 0x6bd120, reinterpret_cast<void*>(hook_sound_data));
}
