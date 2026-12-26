// Controller buttons as pictures inside texts, drawn by us from small rectangles (no pictures of the game).
// Anywhere in a text, "\x01" and a letter stand for a button. The game's text drawing (0x6f5f10) and measuring (0x6e8da0) leave room for it.
//   PlayStation: a cross, b circle, c square, d triangle; Xbox: A B C(X) D(Y)
//   e L1, f R1, g L2, h R2, i LB, j RB, k LT, l RT, m L3, n R3, u/v/w/x D-pad up/down/left/right, y Create, z Back, s Start, o Options
#pragma once
#include "pads.h"
#include <cmath>
#include <cstring>
struct ButtonRun { uint16_t x, y, w, h; float rgba[4]; };
struct ButtonPic { char id = 0; bool ps = false; int size = 0, n = 0; ButtonRun* runs = nullptr; };
// The button pictures travel inside the mod (src/glyphs_data.h, made by tools/make-glyphs.sh from assets/glyphs; our own drawings).
// A picture of the player's own in <game>\glyphs\xbox\A.png or <game>\glyphs\ps3\cross.png is used instead when it is there.
// Read once with the decoder of Windows (WIC, also in Wine/Proton); without a picture the button is drawn.
#include <wincodec.h>
#include <objbase.h>
#include "glyphs_data.h"
extern char g_dir[MAX_PATH];
bool pad_for_hints(bool* playstation);
struct Glyph { int w = 0, h = 0; float* px = nullptr; };  // premultiplied RGBA
bool glyph_style(char id) {  // true: PlayStation picture. Letters that both pads share follow the pad of the half being drawn
  if (strchr("abcdefghyo", id)) return true;
  if (strchr("ABCDijklzs", id)) return false;
  bool ps = false;
  return pad_for_hints(&ps) && ps;
}
const char* glyph_file(char id, bool ps) {
  static const struct { char id; const char *xbox, *ps3; } names[] = {
      {'A', "A", nullptr}, {'B', "B", nullptr}, {'C', "X", nullptr}, {'D', "Y", nullptr}, {'a', nullptr, "cross"}, {'b', nullptr, "circle"},
      {'c', nullptr, "square"}, {'d', nullptr, "triangle"}, {'e', nullptr, "L1"}, {'f', nullptr, "R1"}, {'g', nullptr, "L2"}, {'h', nullptr, "R2"},
      {'i', "LB", nullptr}, {'j', "RB", nullptr}, {'k', "LT", nullptr}, {'l', "RT", nullptr}, {'m', "LS", "L3"}, {'n', "RS", "R3"},
      {'u', "dpad_up", "dpad_up"}, {'v', "dpad_down", "dpad_down"}, {'w', "dpad_left", "dpad_left"}, {'x', "dpad_right", "dpad_right"},
      {'y', nullptr, "select"}, {'o', nullptr, "start"}, {'z', "back", nullptr}, {'s', "start", nullptr}, {'q', "LS", "L3"}};
  for (const auto& n : names)
    if (n.id == id) return ps ? n.ps3 : n.xbox;
  return nullptr;
}
const GlyphFile* glyph_embedded(const char* key) {  // the mod's own picture for "xbox/A" or "ps3/cross"
  for (const GlyphFile& f : kGlyphFiles)
    if (!strcmp(f.name, key)) return &f;
  return nullptr;
}
Glyph glyph_decode(IWICImagingFactory* f, IWICBitmapDecoder* d) {
  Glyph g;
  IWICBitmapFrameDecode* fr = nullptr;
  IWICFormatConverter* cv = nullptr;
  UINT w = 0, h = 0;
  if (SUCCEEDED(d->GetFrame(0, &fr)) && SUCCEEDED(f->CreateFormatConverter(&cv)) &&
      SUCCEEDED(cv->Initialize(fr, GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom)) &&
      SUCCEEDED(cv->GetSize(&w, &h)) && w && h && w <= 1024 && h <= 1024) {
    auto* raw = static_cast<uint8_t*>(malloc(size_t(w) * h * 4));
    g.px = static_cast<float*>(malloc(sizeof(float) * w * h * 4));
    if (raw && g.px && SUCCEEDED(cv->CopyPixels(nullptr, w * 4, w * h * 4, raw))) {
      for (UINT i = 0; i < w * h; i++) {
        const float a = raw[i * 4 + 3] / 255.f;
        for (int k = 0; k < 3; k++) g.px[i * 4 + k] = raw[i * 4 + k] / 255.f * a;
        g.px[i * 4 + 3] = a;
      }
      g.w = int(w), g.h = int(h);
    } else {
      free(g.px);
      g.px = nullptr;
    }
    free(raw);
  }
  if (cv) cv->Release();
  if (fr) fr->Release();
  return g;
}
Glyph glyph_load(const char* path, const char* key) {  // the player's own file first, else the picture inside the mod
  Glyph g;
  const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
  IWICImagingFactory* f = nullptr;
  IWICBitmapDecoder* d = nullptr;
  if (SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_IWICImagingFactory, reinterpret_cast<void**>(&f)))) {
    wchar_t wpath[MAX_PATH + 40];
    bool opened = false;
    if (MultiByteToWideChar(CP_ACP, 0, path, -1, wpath, MAX_PATH + 40) && GetFileAttributesW(wpath) != INVALID_FILE_ATTRIBUTES) {
      opened = SUCCEEDED(f->CreateDecoderFromFilename(wpath, nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &d));
    } else if (const GlyphFile* e = glyph_embedded(key)) {
      IStream* s = nullptr;
      if (HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, e->size)) {
        if (void* p = GlobalLock(h)) {
          memcpy(p, e->data, e->size);
          GlobalUnlock(h);
        }
        if (SUCCEEDED(CreateStreamOnHGlobal(h, TRUE, &s)) && SUCCEEDED(f->CreateDecoderFromStream(s, nullptr, WICDecodeMetadataCacheOnDemand, &d))) opened = true;
        if (s) s->Release();
      }
    }
    if (opened) g = glyph_decode(f, d);
    if (d) d->Release();
    f->Release();
  }
  if (SUCCEEDED(com)) CoUninitialize();
  return g;
}
const Glyph* glyph_for(char id, bool ps) {
  static Glyph cache[2][128];
  static bool tried[2][128];
  const int i = uint8_t(id) & 127;
  if (!tried[ps][i]) {
    tried[ps][i] = true;
    if (const char* name = glyph_file(id, ps)) {
      char path[MAX_PATH + 40], key[64];
      snprintf(path, sizeof path, "%sglyphs\\%s\\%s.png", g_dir, ps ? "ps3" : "xbox", name);
      snprintf(key, sizeof key, "%s/%s", ps ? "ps3" : "xbox", name);
      cache[ps][i] = glyph_load(path, key);
    }
  }
  return cache[ps][i].px ? &cache[ps][i] : nullptr;
}
float drawn_aspect(char id) { return strchr("efghijkl", id) ? 1.55f : strchr("yzs", id) ? 2.6f : id == 'o' ? 3.f : 1.f; }
float button_aspect(char id) {
  if (const Glyph* g = glyph_for(id, glyph_style(id))) return float(g->w) / g->h;
  return drawn_aspect(id);
}
const char* button_label(char id) {
  static const struct { char id; const char* text; } labels[] = {
      {'A', "A"}, {'B', "B"}, {'C', "X"}, {'D', "Y"}, {'e', "L1"}, {'f', "R1"}, {'g', "L2"}, {'h', "R2"}, {'i', "LB"}, {'j', "RB"},
      {'k', "LT"}, {'l', "RT"}, {'m', "L3"}, {'n', "R3"}, {'y', "CREATE"}, {'z', "BACK"},
      {'s', "START"}, {'o', "OPTIONS"}, {'q', "L"}};
  for (const auto& l : labels)
    if (l.id == id) return l.text;
  return nullptr;
}
bool button_sample(char id, float u, float v, float* c) {  // u, v: -1..1 over the height; color at that point
  auto set = [&](float r, float g, float b, float a) { c[0] = r; c[1] = g; c[2] = b; c[3] = a; return true; };
  const float au = fabsf(u), av = fabsf(v), r = sqrtf(u * u + v * v);
  if (strchr("uvwx", id)) {  // D-pad with one arm lit
    if (!((au < 0.32f && av < 0.95f) || (av < 0.32f && au < 0.95f))) return false;
    const bool lit = id == 'u' ? v < -0.32f : id == 'v' ? v > 0.32f : id == 'w' ? u < -0.32f : u > 0.32f;
    return lit ? set(1, 1, 1, 1) : set(0.35f, 0.36f, 0.4f, 0.9f);
  }
  const float asp = drawn_aspect(id);
  if (asp > 1.f) {  // shoulder buttons and others: a rounded plate
    const float qx = au - (asp - 0.4f), qy = av - 0.45f;
    const float d = sqrtf((qx > 0 ? qx * qx : 0) + (qy > 0 ? qy * qy : 0));
    if (d > 0.4f) return false;
    return d > 0.27f ? set(0.82f, 0.84f, 0.88f, 0.95f) : set(0.09f, 0.1f, 0.13f, 0.9f);
  }
  if (r > 0.98f) return false;
  switch (id) {
    case 'a': if (au < 0.46f && av < 0.46f && (fabsf(u - v) < 0.19f || fabsf(u + v) < 0.19f)) return set(0.49f, 0.72f, 1.f, 1); break;
    case 'b': if (fabsf(r - 0.43f) < 0.095f) return set(1.f, 0.38f, 0.38f, 1); break;
    case 'c': { const float m = au > av ? au : av; if (m > 0.27f && m < 0.45f) return set(0.95f, 0.55f, 0.8f, 1); break; }
    case 'd': { const float w = v - 0.08f, e = 0.866f * au - 0.5f * w, m = w > e ? w : e; if (m > 0.13f && m < 0.31f) return set(0.3f, 0.9f, 0.65f, 1); break; }
  }
  return r > 0.86f ? set(0.62f, 0.64f, 0.7f, 0.95f) : set(0.09f, 0.1f, 0.13f, 0.9f);
}
const ButtonPic& button_pic(char id, int size) {
  static ButtonPic cache[48];
  static int next = 0;
  const bool ps = glyph_style(id);
  for (const auto& p : cache)
    if (p.id == id && p.ps == ps && p.size == size) return p;
  ButtonPic& p = cache[next++ % 48];
  free(p.runs);
  p = ButtonPic{};
  p.id = id;
  p.ps = ps;
  p.size = size;
  const Glyph* g = glyph_for(id, ps);
  const float asp = g ? float(g->w) / g->h : drawn_aspect(id);
  const int h = size, w = int(size * asp + 0.5f);
  p.runs = static_cast<ButtonRun*>(malloc(sizeof(ButtonRun) * size_t(w * h)));
  if (!p.runs) return p;
  for (int y = 0; y < h; y++) {
    const int row = p.n;
    for (int x = 0; x < w; x++) {
      float sum[4] = {};
      if (g) {  // the picture's pixels that fall into this one, averaged by area; scaled to 16 like the drawn samples
        const float x0 = float(x) * g->w / w, x1 = float(x + 1) * g->w / w, y0 = float(y) * g->h / h, y1 = float(y + 1) * g->h / h;
        float area = 0;
        for (int sy = int(y0); sy < g->h && sy < y1; sy++)
          for (int sx = int(x0); sx < g->w && sx < x1; sx++) {
            const float cover = (fminf(sx + 1.f, x1) - fmaxf(float(sx), x0)) * (fminf(sy + 1.f, y1) - fmaxf(float(sy), y0));
            const float* q = g->px + (sy * g->w + sx) * 4;
            for (int k = 0; k < 4; k++) sum[k] += q[k] * cover;
            area += cover;
          }
        if (area > 0)
          for (int k = 0; k < 4; k++) sum[k] *= 16 / area;
      } else
        for (int s = 0; s < 16; s++) {
          float c[4];
          const float u = ((x + (s % 4 + 0.5f) / 4) / w * 2 - 1) * asp, v = (y + (s / 4 + 0.5f) / 4) / h * 2 - 1;
          if (!button_sample(id, u, v, c)) continue;
          for (int k = 0; k < 3; k++) sum[k] += c[k] * c[3];
          sum[3] += c[3];
        }
      if (sum[3] < 0.8f) continue;
      float c[4];
      for (int k = 0; k < 3; k++) c[k] = floorf(sum[k] / sum[3] * 24 + 0.5f) / 24;
      c[3] = floorf(sum[3] / 16 * 16 + 0.5f) / 16;
      ButtonRun* last = p.n > row ? &p.runs[p.n - 1] : nullptr;
      if (last && last->x + last->w == x && !memcmp(last->rgba, c, sizeof c)) {
        last->w++;
        continue;
      }
      ButtonRun& r = p.runs[p.n++];
      r = {uint16_t(x), uint16_t(y), 1, 1, {c[0], c[1], c[2], c[3]}};
    }
    // equal pieces under each other become one
    int keep = row;
    for (int i = row; i < p.n; i++) {
      bool joined = false;
      for (int j = 0; j < row && !joined; j++) {
        ButtonRun& a = p.runs[j];
        if (a.x == p.runs[i].x && a.w == p.runs[i].w && a.y + a.h == y && !memcmp(a.rgba, p.runs[i].rgba, 16)) {
          a.h++;
          joined = true;
        }
      }
      if (!joined) p.runs[keep++] = p.runs[i];
    }
    p.n = keep;
  }
  return p;
}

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
float button_height(void* font) { return static_cast<float>(*reinterpret_cast<int*>(uintptr_t(font) + 4)) * 1.12f; }
float button_room(char id, void* font) { return button_height(font) * (button_aspect(id) + 0.12f); }
void capital_place(void* font, float* middle, float* height) {
  const uintptr_t b = *reinterpret_cast<uintptr_t*>(uintptr_t(font) + 0x14) + ('B' - 0x20) * 0x18;
  *height = *reinterpret_cast<uint8_t*>(b + 6);
  *middle = *reinterpret_cast<int8_t*>(b + 3) + *height / 2;
}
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
void dpad_text(const char* s, float* x, float* y);
extern "C" void on_text(const float* rgba, const char* s, int max, void* font, float x, float y, float sx, float sy, float rot, int style) {
  if (s) note_menu_text(s, font, x, y, sx, sy), ammo_text(rgba, s, font, x, y, sx, sy);
  if (g_hideTexts && !g_ours) return;
  if (s) score_text(s, font, &y, &sx, &sy);
  char own[128];
  s = for_pad(s, own);
  if (!s || !strchr(s, '\x01')) return raw_text(rgba, s, max, font, x, y, sx, sy, rot, style);
  dpad_text(s, &x, &y);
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
    const float h = button_height(font) * sy;
    float middle, tall;
    capital_place(font, &middle, &tall);
    const int size = h < 8 ? 8 : h > 120 ? 120 : int(h + 0.5f);
    const float left = floorf(x + button_height(font) * sx * 0.06f + 0.5f), top = floorf(y + middle * sy - size / 2.f + 0.5f);
    const float alpha = rgba ? rgba[3] : 1.f;
    const ButtonPic& p = button_pic(id, size);
    for (int i = 0; i < p.n; i++) {
      const ButtonRun& r = p.runs[i];
      const float c[4] = {r.rgba[0], r.rgba[1], r.rgba[2], r.rgba[3] * alpha};
      ui_rect(left + r.x, top + r.y, r.w, r.h, c);
    }
    if (const char* label = glyph_for(id, glyph_style(id)) ? nullptr : button_label(id)) {
      static const float green[3] = {0.45f, 0.9f, 0.35f}, red[3] = {1, 0.38f, 0.33f}, blue[3] = {0.4f, 0.65f, 1}, yellow[3] = {1, 0.85f, 0.25f}, white[3] = {0.95f, 0.96f, 1};
      const float* t = id == 'A' ? green : id == 'B' ? red : id == 'C' ? blue : id == 'D' ? yellow : white;
      const float c[4] = {t[0], t[1], t[2], alpha}, k = label[1] ? 0.7f : 1.f;
      const float w = raw_width(label, 0, font) * sx * k;
      raw_text(c, label, 0x7fffffff, font, left + (size * button_aspect(id) - w) / 2, top + size / 2.f - middle * sy * k, sx * k, sy * k, 0, 0);
    }
    x += button_room(id, font) * sx;
    s = m + 2;
  }
}
// The key of a command, asked for by every hint: with a controller its button. The text of the game goes to "out".
bool pad_for_hints(bool* playstation);  // of the player whose half is being made
extern "C" int on_key(char* out, const char* command) {
  static const struct { const char *command, *ps, *xbox; } keys[] = {
      {"+activate", "\x01""c", "\x01""C"}, {"+usereload", "\x01""c", "\x01""C"}, {"+reload", "\x01""c", "\x01""C"}, {"+gostand", "\x01""a", "\x01""A"},
      {"+moveup", "\x01""a", "\x01""A"}, {"+stance", "\x01""b", "\x01""B"}, {"togglecrouch", "\x01""b", "\x01""B"}, {"toggleprone", "\x01""b", "\x01""B"},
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
template <class Draw> void in_pieces(const char* s, void* font, float x, float y, float sx, float sy, const float* rgba, Draw draw) {
  char part[512], color[3] = "";
  while (*s) {
    const char* m = strchr(s, '\x01');
    const size_t n = m ? size_t(m - s) : strlen(s);
    snprintf(part, sizeof part, "%s%.*s", color, int(n < 500 ? n : 500), s);
    for (size_t i = 0; i + 1 < n; i++)
      if (s[i] == '^' && s[i + 1] >= '0' && s[i + 1] <= '9') color[0] = '^', color[1] = s[i + 1];
    if (n) draw(part, x), x += raw_width(part, 0, font) * sx;
    if (!m || !m[1]) break;
    const char button[3] = {1, m[1], 0};
    on_text(rgba, button, 0x7fffffff, font, x, y, sx, sy, 0, 0);
    x += button_room(m[1], font) * sx;
    s = m + 2;
  }
}
void hook_glow_text(const char* s, void* font, float x, float y, float sx, float sy, const float* rgba, int style, const float* glow, int on) {  // 0x5b61dd
  const auto draw = reinterpret_cast<void (*)(const char*, void*, float, float, float, float, const float*, int, const float*, int)>(0x6f6020);
  char own[128];
  s = for_pad(s, own);
  if (!s || !strchr(s, '\x01')) return draw(s, font, x, y, sx, sy, rgba, style, glow, on);
  in_pieces(s, font, x, y, sx, sy, rgba, [&](const char* t, float at) { draw(t, font, at, y, sx, sy, rgba, style, glow, on); });
}
void hook_plain_text(const char* s, int max, void* font, float x, float y, float sx, float sy, const float* rgba, int style, int a, int b, int c, int d, int e, int f) {  // 0x5b6223
  const auto draw = reinterpret_cast<void (*)(const char*, int, void*, float, float, float, float, const float*, int, int, int, int, int, int, int)>(0x6f6160);
  char own[128];
  s = for_pad(s, own);
  if (!s || !strchr(s, '\x01')) return draw(s, max, font, x, y, sx, sy, rgba, style, a, b, c, d, e, f);
  in_pieces(s, font, x, y, sx, sy, rgba, [&](const char* t, float at) { draw(t, max, font, at, y, sx, sy, rgba, style, a, b, c, d, e, f); });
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
