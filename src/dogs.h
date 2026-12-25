// Music for the dog rounds. The scripts of Shi No Numa and Der Riese have a place for it ("mx_dog_round"), but it was cut. Whoever has files for it
// puts them into the folder "music" beside the dll: dog_round_start.wav (Shi No Numa only: once, when the round begins), mx_dog_wave.wav (Shi No Numa) and mx_dog_wave_b.wav (Der Riese)
// (again and again while the dogs come). 16 bit PCM. Without them everything is as it was.
#pragma once
#include <mmsystem.h>
#include <vector>
struct Tune { std::vector<short> data; size_t at = 0, from = 0; bool on = false, loop = false; float level = 0, want = 0; };  // 48000 a second, two channels
Tune g_howl, g_dogs;
volatile bool g_tunePause = false;
volatile float g_tuneVolume = 0.8f;
SRWLOCK g_tuneLock = SRWLOCK_INIT;
bool tune_load(const char* file, std::vector<short>& out, size_t& from) {  // from: where a loop goes back to (the marker of a WAV file, "smpl", in front of the data)
  uint32_t mark = 0;
  char path[MAX_PATH + 60];
  snprintf(path, sizeof path, "%smusic\\%s", g_dir, file);
  FILE* f = fopen(path, "rb");
  if (!f) return false;
  std::vector<uint8_t> d;
  uint8_t part[65536];
  for (size_t n; (n = fread(part, 1, sizeof part, f)) > 0 && d.size() < 60u << 20;) d.insert(d.end(), part, part + n);
  fclose(f);
  if (d.size() < 44 || memcmp(d.data(), "RIFF", 4) || memcmp(d.data() + 8, "WAVE", 4)) return false;
  uint32_t rate = 0, channels = 0;
  bool pcm = false;
  for (size_t p = 12; p + 8 <= d.size();) {
    uint32_t n;
    memcpy(&n, &d[p + 4], 4);
    const uint8_t* c = &d[p] + 8;
    const size_t left = d.size() - p - 8;
    if (n > left) n = uint32_t(left);
    if (!memcmp(&d[p], "fmt ", 4) && n >= 16) {
      uint16_t kind, ch, bits;
      memcpy(&kind, c, 2), memcpy(&ch, c + 2, 2), memcpy(&rate, c + 4, 4), memcpy(&bits, c + 14, 2);
      channels = ch, pcm = kind == 1 && bits == 16 && (ch == 1 || ch == 2) && rate >= 8000 && rate <= 192000;
    } else if (!memcmp(&d[p], "smpl", 4) && n >= 60) {
      memcpy(&mark, c + 44, 4);
    } else if (!memcmp(&d[p], "data", 4)) {
      if (!pcm) return false;
      const size_t have = n / 2 / channels, make = size_t(uint64_t(have) * 48000 / rate);
      if (have < 2) return false;
      const auto sample = [&](size_t i, uint32_t ch) {
        short s;
        memcpy(&s, c + ((i < have ? i : have - 1) * channels + (channels == 2 ? ch : 0)) * 2, 2);
        return float(s);
      };
      out.resize(make * 2);
      from = size_t(uint64_t(mark) * 48000 / rate);
      if (from >= make) from = 0;
      for (size_t i = 0; i < make; i++) {
        const double at = double(i) * rate / 48000;
        const size_t k = size_t(at);
        const float t = float(at - double(k));
        for (uint32_t ch = 0; ch < 2; ch++) out[i * 2 + ch] = short(sample(k, ch) * (1 - t) + sample(k + 1, ch) * t);
      }
      double sum = 0;  // all as loud as each other: a quiet recording is lost in the fighting
      for (const short v : out) sum += double(v) * v;
      const float gain = float(9500 / sqrt(sum / double(out.size()) + 1));
      for (short& v : out) v = short(32000 * tanhf(float(v) * (gain > 6 ? 6 : gain) / 32000));
      return make > 0;
    }
    p += 8 + size_t(n) + (n & 1);
  }
  return false;
}
DWORD WINAPI tune_thread(void*) {  // mixes both and ends when nothing is on for a while
  WAVEFORMATEX format{WAVE_FORMAT_PCM, 2, 48000, 48000 * 4, 4, 16, 0};
  HWAVEOUT out;
  const HANDLE event = CreateEventA(nullptr, FALSE, FALSE, nullptr);
  if (waveOutOpen(&out, WAVE_MAPPER, &format, DWORD_PTR(event), 0, CALLBACK_EVENT)) return logf("music: no sound device"), CloseHandle(event), 0;
  constexpr int n = 960, count = 4;  // 20 ms each
  static short data[count][n * 2];
  WAVEHDR head[count] = {};
  for (int i = 0; i < count; i++) head[i].lpData = reinterpret_cast<char*>(data[i]), head[i].dwBufferLength = sizeof data[i], waveOutPrepareHeader(out, &head[i], sizeof head[i]), head[i].dwFlags |= WHDR_DONE;
  for (;;) {
    for (int i = 0; i < count; i++) {
      if (!(head[i].dwFlags & WHDR_DONE)) continue;
      memset(data[i], 0, sizeof data[i]);
      AcquireSRWLockExclusive(&g_tuneLock);
      if (!g_tunePause)
        for (Tune* t : {&g_howl, &g_dogs}) {
          if (!t->on || t->data.empty()) continue;
          for (int k = 0; k < n && t->on; k++) {
            t->level += (t->want - t->level) * (t->want > t->level ? 0.0004f : 0.00003f);  // in quickly, out within about two seconds
            if (t->want == 0 && t->level < 0.003f) t->on = false;
            for (int c = 0; c < 2; c++) {
              const float v = float(data[i][k * 2 + c]) + float(t->data[t->at * 2 + size_t(c)]) * t->level * g_tuneVolume;
              data[i][k * 2 + c] = short(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
            }
            if (++t->at * 2 >= t->data.size()) t->at = t->from, t->on = t->loop;
          }
        }
      ReleaseSRWLockExclusive(&g_tuneLock);
      head[i].dwFlags &= ~DWORD(WHDR_DONE);
      waveOutWrite(out, &head[i], sizeof head[i]);
    }
    WaitForSingleObject(event, 100);
  }
}
DWORD WINAPI tune_loader(void* factory) {  // when a match begins on a map with dogs; reading them only when they are wanted would hold up the game
  for (Tune* t : {&g_howl, &g_dogs}) {
    const char* file = t == &g_howl ? "dog_round_start.wav" : factory ? "mx_dog_wave_b.wav" : "mx_dog_wave.wav";
    std::vector<short> d;
    size_t from = 0;
    if ((t != &g_howl || !factory) && tune_load(file, d, from)) logf("music: %s, %.1f s, again from %.1f s", file, double(d.size()) / 96000, double(from) / 48000);
    AcquireSRWLockExclusive(&g_tuneLock);
    t->on = false, t->at = 0, t->from = from, t->data.swap(d);
    ReleaseSRWLockExclusive(&g_tuneLock);
  }
  return 0;
}
extern bool g_dogsFactory;
void tunes_prepare(const char* map) {
  const bool factory = strstr(map, "factory");
  g_dogsFactory = factory;
  if (factory || strstr(map, "sumpf")) CloseHandle(CreateThread(nullptr, 0, tune_loader, reinterpret_cast<void*>(uintptr_t(factory)), 0, nullptr));
}
void tune_play(Tune& t, bool loop, float level) {
  static bool thread = false;
  AcquireSRWLockExclusive(&g_tuneLock);
  const bool there = !t.data.empty();
  if (there) t.at = 0, t.loop = loop, t.level = t.want = level, t.on = true;
  ReleaseSRWLockExclusive(&g_tuneLock);
  if (there && !thread) thread = true, CloseHandle(CreateThread(nullptr, 0, tune_thread, nullptr, 0, nullptr));
}
void tunes_end() { g_howl.want = g_dogs.want = 0; }
bool g_dogsAwaited = false, g_dogsFactory = false;
DWORD g_howlAt = 0;
void dogs_music() { g_dogsAwaited = false, tune_play(g_dogs, true, g_dogsFactory ? 1.13f : 0.95f); }
void dogs_frame() {  // Der Riese has no howl: its song begins where the script had it (setmusicstate, 1 + 2 + 1 + 4.5 seconds after the start of the round)
  if (g_dogsAwaited && g_dogsFactory && !g_tunePause && GetTickCount() - g_howlAt > 8500) dogs_music();
}
void dogs_sound(const char* name) {  // every sound the game starts
  static DWORD howl = 0;
  const DWORD now = GetTickCount();
  if (name[0] == 'd' && !strcmp(name, "dog_round_start")) {  // once for each player
    if (now - howl > 20000) tune_play(g_howl, false, 0.8f), g_dogsAwaited = true, g_howlAt = now;
    howl = now;
  } else if (name[0] == 'p' && g_dogsAwaited && !g_dogsFactory && !strcmp(name, "pre_spawn")) {  // the first dog
    dogs_music();
  } else if (name[0] == 'b' && !strcmp(name, "bright_sting")) {
    g_dogsAwaited = false, tunes_end();
  }
}
bool g_dogsSoon = false;  // for tests: dogs in round 2
// The dogs come 7 seconds after the round begins. With a howl of our own they wait until it is over: the script is changed while the game reads it.
void dogs_script(char* text) {
  if (!text || !strstr(text, "dog_round_spawning()")) return;
  if (char* r = g_dogsSoon ? strstr(text, "randomintrange( 5, 8 );") : nullptr) memcpy(r, "2;                     ", 23);
  if (strstr(text, "ai_meleeHeight")) return;  // the script of Der Riese: no howl there
  char path[MAX_PATH + 60];
  snprintf(path, sizeof path, "%smusic\\dog_round_start.wav", g_dir);
  char* p = strstr(text, "::play_dog_round );");
  char* w = p ? strstr(p, "wait(7);\r\n\r\n") : nullptr;
  if (!w || w - p > 60 || GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES) return;
  memcpy(w, "wait(13.0);", 11);  // over the empty lines behind it
  logf("music: the dogs wait for the end of the howl");
}
