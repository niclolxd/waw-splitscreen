// Controller buttons as pictures inside texts.
// Anywhere in a text, "\x01" and a letter stand for a button. The game's text drawing (0x6f5f10) and measuring (0x6e8da0) leave room for it.
#pragma once
#include "pads.h"
#include <cmath>
#include <cstring>
bool pad_for_hints(bool* playstation);
void ui_rect(float x, float y, float w, float h, const float* rgba);
#define GLYPH_TABLE 0x64
#define GLYPH_MATERIAL 0x70
#define GLYPH_IMAGE 0x30
#define GLYPH_TEXTURE 4
#define GLYPH_ENTRY_IMAGE 12
#define GLYPH_FONTS {{"fonts/bigFont", 25, true}, {"fonts/extraBigFont", 25, true}, {"fonts/smallFont", 17, false}, {"fonts/boldFont", 19, false}, {"fonts/normalFont", 19, false}, {"fonts/objectiveFont", 21, false}}
#define GLYPH_L1 GlyphBox{64, 36, 64}
#ifdef WAWSS_TEST
#define GLYPH_TEST
#endif
const void* glyph_like() { return reinterpret_cast<void* (*)(const char*, int)>(0x6e9c00)("white", 3); }
void glyph_quad(float x, float y, float w, float h, const float* c, void* material) {
  reinterpret_cast<void (*)(float, float, float, float, float, float, float, float, const float*, void*)>(0x6f58e0)(x, y, w, h, 0, 0, 1, 1, c, material);
}
bool glyph_pad_ps() {
  bool ps = false;
  return pad_for_hints(&ps) && ps;
}
// Where the font draws its capitals, from the line and at text scale 1.
void capital_place(void* font, float* middle, float* height) {
  const uintptr_t b = *reinterpret_cast<uintptr_t*>(uintptr_t(font) + 0x14) + ('B' - 0x20) * 0x18;
  *height = *reinterpret_cast<uint8_t*>(b + 6);
  *middle = *reinterpret_cast<int8_t*>(b + 3) + *height / 2;
}
#include "glyphs.h"

// x86 with arguments in registers: small bridges in both directions.
extern "C" void* g_bridge[3];
void* g_bridge[3] = {};
__attribute__((naked)) void raw_text(const float*, const char*, int, void*, float, float, float, float, float, int) {  // colour in ecx, 9 on the stack
  __asm__("pushl %ebx; pushl %esi; pushl %edi; pushl %ebp; movl %esp, %ebp; movl 20(%ebp), %ecx;"
          "pushl 56(%ebp); pushl 52(%ebp); pushl 48(%ebp); pushl 44(%ebp); pushl 40(%ebp); pushl 36(%ebp); pushl 32(%ebp); pushl 28(%ebp); pushl 24(%ebp);"
          "call *_g_bridge; movl %ebp, %esp; popl %ebp; popl %edi; popl %esi; popl %ebx; ret");
}
__attribute__((naked)) int raw_width(const char*, int, void*) {  // text in eax, 2 on the stack
  __asm__("pushl %ebx; pushl %esi; pushl %edi; pushl %ebp; movl %esp, %ebp; movl 20(%ebp), %eax; pushl 28(%ebp); pushl 24(%ebp);"
          "call *_g_bridge+4; movl %ebp, %esp; popl %ebp; popl %edi; popl %esi; popl %ebx; ret");
}
void ui_rect(float x, float y, float w, float h, const float* rgba) {
  reinterpret_cast<void (*)(float, float, float, float, float, float, float, float, const float*, void*)>(0x6f58e0)(x, y, w, h, 0, 0, 1, 1, rgba, *reinterpret_cast<void**>(0x4da8f4c));
}
// A sound of the menus, as their own lines play it ("play" in a menu script, 0x5c1a80): name in eax, player on the stack.
extern "C" void* g_soundCall;
void* g_soundCall = reinterpret_cast<void*>(0x5cac10);
__attribute__((naked)) void menu_sound(const char*, int) {
  __asm__("pushl %ebx; pushl %esi; pushl %edi; pushl %ebp; movl %esp, %ebp; movl 20(%ebp), %eax; pushl 24(%ebp); call *_g_soundCall; movl %ebp, %esp; popl %ebp; popl %edi; popl %esi; popl %ebx; ret");
}
// The font: +4 height, +0x14 its letters of 0x18 bytes from the space on (+3 top from the line, +6 height).
float button_room(char id, void* font) { return glyph_box(id, font).room; }
// Texts of the PC version that ask for a click: with a controller they name the button.
bool pad_for_hints(bool* playstation);
const char* for_pad(const char* s, char (&own)[128]) {
  if (bool ps; s && !strcmp(s, "Back") && pad_for_hints(&ps)) return ps ? "\x01""b Back" : "\x01""B Back";  // the foot of the game's own menus
  if (!s || (s[0] != 'C' && s[0] != 'c') || _strnicmp(s, "Click to ", 9) || strlen(s) > 90) return s;
  bool ps = false;
  if (!pad_for_hints(&ps)) return s;
  snprintf(own, sizeof own, "Press %s %s", ps ? "\x01""a" : "\x01""A", s + 6);
  return own;
}
extern "C" int on_width(const char* s, int max, void* font) {
  char own[128];
  s = for_pad(s, own);
  if (!s || !strchr(s, '\x01')) return raw_width(s, max, font);
  const GlyphHint hint(s);
  char part[512];
  float w = 0;
  while (*s) {
    const char* m = strchr(s, '\x01');
    const size_t n = m ? size_t(m - s) : strlen(s);
    snprintf(part, sizeof part, "%.*s", int(n < 511 ? n : 511), s);
    if (part[0]) w += raw_width(part, 0, font);
    if (!m || !m[1]) break;
    w += button_room(m[1], font);
    s = m + 2;
  }
  return int(w + 0.5f);
}
extern bool g_hideTexts, g_ours;
void note_menu_text(const char* s, void* font, float x, float y, float sx, float sy);  // settings.h
void ammo_text(const float* rgba, const char* s, void* font, float x, float y, float sx, float sy);  // wawss.cpp
bool score_text(const char* s, void* font, float* y, float* sx, float* sy);  // wawss.cpp
bool dpad_text(const char* s, float x, float alpha);
void reload_place(const char* s, float* x, float* y);
extern "C" void on_text(const float* rgba, const char* s, int max, void* font, float x, float y, float sx, float sy, float rot, int style) {
  if (s) note_menu_text(s, font, x, y, sx, sy), ammo_text(rgba, s, font, x, y, sx, sy);
  if (g_hideTexts && !g_ours) return;
  if (s) score_text(s, font, &y, &sx, &sy);
  char own[128];
  s = for_pad(s, own);
  if (!s || !strchr(s, '\x01')) return raw_text(rgba, s, max, font, x, y, sx, sy, rot, style);
  const GlyphHint hint(s);
  reload_place(s, &x, &y);
  if (dpad_text(s, x, rgba ? rgba[3] : 1.f)) return;
#ifdef WAWSS_TEST
  static int said = 0;
  if (!strstr(s, "follow") && said++ < 6) logf("text with a button: \"%s\" at %.0f %.0f, size %.2f %.2f, font %d", s, x, y, sx, sy, *reinterpret_cast<int*>(uintptr_t(font) + 4));
#endif
  char part[512], color[3] = "";
  while (*s) {
    const char* m = strchr(s, '\x01');
    const size_t n = m ? size_t(m - s) : strlen(s);
    snprintf(part, sizeof part, "%s%.*s", color, int(n < 500 ? n : 500), s);
    for (size_t i = 0; i + 1 < n; i++)  // the colour goes on after the picture
      if (s[i] == '^' && s[i + 1] >= '0' && s[i + 1] <= '9') color[0] = '^', color[1] = s[i + 1];
    if (n) {
      raw_text(rgba, part, max, font, x, y, sx, sy, rot, style);
      x += raw_width(part, 0, font) * sx;
    }
    if (!m || !m[1]) break;
    const char id = m[1];
    float middle, tall;
    capital_place(font, &middle, &tall);
    const GlyphBox box = glyph_box(id, font);
    const float wide = box.w * sy, high = box.h * sy, left = floorf(x + (box.room * sx - wide) / 2 + 0.5f), top = floorf(y + middle * sy - high / 2 + 0.5f);
    const float alpha = rgba ? rgba[3] : 1.f;
    if (const char* const name = glyph_file(id, glyph_style(id)); !glyph_draw(id, left, top, wide, high, alpha) && name)
      raw_text(rgba, name, 0x7fffffff, font, left, y, sx, sy, 0, style);  // no picture: its name
    x += button_room(id, font) * sx;
    s = m + 2;
  }
}
// The key of a command, asked for by every hint: with a controller its button. The text of the game goes to "out".
bool pad_for_hints(bool* playstation);  // of the player whose half is being made
extern "C" int on_key(char* out, const char* command) {
  static const struct { const char *command, *ps, *xbox; } keys[] = {
      {"+activate", "\x01""c", "\x01""C"}, {"+usereload", "\x01""c", "\x01""C"}, {"+reload", "\x01""c", "\x01""C"}, {"+gostand", "\x01""a", "\x01""A"},
      {"+moveup", "\x01""a", "\x01""A"}, {"+stance", "\x01""b", "\x01""B"}, {"togglecrouch", "\x01""b", "\x01""B"}, {"toggleprone", "\x01""b", "\x01""B"}, {"gocrouch", "\x01""b", "\x01""B"}, {"goprone", "\x01""b", "\x01""B"}, {"+movedown", "\x01""b", "\x01""B"}, {"+prone", "\x01""b", "\x01""B"},
      {"weapnext", "\x01""d", "\x01""D"}, {"+smoke", "\x01""e", "\x01""i"}, {"+frag", "\x01""f", "\x01""j"}, {"+speed_throw", "\x01""g", "\x01""k"},
      {"+toggleads_throw", "\x01""g", "\x01""k"}, {"toggleads", "\x01""g", "\x01""k"}, {"+attack", "\x01""h", "\x01""l"}, {"+breath_sprint", "\x01""m", "\x01""m"},
      {"+sprint", "\x01""m", "\x01""m"}, {"+melee", "\x01""n", "\x01""n"}, {"+scores", "\x01""y", "\x01""z"}, {"togglemenu", "\x01""o", "\x01""s"},
      {"+actionslot 1", "\x01""u", "\x01""u"}, {"+actionslot 2", "\x01""v", "\x01""v"}, {"+actionslot 3", "\x01""w", "\x01""w"}, {"+actionslot 4", "\x01""x", "\x01""x"}};
  bool ps = false;
#ifdef WAWSS_TEST
  static int asked = 0;
  if (command && !strstr(command, "ttack") && !strstr(command, "ads") && asked++ < 6) logf("key asked: %s", command ? command : "-");
#endif
  if (!out || !command || !pad_for_hints(&ps)) return 0;
  for (const auto& k : keys)
    if (!strcmp(k.command, command)) return strcpy(out, ps ? k.ps : k.xbox), 1;
  return 0;
}
// The game keeps numbers in xmm registers across calls of such small functions: all of them are put back.
#define KEEP_XMM "subl $128, %esp; movups %xmm0, (%esp); movups %xmm1, 16(%esp); movups %xmm2, 32(%esp); movups %xmm3, 48(%esp);" \
                 "movups %xmm4, 64(%esp); movups %xmm5, 80(%esp); movups %xmm6, 96(%esp); movups %xmm7, 112(%esp);"
#define BACK_XMM "movups (%esp), %xmm0; movups 16(%esp), %xmm1; movups 32(%esp), %xmm2; movups 48(%esp), %xmm3;" \
                 "movups 64(%esp), %xmm4; movups 80(%esp), %xmm5; movups 96(%esp), %xmm6; movups 112(%esp), %xmm7; addl $128, %esp;"
__attribute__((naked)) void hook_text() {  // colour in ecx
  __asm__("pushl %ebp; movl %esp, %ebp; pushl %eax; pushl %ecx; pushl %edx; pushl %ebx; pushl %esi; pushl %edi;" KEEP_XMM
          "pushl 40(%ebp); pushl 36(%ebp); pushl 32(%ebp); pushl 28(%ebp); pushl 24(%ebp); pushl 20(%ebp); pushl 16(%ebp); pushl 12(%ebp); pushl 8(%ebp); pushl %ecx;"
          "call _on_text; addl $40, %esp;" BACK_XMM "popl %edi; popl %esi; popl %ebx; popl %edx; popl %ecx; popl %eax; popl %ebp; ret");
}
__attribute__((naked)) void hook_width() {  // text in eax, answer in eax
  __asm__("pushl %ebp; movl %esp, %ebp; pushl %ecx; pushl %edx;" KEEP_XMM "pushl 12(%ebp); pushl 8(%ebp); pushl %eax; call _on_width; addl $12, %esp;" BACK_XMM
          "popl %edx; popl %ecx; popl %ebp; ret");
}
__attribute__((naked)) void hook_key() {  // room for the answer in eax, the command first on the stack
  __asm__("pushl %ebp; movl %esp, %ebp; pushl %eax; pushl %ecx; pushl %edx;" KEEP_XMM "pushl 8(%ebp); pushl %eax; call _on_key; addl $8, %esp;" BACK_XMM
          "testl %eax, %eax; popl %edx; popl %ecx; jnz 1f; popl %eax; popl %ebp; jmp *_g_bridge+8; 1: addl $4, %esp; popl %ebp; ret");
}
// Texts of the scripts are drawn in two more ways, both called from 0x5b60d0: plain (0x6f6160) and with a glow (0x6f6020).
// Some are typed letter by letter and fade again (SetPulseFX): begun at "born", "each" ms a letter, fading from "until" on for "fade" ms. The pictures do it with them; without that
// the button of "Press L1 to throw molotovs" stayed on the screen by itself.
struct Pulse { int born, each, until, fade; };
template <class Draw> void in_pieces(const char* s, void* font, float x, float y, float sx, float sy, const float* rgba, const Pulse& p, Draw draw) {
  char part[512], color[3] = "";
  int letters = 0;
  while (*s) {
    const char* m = strchr(s, '\x01');
    const size_t n = m ? size_t(m - s) : strlen(s);
    snprintf(part, sizeof part, "%s%.*s", color, int(n < 500 ? n : 500), s);
    for (size_t i = 0; i + 1 < n; i++)
      if (s[i] == '^' && s[i + 1] >= '0' && s[i + 1] <= '9') color[0] = '^', color[1] = s[i + 1];
    if (n) draw(part, x, letters * p.each), x += raw_width(part, 0, font) * sx, letters += int(n);
    if (!m || !m[1]) break;
    const char button[3] = {1, m[1], 0};
    float seen[4] = {1, 1, 1, 1};
    if (rgba) memcpy(seen, rgba, sizeof seen);
    if (p.born) {
      const int age = at<int>(0x351df34) - p.born;
      if (age < letters * p.each) seen[3] = 0;
      else if (age > p.until) seen[3] *= p.fade > 0 && age < p.until + p.fade ? 1 - float(age - p.until) / float(p.fade) : 0;
    }
    if (seen[3] > 0) on_text(seen, button, 0x7fffffff, font, x, y, sx, sy, 0, 0);
    letters++;
    x += button_room(m[1], font) * sx;
    s = m + 2;
  }
}
void hook_glow_text(const char* s, void* font, float x, float y, float sx, float sy, const float* rgba, int style, const float* glow, int on) {  // 0x5b61dd
  const auto draw = reinterpret_cast<void (*)(const char*, void*, float, float, float, float, const float*, int, const float*, int)>(0x6f6020);
  char own[128];
  s = for_pad(s, own);
  if (!s || !strchr(s, '\x01')) return draw(s, font, x, y, sx, sy, rgba, style, glow, on);
  in_pieces(s, font, x, y, sx, sy, rgba, Pulse{}, [&](const char* t, float at, int) { draw(t, font, at, y, sx, sy, rgba, style, glow, on); });
}
void hook_plain_text(const char* s, int max, void* font, float x, float y, float sx, float sy, const float* rgba, int style, int a, int b, int c, int d, int e, int f) {  // 0x5b6223
  const auto draw = reinterpret_cast<void (*)(const char*, int, void*, float, float, float, float, const float*, int, int, int, int, int, int, int)>(0x6f6160);
  char own[128];
  s = for_pad(s, own);
  if (!s || !strchr(s, '\x01')) return draw(s, max, font, x, y, sx, sy, rgba, style, a, b, c, d, e, f);
  in_pieces(s, font, x, y, sx, sy, rgba, Pulse{c, d, e, f}, [&](const char* t, float at, int later) { draw(t, max, font, at, y, sx, sy, rgba, style, a, b, c ? c + later : 0, d, e - later, f); });
}
bool detour(uintptr_t fn, const uint8_t* expect, int n, void* hook, void** original) {  // the first n bytes: whole instructions that do not depend on their place
  auto p = reinterpret_cast<uint8_t*>(fn);
  if (memcmp(p, expect, size_t(n))) return false;
  auto old = static_cast<uint8_t*>(VirtualAlloc(nullptr, 32, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
  if (!old) return false;
  memcpy(old, p, size_t(n));
  old[n] = 0xe9;
  *reinterpret_cast<int32_t*>(old + n + 1) = int32_t(fn + n - (uintptr_t(old) + n + 5));
  *original = old;
  DWORD was;
  VirtualProtect(p, size_t(n), PAGE_EXECUTE_READWRITE, &was);
  p[0] = 0xe9;
  *reinterpret_cast<int32_t*>(p + 1) = int32_t(uintptr_t(hook) - fn - 5);
  for (int i = 5; i < n; i++) p[i] = 0x90;
  VirtualProtect(p, size_t(n), was, &was);
  FlushInstructionCache(GetCurrentProcess(), p, size_t(n));
  return true;
}
