/*
 * DipStick Lite: the 2.8" NanoVNA-H (STM32F072, 16 KB RAM, 320x240).
 *
 * Portrait (ports on top, like the H4), drawn straight to the screen with the
 * stock LCD code and fonts:
 * the H has no RAM to spare for the H4's display list. Antenna Check, Tune
 * Mode, SWR chart, Cable Check and the calibration wizard, using the same
 * analyzer (dt_analyzer.c) as the H4 build.
 *
 * Included from ui.c, so it uses ui.c's button and touch helpers.
 * GPL v3 or later, like the rest of the firmware.
 */

// Settings kept in the config's spare bytes (same places as the H4 build)
#define L_CFG_FLAGS  config._reserved[1]
#define L_CFG_BAND   config._reserved[2]   // last band used + 1 (0 = none); bit5 power-on menu; bit6 antenna type (L_ANT_TYPE); bit7 ITU with FLAGS 0x04
#define L_CFG_COAX   config._reserved[0]   // Cable Check coax type (the H4 keeps its theme here; Lite has none)
#define L_FLAG_ROT_ALT 0x01                // the other portrait orientation
#define L_FLAG_JOG_REV 0x02                // jog direction reversed
#define L_FLAG_ITU0    0x04                // ITU region bit 0 (shared with H4)
#define L_FLAG_METRES  0x20
// Antenna type for the trim advice, 3 bits: FLAGS 0x08 and 0x80, and bit 6 of the band byte.
// (FLAGS 0x40 is left alone: other work uses it as a marker.) 0 = percent only.
#define L_ANT_N        6
#define L_ANT_TYPE     (((L_CFG_FLAGS >> 3) & 1) | ((L_CFG_FLAGS >> 6) & 2) | ((L_CFG_BAND >> 4) & 4))
static const char *const l_ant_name[L_ANT_N] = {"% only", "dipole", "1/4 vertical", "EFHW 80m", "EFHW 40m", "EFHW 20m"};
static const char *const l_ant_what[L_ANT_N] = {"", "each leg", "the radiator", "the wire", "the wire", "the wire"};
static const freq_t l_efhw_f[3] = {3650000, 7100000, 14150000};   // an EFHW's lowest band: where its wire is 1 half wave
#define L_BAND_ITU1    0x80
#define L_BAND_PWR_MENU 0x20               // power on to the menu, not the last band (free on Lite: the H4 keeps custom VF bits here)

// Portrait: the panel is turned a quarter turn (MADCTL), so the screen is
// LCD_HEIGHT wide and LCD_WIDTH tall. Same rotation values as the H4 build.
void lcd_set_rotation(uint8_t r);
#define L_ROT_PORTRAIT      3
#define L_ROT_PORTRAIT_ALT  1
#define L_W        LCD_HEIGHT              // 240
#define L_H        LCD_WIDTH               // 320
#define L_BAR_H    18                      // title bar
#define L_KEYS_Y   280                     // soft keys
#define L_KEYS_H   (L_H - L_KEYS_Y)
#define L_ROW_H    30                      // list rows
#define L_ROWS     ((L_KEYS_Y - L_BAR_H) / L_ROW_H)

// Colours (RGB565)
#define C_BG     RGB565(0, 0, 0)
#define C_TEXT   RGB565(255, 255, 255)
#define C_MUTED  RGB565(205, 205, 205)
#define C_LINE   RGB565(70, 70, 70)
#define C_ACCENT RGB565(255, 200, 0)
#define C_GOOD   RGB565(40, 220, 90)
#define C_WARN   RGB565(255, 140, 0)
#define C_BAD    RGB565(255, 60, 60)
#define C_KEY    RGB565(40, 40, 40)
#define C_Z_GOOD RGB565(0, 95, 35)                // SWR zones behind the charts: to 1.5,
#define C_Z_OK   RGB565(105, 90, 0)               // 1.5 to 2,
#define C_Z_BAD  RGB565(105, 20, 20)              // above 2

enum { LV_MENU, LV_CHECK, LV_BANDS, LV_TUNE, LV_CHART, LV_CABLE, LV_COAX, LV_CAL_SETUP, LV_CAL_STEP, LV_CAL_DONE, LV_ABOUT, LV_HF, LV_SMITH, LV_KEYPAD, LV_SETTINGS, LV_STUB, LV_CHOKE };
// PC link: USB or the board's serial pins, the stock CONNECTION setting. A unit
// that had it on SERIAL before DipStick went in answers nothing over USB, and
// the stock menu that changes it is gone (issue #20), so the menu lists it.
#ifdef DT_LITE_SMITH   // experimental: a Smith chart, in the flash freed by leaving SD card support out
#define LM_SMITH_E LM_SMITH,
#define LM_SMITH_S "Smith Chart",
#else
#define LM_SMITH (-1)
#define LM_SMITH_E
#define LM_SMITH_S
#endif
// One table for both lists: the main menu is the entries up to Settings, and
// the Settings list is the ones after it (LM_GEN on), as on the H4 (issue #97)
enum { LM_CHECK, LM_TUNE, LM_CHART, LM_SMITH_E LM_HF, LM_CABLE, LM_COAX, LM_STUB, LM_CHOKE, LM_CAL, LM_SET, LM_GEN, LM_ROT, LM_JOG, LM_PWR, LM_ANT, LM_ITU, LM_LINK, LM_TOUCH, LM_DFU, LM_ABOUT, LM_COUNT };
#define LM_MAIN_N  LM_GEN                  // entries on the main menu
#define LM_SET_N   (LM_COUNT - LM_GEN)     // entries under Settings
static const char *const l_menu[LM_COUNT] = {
  "Antenna Check", "Tune Mode", "SWR Chart", LM_SMITH_S "HF Overview", "Cable Check", "Coax Test", "Stub Tuner", "Choke Test", "Calibrate", "Settings", "Generator", "Screen", "Jog", "Power on", "Antenna type", "ITU region", "PC link", "Touch cal", "Firmware", "About"
};

// ITU region, coded as on the H4: 0 or 1 = Region 2, 2 = Region 1, 3 = Region 3
static int l_itu_load(void) {
  int c = ((L_CFG_FLAGS & L_FLAG_ITU0) ? 1 : 0) | ((L_CFG_BAND & L_BAND_ITU1) ? 2 : 0);
  return c == 2 ? DT_ITU_R1 : c == 3 ? DT_ITU_R3 : DT_ITU_R2;
}
static void l_itu_store(int r) {
  L_CFG_FLAGS &= (uint8_t)~L_FLAG_ITU0;
  L_CFG_BAND &= (uint8_t)~L_BAND_ITU1;
  if (r == DT_ITU_R1) L_CFG_BAND |= L_BAND_ITU1;
  else if (r == DT_ITU_R3) { L_CFG_BAND |= L_BAND_ITU1; L_CFG_FLAGS |= L_FLAG_ITU0; }
}

typedef struct { const char *name; freq_t lo, hi; uint8_t slot; } l_calrange_t;
static const l_calrange_t l_cal_ranges[] = {
  {"HF ALL",       1500000,   31000000, 0},
  {"VHF/UHF",     45000000,  475000000, 1},
  {"LoRa/33cm",  800000000, 1000000000, 2},
  {"ADS-B",      940000000, 1120000000, 3},   // 978 and 1090 (chevybowtie, pull request #104)
};
#define L_CAL_PRESETS 4
static const uint8_t l_cal_type[3] = {CAL_OPEN, CAL_SHORT, CAL_LOAD};
static const char *const l_cal_part[3] = {"OPEN", "SHORT", "LOAD"};

static const struct { const char *name; float vf; } l_coax[] = {
  {"RG-58", 0.66f}, {"RG-8X", 0.78f}, {"RG-213", 0.66f}, {"LMR-240", 0.84f}, {"LMR-400", 0.85f},
  {"RG-174", 0.66f}, {"RG-316", 0.69f}, {"RG-6", 0.85f}, {"RG-59", 0.66f},
};
#define L_COAX_COUNT ((int)(sizeof l_coax / sizeof l_coax[0]))

#define L_KP_LEN   9                       // digits and one point in the number pad
static const freq_t l_tune_steps[] = {1000, 10000, 100000, 1000000};
#define L_TUNE_STEPS 4

#define L_HF_BANDS 11                      // the first rows of the band list: 160m to 10m, with 11m
// The band on row i of the band list. 11m goes between 12m and 10m, but stays last of the
// services in dt_bands[]: the power-on band is saved by its index there.
#define L_BAND_11M 23
#define L_ROW_11M  9
static int l_row_band(int i) { return i == L_ROW_11M ? L_BAND_11M : i > L_ROW_11M && i <= L_BAND_11M ? i - 1 : i; }
static int l_band_row(int b) { return b == L_BAND_11M ? L_ROW_11M : b >= L_ROW_11M && b < L_BAND_11M ? b + 1 : b; }
static struct {
  bool active, dirty, have, live;       // dirty: draw it all; live: only what a sweep changed
  uint8_t mode, dfu_armed;
  uint8_t view, sel, top;
  uint8_t cal_range, cal_step, cal_warn, cal_bad;
  uint8_t tune_step, cab_done, saved_coax, about_taps, hf_ok, zoom;
  // Coax Test: step 0 length, 1 open, 2 short, 3 results
  uint8_t cx_step, cx_lstep, cx_err;
  int16_t cx_len10;                      // real length in tenths of a foot or metre, 0 = not given
  float cx_z0;
  dt_cable_t cx;
  int16_t marker;                        // SWR chart marker point
  freq_t tune_f;
  float tune_swr, tune_r, tune_x, tune_best;
  dt_result_t res;
  dt_cable_t cab;
  // Number pad (issue #68): the TARGET in Antenna Check, or the frequency in Tune Mode
  char kp[L_KP_LEN + 1];
  uint8_t kp_target;                     // 1: opened from Antenna Check, to type the TARGET; 2: the Stub Tuner's
  const char *kp_err;
  // Stub Tuner
  freq_t st_target;                      // 0 = not typed yet
  float st_f;                            // the resonance, MHz
  uint8_t st_state;                      // ST_...
  bool st_half, st_short, st_fine;       // cutting a 1/2 wave; far end shorted; sweeping close in
  // Choke Test: power through to PORT 2 in each HF band, leads joined and now
  uint8_t ch_state;                      // CH_...
  bool ch_hold;
  float ch_ref[L_HF_BANDS], ch_now[L_HF_BANDS];
} L;

bool dt_ui_active(void) { return L.active; }
// Wait until nothing touches the screen
static void l_touch_wait_up(void) { while (touch_check() != EVT_TOUCH_NONE) chThdSleepMilliseconds(10); }
// After a tap has been handled. A console command waiting for this thread ends the wait: with a
// touch sent over USB, the `release` that lifts it may be queued behind that command (issue #93).
// It also gives up after 2 seconds, so a panel that reads pressed for good cannot freeze the
// screen (suggested by Specter242, pull request #37). A touch that is still down does nothing.
static void l_touch_wait_up_or_cmd(void) {
  for (int t = 0; t < 200 && touch_check() != EVT_TOUCH_NONE && !dt_console_waiting(); t++) chThdSleepMilliseconds(10);
}

static void l_rotate(void) { lcd_set_rotation((L_CFG_FLAGS & L_FLAG_ROT_ALT) ? L_ROT_PORTRAIT_ALT : L_ROT_PORTRAIT); }

#include "dtl_fonts.h"   // Lite's subset of the H4 fonts (tools/dtlfont.py)

//------------------------------------------------------------------------------
// Drawing helpers. Text uses the H4's smooth fonts (Atkinson Hyperlegible, see
// dt_fonts.h): small for size 1, big for 2 to 4, huge digits for size 5.
// There's no screen buffer on the H, so each string is drawn on its own
// background into the stock spi_buffer a few rows at a time and sent to the
// screen: no extra RAM, and it paints its own background (no flicker).
//------------------------------------------------------------------------------
static void l_fill(int x, int y, int w, int h, pixel_t c) {
  if (w <= 0 || h <= 0) return;                 // lcd_fill() would take w * h as about 4 billion pixels
  background_color = c; lcd_fill(x, y, w, h);
}

static const dt_glyph_t *l_glyph(const dt_font_t *f, uint8_t ch) {
  if (ch < f->first || ch > f->last) return NULL;
  return &f->g[ch - f->first];
}
// The rows a font's printable characters use: y in l_text is the top of these,
// so a size keeps about the height the stock font had (12, 20, 50 px)
typedef struct { int8_t top, h; } l_box_t;
static l_box_t l_font_box(const dt_font_t *f) {
  static const dt_font_t *cf[3];                 // worked out once per font
  static l_box_t cb[3];
  for (int i = 0; i < 3; i++) if (cf[i] == f) return cb[i];
  int top = 127, bot = -127;
  for (int ch = 0x21; ch <= 0x7e && ch <= f->last; ch++) {
    const dt_glyph_t *g = l_glyph(f, ch);
    if (!g || !g->w) continue;
    if (g->yo < top) top = g->yo;
    if (g->yo + g->h > bot) bot = g->yo + g->h;
  }
  l_box_t r = {(int8_t)top, (int8_t)(bot - top)};
  for (int i = 0; i < 3; i++) if (!cf[i]) { cf[i] = f; cb[i] = r; break; }
  return r;
}
// A string ends at '\0' or '\n' (l_lines draws one line per '\n')
#define L_END(c) ((c) == 0 || (c) == '\n')
static const dt_font_t *l_font(int size, const char *s) {
  if (size < 2) return &dt_font_smallb;        // bold: thin 11px text is hard to read on the 2.8" screen
  if (size < 5) return &dt_font_big;
  for (const char *p = s; !L_END(*p); p++) {     // huge has digits, '.', '-', H, I only
    const dt_glyph_t *g = l_glyph(&dt_font_huge, (uint8_t)*p);
    if (*p != ' ' && (!g || !g->w)) return &dt_font_big;
  }
  return &dt_font_huge;
}
static int l_font_h(int size) {
  static int8_t h[3];
  int i = size < 2 ? 0 : size < 5 ? 1 : 2;
  if (!h[i]) h[i] = l_font_box(i == 0 ? &dt_font_smallb : i == 1 ? &dt_font_big : &dt_font_huge).h;
  return h[i];
}
#ifndef L_MISSING
#define L_MISSING(f, c) do {} while (0)     // the simulator records characters a font lacks
#endif
static int l_width_f(const dt_font_t *f, const char *s) {
  int w = 0;
  // A string of nothing but missing characters is 0 wide and l_text returns
  // before drawing, so the check has to be here too
  for (; !L_END(*s); s++) { const dt_glyph_t *g = l_glyph(f, (uint8_t)*s); if (g) w += g->adv; if (!g || !g->adv) L_MISSING(f, *s); }
  return w;
}
#ifndef L_COUNT
#define L_COUNT(n) do {} while (0)          // the simulator counts decoded pixels here
#endif
#define L_SWAP(v) ((uint16_t)(((v) >> 8) | ((v) << 8)))
#define L_RLE_KEEP 16                         // run-length decoders kept between strips
// Text at x (align: 0 left, 1 centre, 2 right), y = top of the letters
DT_HOT static int l_text(int x, int y, int align, int size, pixel_t fg, pixel_t bg, const char *s) {
  const dt_font_t *f = l_font(size, s);
  l_box_t bx = l_font_box(f);
  int w = l_width_f(f, s);
  if (align == 1) x -= w / 2; else if (align == 2) x -= w;
  if (w <= 0) return 0;
  if (x < 0) x = 0;
  if (x >= L_W) return 0;
  if (x + w > L_W) w = L_W - x;
  if (w <= 0 || w > SPI_BUFFER_SIZE) return 0;
  // 16 shades from the background to the text colour (kept for the last pair:
  // most text on a screen shares its colours)
  static pixel_t ramp[16], r_fg = 1, r_bg = 1;
  if (fg != r_fg || bg != r_bg) {
    uint16_t F = L_SWAP(fg), B = L_SWAP(bg);
    for (int a = 0; a < 16; a++) {
      int r = ((F >> 11) * a + (B >> 11) * (15 - a) + 7) / 15;
      int g = (((F >> 5) & 63) * a + ((B >> 5) & 63) * (15 - a) + 7) / 15;
      int b = ((F & 31) * a + (B & 31) * (15 - a) + 7) / 15;
      ramp[a] = L_SWAP((uint16_t)(r << 11 | g << 5 | b));
    }
    r_fg = fg; r_bg = bg;
  }
  // Run-length fonts can't jump to a row: each character's decoder (byte,
  // pixel) carries on from where the last strip stopped
  uint16_t rle_i[L_RLE_KEEP], rle_pos[L_RLE_KEEP];
  if (f->rle) for (int k = 0; k < L_RLE_KEEP; k++) rle_i[k] = rle_pos[k] = 0;
  int rows = SPI_BUFFER_SIZE / w;
  for (int r0 = 0; r0 < bx.h; r0 += rows) {
    int rh = bx.h - r0 < rows ? bx.h - r0 : rows;
    pixel_t *buf = spi_buffer;
    for (int i = 0; i < w * rh; i++) buf[i] = bg;
    int gx = 0, k = 0;
    for (const char *p = s; !L_END(*p); p++, k++) {
      const dt_glyph_t *g = l_glyph(f, (uint8_t)*p);
      if (!g || !g->adv) { L_MISSING(f, *p); if (!g) continue; }
      // glyph rows that fall in this strip: strip row r is glyph row (bx.top + r0 + r - yo)
      int gr0 = bx.top + r0 - g->yo, gr1 = gr0 + rh;
      if (gr0 < 0) gr0 = 0;
      if (gr1 > g->h) gr1 = g->h;
      if (g->w && gr0 < gr1) {
        const uint8_t *d = f->bits + g->off;
        int ox = gx + g->xo, oy = g->yo - bx.top - r0, gw = g->w;
        if (!f->rle) {
          // 2 pixels a byte: start straight at the first row in the strip
          for (int row = gr0; row < gr1; row++) {
            if ((unsigned)(oy + row) >= (unsigned)rh) continue;
            pixel_t *line = buf + (oy + row) * w + ox;
            int pos = row * gw;
            L_COUNT(gw);
            for (int col = 0; col < gw; col++, pos++) {
              int a = (pos & 1) ? (d[pos >> 1] & 15) : (d[pos >> 1] >> 4);
              if (a && (unsigned)(ox + col) < (unsigned)w) line[col] = ramp[a];
            }
          }
        } else {
          // Runs: byte = shade << 4 | (length - 1). Walk them in order, keeping
          // row and column as we go (the H's chip has no divide instruction)
          bool keep = k < L_RLE_KEEP;
          int i = keep ? rle_i[k] : 0, pos = keep ? rle_pos[k] : 0, end = gr1 * gw;
          int row = pos / gw, col = pos - row * gw, si = -1, sp = 0;
          pixel_t *line = buf + (oy + row) * w + ox;
          while (pos < end) {
            uint8_t v = d[i];
            int a = v >> 4, n = (v & 15) + 1;
            if (pos + n > end) { si = i; sp = pos; }   // runs on into the next strip: start there again
            i++; pos += n;
            L_COUNT(n);
            while (n--) {
              if (a && row >= gr0 && (unsigned)(ox + col) < (unsigned)w && (unsigned)(oy + row) < (unsigned)rh)
                line[col] = ramp[a];
              if (++col == gw) { col = 0; row++; line += w; }
            }
          }
          if (keep) { rle_i[k] = si >= 0 ? si : i; rle_pos[k] = si >= 0 ? sp : pos; }
        }
      }
      gx += g->adv;
    }
    lcd_bulk(x, y + r0, w, rh);
  }
  return w;
}
// Lines of text, one per '\n', each step pixels below the last
static void l_lines(int x, int y, int size, pixel_t fg, int step, const char *s) {
  for (;;) {
    l_text(x, y, 0, size, fg, C_BG, s);
    while (!L_END(*s)) s++;
    if (!*s++) return;
    y += step;
  }
}
static void l_hline(int y, pixel_t c) { l_fill(0, y, L_W, 1, c); }
// True while redrawing after a sweep: the screen is not cleared first, values are
// redrawn in place (text paints its own background), so nothing blinks
static bool l_live;
// Text in a fixed-width field: the text, then the rest of the field cleared,
// so a shorter new value leaves nothing of the old one behind
static void l_textf(int x, int y, int align, int size, pixel_t fg, pixel_t bg, int fw, const char *s) {
  int w = l_text(x, y, align, size, fg, bg, s), h = l_font_h(size);
  if (w >= fw) return;
  int x0 = align == 1 ? x - fw / 2 : align == 2 ? x - fw : x;
  int tx = align == 1 ? x - w / 2 : align == 2 ? x - w : x;
  if (tx > x0) l_fill(x0, y, tx - x0, h, bg);
  if (tx + w < x0 + fw) l_fill(tx + w, y, x0 + fw - tx - w, h, bg);
}

#ifndef ARG_F
#define ARG_F(x) (x)
#endif

static void l_fmt_mhz(char *b, int n, freq_t f) { plot_printf(b, n, "%.3f MHz", ARG_F((float)f / 1e6f)); }

// Battery, at the right end of the title bar: percent from the cell voltage, on the
// same scale as the H4 build (3.2 V = 0 %, 4.1 V = 100 %), white on red at 10 % or
// less. Nothing is drawn on boards that cannot measure it (older NanoVNA-H boards
// without diode D2: adc_vbat_read() gives -1). The reading is cached for 5 s.
static int16_t l_bat_pct = -1;               // percent in the title bar now (-1: none)
static int     l_bat_w;                      // width kept for it (0: none)
static void l_battery(void) {
  int v = adc_vbat_read(), p = -1;
  if (v > 0) { p = (v - 3200) * 100 / 900; if (p < 0) p = 0; if (p > 100) p = 100; }
  if (l_live && p == l_bat_pct) return;      // after a sweep: redraw only when it changed
  l_bat_pct = p;
  l_bat_w = p < 0 ? 0 : l_width_f(&dt_font_smallb, "100%");
  if (p < 0) return;
  char b[6];
  plot_printf(b, sizeof b, "%d%c", p, '%');
  l_textf(L_W - 4, 4, 2, 1, p <= 10 ? C_TEXT : C_BG, p <= 10 ? C_BAD : C_ACCENT, l_bat_w, b);
}

static void l_title(const char *t, const char *right) {
  if (!l_live) {
    l_fill(0, 0, L_W, L_BAR_H, C_ACCENT);
    l_text(4, 4, 0, 1, C_BG, C_ACCENT, "DT");
    l_text(24, 4, 0, 1, C_BG, C_ACCENT, t);
  }
  l_battery();
  if (!l_live && right) l_text(L_W - 4 - (l_bat_w ? l_bat_w + 6 : 0), 4, 2, 1, C_BG, C_ACCENT, right);
}

#ifndef L_KEYS_HOOK
#define L_KEYS_HOOK(k) do {} while (0)      // the simulator notes the key labels here
#endif
// The four soft keys. The first is the way out (MENU to the main menu, BACK one step back); the
// last is the screen's main action and is drawn in the accent colour, unless main is false.
static void l_keys5(const char *a, const char *b, const char *c, const char *d, bool main) {
  const char *k[4] = {a, b, c, d};
  L_KEYS_HOOK(k);
  if (l_live) return;
  int w = L_W / 4;
  l_fill(0, L_KEYS_Y, L_W, L_KEYS_H, C_BG);
  // The way out (a) is drawn last, at the bottom right, as on the H4 from DT-1.16; the main
  // action (d) sits just left of it. Callers still list the way out first and the main action last.
  for (int pos = 0; pos < 4; pos++) {
    int i = (pos + 1) & 3;
    if (!k[i]) continue;
    bool acc = main && i == 3;
    l_fill(pos * w + 2, L_KEYS_Y + 3, w - 4, L_KEYS_H - 5, acc ? C_ACCENT : C_KEY);
    l_text(pos * w + w / 2, L_KEYS_Y + (L_KEYS_H - 10) / 2, 1, 1, acc ? C_BG : C_TEXT, acc ? C_ACCENT : C_KEY, k[i]);
  }
}
#define l_keys(a, b, c, d)       l_keys5(a, b, c, d, true)
#define l_keys_plain(a, b, c, d) l_keys5(a, b, c, d, false)

// "Measuring..." where the soft keys are, while a blocking sweep runs
static void l_busy(void) {
  l_fill(0, L_KEYS_Y, L_W, L_KEYS_H, C_BG);
  l_text(L_W / 2, L_KEYS_Y + 12, 1, 1, C_ACCENT, C_BG, "Measuring...");
}

static bool l_cal_ok(void) { return (cal_status & CALSTAT_APPLY) != 0; }

static int l_stars(float swr) {
  return swr < 1.205f ? 5 : swr < 1.505f ? 4 : swr < 2.005f ? 3 : swr < 2.505f ? 2 : 1;
}
static void l_draw_stars(int x, int y, int n) {
  for (int i = 0; i < 5; i++) l_fill(x + i * 14, y, 10, 10, i < n ? C_ACCENT : C_LINE);
}

//------------------------------------------------------------------------------
// Bands and sweeps
//------------------------------------------------------------------------------
static void l_go(uint8_t v, uint8_t sel) {
  // A list opens on the page UP/DOWN would show
  L.view = v; L.sel = sel; L.top = sel - sel % L_ROWS; L.dirty = true; L.about_taps = 0; L.dfu_armed = 0;
  if (v != LV_CHART) L.zoom = 0;         // the zoom is the SWR Chart's own: every other view sweeps the band
}

// SWR Chart zoom out: x1 (the band and half a band each side), x3 or x9 around the
// same centre, kept inside the calibration so it stays calibrated. To see a dip that
// is outside the band, and where it is.
static const char *const l_zoom_key[3] = {"ZOOM x1", "ZOOM x3", "ZOOM x9"};
static void l_zoom_apply(void) {
  if (!L.zoom) return;
  freq_t s = get_sweep_frequency(ST_START), e = get_sweep_frequency(ST_STOP);
  freq_t c = s / 2 + e / 2, half = (e - s) / 2 * (L.zoom == 1 ? 3 : 9);
  freq_t lo = c > half ? c - half : 0, hi = c + half;
  if (cal_status & CALSTAT_APPLY) {
    if (lo < cal_frequency0) lo = cal_frequency0;
    if (hi > cal_frequency1) hi = cal_frequency1;
  }
  set_sweep_frequency(ST_START, lo);
  set_sweep_frequency(ST_STOP, hi);
}

static void l_open_band(int b) {
  dt_enter();
  dt_select_band(b);
  l_zoom_apply();
  if ((L_CFG_BAND & 0x1F) != b + 1) {
    L_CFG_BAND = (uint8_t)((L_CFG_BAND & ~0x1F) | ((b + 1) & 0x1F));
    config_save();
  }
  L.have = false;
  L.marker = sweep_points / 2;
}

static void l_band_step(int dir) {
  int i = dt_band < 0 ? dt_band + dir : l_band_row(dt_band) + dir;
  if (i < 0) i = DT_BAND_COUNT - 1;
  if (i >= DT_BAND_COUNT) i = 0;
  l_open_band(l_row_band(i));
  L.dirty = true;
}

static void l_tune_apply(void) {
  dt_tune_set(L.tune_f);
  L.tune_best = 0;
  L.live = true;
}

static void l_tune_open(void) {
  freq_t f = dt_band >= 0 ? (dt_target_freq ? dt_target_freq : dt_band_center(dt_band)) : 14200000;
  if (L.have && (L.res.flags & 0x80) && !(L.res.flags & 0x40) && L.res.f_dip >= frequency0 && L.res.f_dip <= frequency1) f = L.res.f_dip;
  L.tune_step = f >= 100000000 ? 2 : 1;
  freq_t st = l_tune_steps[L.tune_step];
  L.tune_f = (f + st / 2) / st * st;
  dt_enter();
  dt_tune_reset();
  l_tune_apply();
  l_go(LV_TUNE, 0);
}

static void l_tune_leave(void) {
  set_sweep_points(SWEEP_POINTS_MAX);
  if (dt_band >= 0) dt_select_band(dt_band);
}

//------------------------------------------------------------------------------
// Number pad (issue #68): type the TARGET in Antenna Check, or the frequency in
// Tune Mode, then kHz or MHz. As on the H4.
//------------------------------------------------------------------------------
#define L_KP_Y     92                            // top of the 3 x 4 pad
#define L_KP_ROW_H ((L_KEYS_Y - L_KP_Y) / 4)
static const char l_kp_keys[12] = {'1', '2', '3', '4', '5', '6', '7', '8', '9', '.', '0', '<'};

static void l_kp_open(uint8_t target) {
  L.kp[0] = 0; L.kp_err = NULL; L.kp_target = target;
  l_go(LV_KEYPAD, 0);
}
static void l_kp_press(char c) {
  int n = strlen(L.kp);
  L.kp_err = NULL;
  if (c == '<') { if (n) L.kp[n - 1] = 0; }
  else if (n < L_KP_LEN && (c != '.' || !strchr(L.kp, '.'))) { L.kp[n] = c; L.kp[n + 1] = 0; }
  L.live = true;
}
// The typed text times unit (1000 or 1000000) in Hz; all ones when it is too big for a frequency
static freq_t l_kp_value(uint32_t unit) {
  uint32_t whole = 0, frac = 0, scale = unit, top = 0xFFFFFFFFu / unit;
  bool point = false;
  for (const char *p = L.kp; *p; p++) {
    if (*p == '.') { point = true; continue; }
    uint32_t d = (uint32_t)(*p - '0');
    if (point) { scale /= 10; frac += d * scale; }
    else if ((whole = whole * 10 + d) >= top) return 0xFFFFFFFFu;
  }
  return whole * unit + frac;
}
// The calibration the Stub Tuner uses at f: HF or VHF/UHF. Higher up, the sweep is too far
// from 0 Hz to tell an open end from a shorted one.
#define L_STUB_MAX 475000000
static int l_stub_slot(freq_t f) { return f && f <= L_STUB_MAX ? dt_cal_slot_for(f, f) : -1; }
static void l_stub_open(void);
// The screen under the number pad. The Stub Tuner has none until it has a target.
static void l_kp_back(void) {
  if (L.kp_target == 2 && !L.st_target) l_go(LV_MENU, LM_STUB);
  else l_go(L.kp_target == 2 ? LV_STUB : L.kp_target ? LV_CHECK : LV_TUNE, 0);
}
static void l_kp_enter(uint32_t unit) {
  if (!L.kp[0]) { l_kp_back(); return; }         // nothing typed: back unchanged
  freq_t f = l_kp_value(unit);
  if (L.kp_target == 2) {
    if (l_stub_slot(f) < 0) { L.kp_err = "No calibration covers that"; L.live = true; return; }
    L.st_target = f;
    l_stub_open();
    return;
  }
  if (L.kp_target) {                             // the TARGET: anywhere in the sweep on screen
    if (f < frequency0 || f > frequency1) { L.kp_err = "Outside this band's sweep"; L.live = true; return; }
    dt_target_freq = f;
    l_kp_back();
    return;
  }
  if (f < 10000 || f > FREQUENCY_MAX) { L.kp_err = f < 10000 ? "Too low: 10 kHz or more" : "Too high for this unit"; L.live = true; return; }
  L.tune_f = f;
  while (L.tune_step > 0 && l_tune_steps[L.tune_step] > f / 10) L.tune_step--;   // a step that fits
  l_kp_back();
  l_tune_apply();
}

//------------------------------------------------------------------------------
// HF Overview: one sweep over the HF ALL calibration range, with the best SWR in
// each HF band. For multiband antennas (EFHW, fan dipole, random wire): see every
// band at once, then CHECK opens one in Antenna Check to trim it. The HF bands are the first rows of the band list.
//------------------------------------------------------------------------------
#define L_HF_LO    1500000
#define L_HF_HI   31000000
static void l_hf_sweep(void) {                   // all of HF, on the calibration that covers it
  int s = dt_cal_slot_for(L_HF_LO, L_HF_HI);
  L.hf_ok = s >= 0;
  if (L.hf_ok) {
    load_properties(s);
    set_sweep_points(SWEEP_POINTS_MAX);
    set_sweep_frequency(ST_START, L_HF_LO);
    set_sweep_frequency(ST_STOP, L_HF_HI);
    dt_enter();
  }
}
static void l_hf_open(void) {
  l_hf_sweep();
  L.have = false;
  L.marker = sweep_points / 2;
  l_go(LV_HF, 0);
}
// Lowest SWR inside band b. The 60, 30, 17 and 12 m bands are narrower than one
// sweep step (about 295 kHz): for those, the curve between the two points around
// the band centre.
static float l_hf_best(int b) {
  freq_t lo = dt_band_lo(b), hi = dt_band_hi(b);
  int n = sweep_points;
  float best = INFINITY;
  bool in = false;
  for (int i = 0; i < n; i++) {
    freq_t f = getFrequency(i);
    if (f >= lo && f <= hi) { float v = dt_swr_point(i); in = true; if (v < best) best = v; }
  }
  if (in || n < 2 || frequency1 <= frequency0) return best;
  float pos = (float)(lo / 2 + hi / 2 - frequency0) * (n - 1) / (float)(frequency1 - frequency0);
  int i = (int)pos;
  float a = dt_swr_point(i), c = dt_swr_point(i + 1);
  if (!(a < 1e6f && c < 1e6f)) return INFINITY;            // either side off the scale: HIGH
  return a + (c - a) * (pos - i);
}
// The HF band at f, or the nearest one
static int l_hf_band_at(freq_t f) {
  int best = 0; freq_t bd = 0xFFFFFFFFU;
  for (int k = 0; k < L_HF_BANDS; k++) {
    int b = l_row_band(k);
    freq_t lo = dt_band_lo(b), hi = dt_band_hi(b);
    if (f >= lo && f <= hi) return b;
    freq_t d = f < lo ? lo - f : f - hi;
    if (d < bd) { bd = d; best = b; }
  }
  return best;
}
static void l_hf_zoom(void) {
  if (!L.hf_ok) { l_go(LV_CAL_SETUP, 0); return; }
  l_open_band(l_hf_band_at(getFrequency(L.marker)));
  l_go(LV_CHECK, 0);
}

//------------------------------------------------------------------------------
// Calibration wizard (same part checks as the H4)
//------------------------------------------------------------------------------
// Did the right part go on? Judged by shape, not size, so it holds on every band and on units with a
// weak signal (issue #45): a real OPEN and SHORT read close to equal and opposite, so |o + s| is
// small next to |o - s| (0.05 to 0.14 measured on a 2.8" H from 1.5 MHz to 1 GHz; 0.7 or more with a
// LOAD in either place), and a real LOAD sits well away from both. The OPEN step cannot be judged
// alone: a wrong part there shows up at the SHORT step.
// Between a clear pair (0.4 or less) and a clear wrong part (over 0.9) the SHORT step says nothing:
// a weak unit near 1 GHz reads a correct pair as high as 0.58, because its own leakage is no longer
// small next to the signal (issue #72, measured), while another unit reads a LOAD at the OPEN step
// as low as 0.59. No one limit separates the two. The LOAD step settles it: a LOAD that reads the
// same as the OPEN step did means one of the two was the wrong part.
// Every warning can be ignored, so no unit is ever locked out of a range.
static uint8_t l_cal_check(uint8_t step) {
  int n = sweep_points, v_load = 0, v_open = 0, v_short = 0, v_openload = 0;
  if (step == 0) return 0;
  for (int i = 0; i < n; i++) {
    const float *o = cal_data[CAL_OPEN][i], *s = cal_data[CAL_SHORT][i], *l = cal_data[CAL_LOAD][i];
    float span2 = (o[0] - s[0]) * (o[0] - s[0]) + (o[1] - s[1]) * (o[1] - s[1]);
    if (step == 1) {
      float sum2 = (o[0] + s[0]) * (o[0] + s[0]) + (o[1] + s[1]) * (o[1] + s[1]);
      float mo2 = o[0] * o[0] + o[1] * o[1], ms2 = s[0] * s[0] + s[1] * s[1];
      if (sum2 <= 0.81f * span2 && mo2 <= 16.0f * ms2 && ms2 <= 16.0f * mo2) continue;
      if (s[0] * o[0] + s[1] * o[1] > 0 && mo2 < 4 * ms2 && ms2 < 4 * mo2) v_open++;   // the same part twice
      else if (ms2 < mo2) v_load++;                                    // this step read far smaller: a load
      else v_openload++;                                               // the OPEN step read far smaller
    } else {
      float dopen = (l[0] - o[0]) * (l[0] - o[0]) + (l[1] - o[1]) * (l[1] - o[1]);
      float dshort = (l[0] - s[0]) * (l[0] - s[0]) + (l[1] - s[1]) * (l[1] - s[1]);
      if (dopen < dshort) {                                            // within a quarter of the way: that part again
        if (dopen < 0.0625f * span2) {
          float sum2 = (o[0] + s[0]) * (o[0] + s[0]) + (o[1] + s[1]) * (o[1] + s[1]);
          if (sum2 <= 0.16f * span2) v_open++;                         // OPEN and SHORT were a clear pair: this is the OPEN again
          else v_openload++;                                           // not clear which of the two was wrong
        } else if (dshort > 2.25f * span2) v_openload++;               // OPEN and LOAD were swapped
      }
      else if (dshort < 0.0625f * span2) v_short++;
    }
  }
  int half = n / 2;
  if (step == 2 && v_open + v_openload > half) return v_openload > v_open ? 4 : 1;
  if (v_openload > half) return 4;
  if (v_load > half) return 3;
  if (v_open > half) return 1;
  if (v_short > half) return 2;
  return 0;
}

static void l_render(void);

static void l_cal_begin(uint8_t r) {
  L.cal_range = r;
  set_sweep_points(SWEEP_POINTS_MAX);
  set_sweep_frequency(ST_START, l_cal_ranges[r].lo);
  set_sweep_frequency(ST_STOP, l_cal_ranges[r].hi);
  cal_status = 0;
  L.cal_step = L.cal_warn = 0;
  l_go(LV_CAL_STEP, 0);
}

static void l_cal_advance(void) {
  L.cal_warn = 0;
  if (L.cal_step < 2) { L.cal_step++; L.dirty = true; return; }
  cal_done();
  dt_cal_repair();
  uint8_t slot = l_cal_ranges[L.cal_range].slot;
  current_props._reserved = 0;
  L.cal_bad = caldata_save(slot) != 0 || !caldata_verify(slot);
  l_go(LV_CAL_DONE, 0);
}

static void l_cal_measure(void) {
  l_busy();
  cal_collect(l_cal_type[L.cal_step]);
  L.cal_warn = l_cal_check(L.cal_step);
  if (!L.cal_warn) l_cal_advance();
  L.dirty = true;
}

//------------------------------------------------------------------------------
// Cable Check: length and far end, from the HF (or VHF) calibration sweep
//------------------------------------------------------------------------------
// Keep jog and touch steps in RAM until measurement or exit.
static void l_save_coax(void) {
  if (L_CFG_COAX != L.saved_coax) {
    config_save();
    L.saved_coax = L_CFG_COAX;
  }
}

static void l_cable_measure(void) {
  l_save_coax();
  l_busy();
  int s = dt_cal_slot_for(3000000, 28000000), sb = dt_cal_slot_for(50000000, 200000000);
  if (s < 0) { s = sb; sb = -1; }
  L.cab.flags = 0;
  if (s >= 0) {
    load_properties(s);
    dt_sweep_now(cal_frequency0, cal_frequency1, SWEEP_POINTS_MAX);
    dt_cable_analyze(&L.cab, cal_frequency0, cal_frequency1);
    // Short cables (issue #113): the HF sweep turns the phase too little to read a
    // few feet, so measure again on the VHF/UHF sweep and keep that if it is clean
    if (sb >= 0 && (L.cab.flags & (DT_CABLE_VALID | DT_CABLE_ALIAS | DT_CABLE_LOADED)) == DT_CABLE_VALID &&
        299792458.0f * 0.66f * L.cab.delay / 2 < 5.0f) {
      dt_cable_t hf = L.cab;
      load_properties(sb);
      dt_sweep_now(cal_frequency0, cal_frequency1, SWEEP_POINTS_MAX);
      dt_cable_analyze(&L.cab, cal_frequency0, cal_frequency1);
      if ((L.cab.flags & (DT_CABLE_VALID | DT_CABLE_ALIAS)) != DT_CABLE_VALID) L.cab = hf;
    }
  }
  L.cab_done = 1;
  if (dt_band >= 0) dt_select_band(dt_band);
  L.dirty = true;
}

//------------------------------------------------------------------------------
// Coax Test: velocity factor from a known length, impedance from open and short
//------------------------------------------------------------------------------
#define L_CX_NOCAL   1
#define L_CX_LOADED  2
#define L_CX_LONG    3
#define L_CX_NOSHORT 4
#define L_CX_SHORTED 5
static const int16_t l_cx_steps[3] = {1, 10, 100};   // 0.1, 1, 10 ft or m

static void l_cx_restore(void) {
  if (dt_band >= 0) dt_select_band(dt_band);
  else { int sl = dt_any_cal_slot(); if (sl >= 0) load_properties(sl); }
}
static void l_cx_open(void) {
  l_busy();
  L.cx_err = 0;
  if (dt_coaxtest_open(&L.cx) < 0) L.cx_err = L_CX_NOCAL;
  else if (!(L.cx.flags & DT_CABLE_VALID)) L.cx_err = L_CX_NOCAL;
  else if (L.cx.flags & DT_CABLE_LOADED) L.cx_err = L_CX_LOADED;
  else if (L.cx.flags & DT_CABLE_ALIAS) L.cx_err = L_CX_LONG;
  else if (L.cx.flags & DT_CABLE_SHORT) L.cx_err = L_CX_SHORTED;
  else L.cx_step = 2;
  l_cx_restore();
  L.dirty = true;
}
static void l_cx_short(void) {
  l_busy();
  dt_cable_t c;
  float z = dt_coaxtest_z0(&c);
  L.cx_err = 0;
  if (z < 0) L.cx_err = L_CX_NOSHORT;
  else { L.cx_z0 = z; L.cx_step = 3; }
  l_cx_restore();
  L.dirty = true;
}
// Real length in metres, 0 if not given
static float l_cx_len_m(void) {
  float v = L.cx_len10 / 10.0f;
  return (L_CFG_FLAGS & L_FLAG_METRES) ? v : v / 3.28084f;
}

//------------------------------------------------------------------------------
// Stub Tuner: cut a coax stub, open or shorted at the far end, to a 1/4 or 1/2
// wave at a target frequency. A sweep over the whole calibration finds the stub
// (its delay and far end, as in Cable Check), then sweeps 10% either side of the
// resonance follow it while it is trimmed. At resonance the reflection is real:
// -1 for a 1/4 wave open or a 1/2 wave shorted, +1 for the other two. A straight
// line through the phase of every point finds it: X itself jumps from one end of
// its scale to the other at the +1 ones, and near either kind a little noise
// makes several false sign changes between neighbouring points.
//------------------------------------------------------------------------------
enum { ST_FIND, ST_NOCAL, ST_NOSTUB, ST_LOADED, ST_LONG, ST_FAR, ST_OK };
#define L_STUB_ON_TARGET 0.005f                  // this close counts as done
#define L_STUB_NEAR      0.02f                   // further off, suggest only part of the cut:
#define L_STUB_SAFE      0.8f                    // coax can't be put back, and the VF is never exact

static void l_stub_find(void) {                  // start again with the wide sweep
  int s = l_stub_slot(L.st_target);
  L.st_fine = false;
  L.st_state = s < 0 ? ST_NOCAL : ST_FIND;
  if (s >= 0) {
    load_properties(s);
    set_sweep_points(SWEEP_POINTS_MAX);
    set_sweep_frequency(ST_START, cal_frequency0);
    set_sweep_frequency(ST_STOP, cal_frequency1);
  }
  L.live = true;
}
static void l_stub_open(void) {
  dt_enter();
  l_stub_find();
  l_go(LV_STUB, 0);
}
static void l_stub_window(void) {                // sweep 10% either side of the resonance
  float f = L.st_f * 1e6f;
  freq_t lo = (freq_t)(f * 0.9f), hi = (freq_t)(f * 1.1f);
  if (lo < cal_frequency0) lo = cal_frequency0;
  if (hi > cal_frequency1) hi = cal_frequency1;
  set_sweep_frequency(ST_START, lo);
  set_sweep_frequency(ST_STOP, hi);
  L.st_fine = true;
}
static bool l_stub_in_cal(float mhz) { return mhz * 1e6f >= cal_frequency0 && mhz * 1e6f <= cal_frequency1; }

static void l_stub_wide(void) {
  dt_cable_t c;
  dt_cable_analyze(&c, cal_frequency0, cal_frequency1);
  if (!(c.flags & DT_CABLE_VALID))  { L.st_state = ST_FIND; return; }
  if (c.flags & DT_CABLE_LOADED)    { L.st_state = ST_LOADED; return; }
  if (c.flags & DT_CABLE_ALIAS)     { L.st_state = ST_LONG; return; }
  if (c.delay < 0.5e-9f)            { L.st_state = ST_NOSTUB; return; }   // a 1/4 wave at 1 GHz: just the bare port
  L.st_short = (c.flags & DT_CABLE_SHORT) != 0;
  L.st_f = (L.st_half ? 1e-6f : 0.5e-6f) / c.delay;                        // the delay is there and back
  if (l_stub_in_cal(L.st_f)) { L.st_state = ST_FIND; l_stub_window(); }
  else L.st_state = ST_FAR;                      // only this estimate: keep the wide sweep going
}

// The resonance in the close sweep, in MHz, or 0 if this sweep doesn't show the one we want
static float l_stub_fit(void) {
  int n = sweep_points;
  float sgn = L.st_half == L.st_short ? -1.0f : 1.0f;   // 1/4 open and 1/2 shorted: G = -1
  float f0 = getFrequency(0) * 1e-6f, sx = 0, sy = 0, sxx = 0, sxy = 0, mag = 0;
  for (int i = 0; i < n; i++) {
    float re = measured[0][i][0] * sgn, im = measured[0][i][1] * sgn;
    float x = getFrequency(i) * 1e-6f - f0, y = vna_atan2f(im, re);
    sx += x; sy += y; sxx += x * x; sxy += x * y;
    mag += vna_sqrtf(re * re + im * im);
  }
  float den = n * sxx - sx * sx;
  if (den <= 0 || mag < 0.3f * n) return 0;
  float slope = (n * sxy - sx * sy) / den;        // rad per MHz
  if (slope >= 0) return 0;
  float f = f0 + (sx - sy / slope) / n;
  // The phase turns by about pi from 0 Hz to a 1/4 wave and 2 pi to a 1/2 wave; near the resonance
  // 75 ohm coax turns it 1.5 times as fast, or as slow. A 3/4 wave turns it 3 times as far.
  float turn = -slope * f / (L.st_half ? 2 * VNA_PI : VNA_PI);
  return turn > 0.5f && turn < 2.0f && l_stub_in_cal(f) && f * 1e6f > frequency0 * 0.98f && f * 1e6f < frequency1 * 1.02f ? f : 0;
}

static void l_stub_sweep(void) {                 // after every sweep
  if (L.st_state == ST_NOCAL) return;
  if (!L.st_fine) { l_stub_wide(); return; }
  float f = l_stub_fit();
  if (f <= 0) { l_stub_find(); return; }         // another stub, or cut a long way: look again
  L.st_f = f;
  L.st_state = ST_OK;
  float mid = (frequency0 / 2 + frequency1 / 2) * 1e-6f, off = f / mid;
  if (off < 0.96f || off > 1.04f) l_stub_window();
}

//------------------------------------------------------------------------------
// Choke Test: how much a common-mode choke blocks on each HF band. The choke goes
// between the centres of PORT 1 and PORT 2, shield and centre of its coax joined
// at each end, and the two grounds together. Everything is relative to a reading
// with the two leads joined, so it needs no calibration, and uses none.
//------------------------------------------------------------------------------
enum { CH_ASK, CH_BADREF, CH_RUN };
// Raw |S21| on a 2.8" H over 1.8-29.7 MHz: about 0.77 joined, 0.0002 to 0.01 with nothing on
// the ports. Below 0.1 (power 0.01) the leads aren't joined, or the choke is already in.
#define L_CHOKE_LO 1800000
#define L_CHOKE_HI 29700000
#define L_CHOKE_REF_MIN 0.01f
#define L_CHOKE_GOOD    30                       // dB, about 3000 ohm
#define L_CHOKE_OK      20                       // dB, about 900 ohm
// More than this on 160 m (18000 ohm) is open leads, not a choke
#define L_CHOKE_OPEN    45

static void l_choke_read(float *p) {             // the three points nearest each band's centre
  for (int b = 0; b < L_HF_BANDS; b++) {
    int i = (int)((dt_band_center(l_row_band(b)) - frequency0) / ((frequency1 - frequency0) / (sweep_points - 1)));
    if (i < 1) i = 1;
    if (i > sweep_points - 2) i = sweep_points - 2;
    p[b] = 1e-12f;
    for (int k = i - 1; k <= i + 1; k++) p[b] += measured[1][k][0] * measured[1][k][0] + measured[1][k][1] * measured[1][k][1];
    p[b] /= 3;
  }
}
static void l_choke_open(void) {
  dt_enter();
  cal_status = 0;                                // raw readings; l_cx_restore brings it back
  L.ch_state = CH_ASK;
  l_go(LV_CHOKE, 0);
}
static void l_choke_main(void) {                 // MEASURE with the leads joined, then HOLD
  L.dirty = true;
  if (L.ch_state == CH_RUN) { L.ch_hold = !L.ch_hold; return; }
  l_busy();
  dt_sweep_now(L_CHOKE_LO, L_CHOKE_HI, SWEEP_POINTS_MAX);
  l_choke_read(L.ch_ref);
  L.ch_state = CH_RUN;
  L.ch_hold = false;
  for (int b = 0; b < L_HF_BANDS; b++) {
    L.ch_now[b] = L.ch_ref[b];
    if (L.ch_ref[b] < L_CHOKE_REF_MIN) L.ch_state = CH_BADREF;
  }
}

//------------------------------------------------------------------------------
// Screens
//------------------------------------------------------------------------------
static void l_list(const char *title, int n, const char *(*label)(int), const char *(*value)(int)) {
  if (L.sel < L.top) L.top = L.sel;
  if (L.sel >= L.top + L_ROWS) L.top = L.sel - L_ROWS + 1;
  l_title(title, NULL);
  for (int r = 0; r < L_ROWS; r++) {
    int i = L.top + r, y = L_BAR_H + r * L_ROW_H;
    bool on = i == L.sel;
    pixel_t bg = on ? C_KEY : C_BG;
    l_fill(0, y, L_W, L_ROW_H, bg);
    if (i >= n) continue;
    if (on) l_fill(0, y, 4, L_ROW_H, C_ACCENT);
    l_text(12, y + 6, 0, 2, on ? C_ACCENT : C_TEXT, bg, label(i));
    if (value) { const char *v = value(i); if (v) l_text(L_W - 8, y + 10, 2, 1, C_MUTED, bg, v); }
  }
  // the strip between the last row and the keys: clear what the last screen left there
  int sy = L_BAR_H + L_ROWS * L_ROW_H;
  l_fill(0, sy, L_W, L_KEYS_Y - sy, C_BG);
  // ...and say so when the list goes on past the screen (issue #118: on the Smith build
  // Settings is the ninth row, and nothing showed there was one)
  if (L.top > 0)          l_text(12, sy + 6, 0, 1, C_MUTED, C_BG, "MORE ABOVE");
  if (L.top + L_ROWS < n) l_text(L_W - 8, sy + 6, 2, 1, C_ACCENT, C_BG, "MORE BELOW");
}

static const char *l_menu_label(int i) { return l_menu[i]; }
static const char *l_menu_value(int i) {
  static const char *const gen[3] = {"Si5351", "MS5351", "SWC5351"};
  if (i == LM_CHECK && dt_band >= 0) return dt_bands[dt_band].name;
  if (i == LM_CABLE) return l_coax[L_CFG_COAX % L_COAX_COUNT].name;
  if (i == LM_ANT) return l_ant_name[L_ANT_TYPE];
  if (i == LM_GEN) return gen[config._band_mode % 3];
  if (i == LM_ROT) return (L_CFG_FLAGS & L_FLAG_ROT_ALT) ? "turned" : "ports up";
  if (i == LM_JOG) return (L_CFG_FLAGS & L_FLAG_JOG_REV) ? "reversed" : "normal";
  if (i == LM_PWR) return (L_CFG_BAND & L_BAND_PWR_MENU) ? "menu" : "last band";
  if (i == LM_ITU) return dt_itu_name(dt_itu);
  if (i == LM_LINK) return VNA_MODE(VNA_MODE_CONNECTION) ? "serial port" : "USB";
  if (i == LM_DFU) return L.dfu_armed ? "press again" : "DFU mode";
  return NULL;
}
static const char *l_set_label(int i) { return l_menu[LM_GEN + i]; }
static const char *l_set_value(int i) { return l_menu_value(LM_GEN + i); }
static const char *l_cal_value(int i) {
  static const char *const span[L_CAL_PRESETS] = {"1.5-31 MHz", "45-475 MHz", "800-1000", "940-1120"};
  return span[i];
}
static const char *l_band_label(int i) { return dt_bands[l_row_band(i)].name; }
static const char *l_band_value(int i) { return dt_band_cal_slot(l_row_band(i)) >= 0 ? NULL : "NO CAL"; }
static const char *l_cal_label(int i) { return l_cal_ranges[i].name; }

// A frequency label under a chart, unless it would touch one already there (used:
// the x spans drawn so far). The labels are tried most useful first.
static void l_flabel(int x, int align, pixel_t c, int y, freq_t f, bool d3, int16_t (*used)[2], int *nu) {
  char b[12];
  plot_printf(b, sizeof b, d3 ? "%.3f" : "%.2f", ARG_F((float)f / 1e6f));
  int w = l_width_f(l_font(1, b), b);
  int x0 = align == 1 ? x - w / 2 : align == 2 ? x - w : x;
  if (x0 < 0) x0 = 0;
  if (x0 + w > L_W) x0 = L_W - w;
  for (int i = 0; i < *nu; i++) if (x0 < used[i][1] + 5 && x0 + w + 5 > used[i][0]) return;
  used[*nu][0] = x0; used[*nu][1] = x0 + w; (*nu)++;
  l_text(x0, y, 0, 1, c, C_BG, b);
}

// Under a chart whose bottom edge is at y: the band as a bar with ticks at its
// start, centre and end, those labelled in yellow, and the sweep's ends in grey.
// Two decimals (three for a band under 100 kHz wide: 30m, 60m). A label that
// would touch another is left out: when zoomed out the band is narrow and only its
// centre is labelled. Needs 24 px under the chart.
static void l_band_axis(int gx, int y, int gw) {
  if (frequency1 <= frequency0) return;
  float sc = (float)(gw - 2) / (float)(frequency1 - frequency0);
  int16_t used[5][2]; int nu = 0, ly = y + 12;
  bool d3 = false;
  if (dt_band >= 0) {
    freq_t f[3] = {dt_band_lo(dt_band), 0, dt_band_hi(dt_band)};
    f[1] = f[0] / 2 + f[2] / 2;
    d3 = f[2] - f[0] < 100000;
    if (f[0] < frequency1 && f[2] > frequency0) {            // none of the band in the sweep (a PC program's): no bar
      int x0 = gx + (int)((float)(f[0] > frequency0 ? f[0] - frequency0 : 0) * sc);
      int x1 = gx + (int)((float)((f[2] < frequency1 ? f[2] : frequency1) - frequency0) * sc);
      l_fill(x0, y + 4, x1 - x0 + 2, 2, C_ACCENT);
    }
    static const uint8_t order[3] = {1, 0, 2};               // centre first
    for (int k = 0; k < 3; k++) {
      freq_t fk = f[order[k]];
      if (fk < frequency0 || fk > frequency1) continue;
      int x = gx + (int)((float)(fk - frequency0) * sc);
      l_fill(x, y + 1, 2, 9, C_TEXT);
      l_flabel(x + 1, 1, C_ACCENT, ly, fk, d3, used, &nu);
    }
  }
  l_flabel(gx, 0, C_MUTED, ly, frequency0, false, used, &nu);
  l_flabel(gx + gw, 2, C_MUTED, ly, frequency1, false, used, &nu);
}

// SWR value colour: green to 1.5, yellow to 2, red above
static pixel_t l_swr_color(float swr) { return swr <= 1.5f ? C_GOOD : swr <= 2.0f ? C_ACCENT : C_BAD; }
// A label on the left and a value on the right, small font
static void l_row(int y, const char *label, const char *value, pixel_t vc) {
  int lw = l_text(8, y, 0, 1, C_MUTED, C_BG, label);
  l_textf(L_W - 8, y, 2, 1, vc, C_BG, L_W - 24 - lw, value);   // the value's field ends where the label does
}
// SWR curve across the sweep, 1:1 at the bottom to top:1 at the top, drawn as
// vertical spans. Each point's strip is cleared and its grid lines and marker
// redrawn just before its span goes in, so a new sweep replaces the old curve
// strip by strip instead of the whole graph blinking
static void l_curve(int gx, int gy, int gw, int gh, float top, const int16_t *grid, const pixel_t *gcol, int ng, int mark) {
  int n = sweep_points, py = -1;
  if (n < 2) return;
  // Point i's column is gx + i * (gw - 2) / (n - 1), stepped with a remainder
  // instead of divided (no divide instruction on the H's chip)
  // Rows where SWR is 2 and 1.5: shaded red above 2, yellow to 1.5, green below
  int y2 = gy + gh - 2 - (int)(1.0f / (top - 1.0f) * (gh - 3)), y15 = gy + gh - 2 - (int)(0.5f / (top - 1.0f) * (gh - 3));
  int span = gw - 2, den = n - 1, x = gx, xr = 0;
  for (int i = 0; i < n; i++) {
    int nx = x, nxr = xr + span;
    while (nxr >= den) { nxr -= den; nx++; }
    int xe = i + 1 < n ? nx : gx + gw;
    l_fill(x, gy, xe - x, y2 - gy, C_Z_BAD);
    l_fill(x, y2, xe - x, y15 - y2, C_Z_OK);
    l_fill(x, y15, xe - x, gy + gh - y15, C_Z_GOOD);
    for (int k = 0; k < ng; k++) l_fill(x, grid[k], xe - x, 1, gcol[k]);
    if (mark >= x && mark < xe) l_fill(mark, gy, 1, gh, C_TEXT);
    float v = dt_swr_point(i);
    if (!(v < top)) v = top;
    int y = gy + gh - 2 - (int)((v - 1.0f) / (top - 1.0f) * (gh - 3));
    int y0 = py < 0 ? y : (py < y ? py : y), y1 = py < 0 ? y : (py > y ? py : y);
    l_fill(x, y0, 2, y1 - y0 + 2, C_ACCENT);
    py = y;
    x = nx; xr = nxr;
  }
}

// Trim advice: how much to shorten or lengthen the antenna to move its SWR dip to
// the target. A wire cut for resonance is about K / f long, K = 71.5 m MHz for a
// quarter wave (a dipole leg, a vertical's radiator) and twice that for an EFHW's
// half-wave wire. So the change is K / f_dip - K / f_target: no length to type in,
// and an error in K only scales the small change. Plain percent when no type is set.
// How many half waves an EFHW's wire is on the band of 'target' (1 on its lowest band, 2
// on the next harmonic, ...), or 0 when that band is not a harmonic of it (30m or 17m
// on a 40m wire): the amount is not known there, only the percent.
static int l_efhw_n(int type, freq_t target) {
  if (target > 30000000) return 0;               // HF only: VHF/UHF would be dozens of half waves
  float r = (float)target / (float)l_efhw_f[type - 3];
  int n = (int)(r + 0.5f);
  float d = r - (float)n, tol = 0.04f * (float)n;
  if (tol < 0.15f) tol = 0.15f;                  // all of 80m on an EFHW cut for 3.65 MHz; not 30m or 60m
  return n >= 1 && d > -tol && d < tol ? n : 0;
}
// The change in length, in m, for a dip at f_dip and the wish for 'target'; > 0 is shorten.
// A quarter wave (a dipole leg, a radiator) is 71.5 / f MHz; an EFHW's wire is n half
// waves of 143 / f, so on a harmonic band the same percent is n times the length.
static float l_trim_m(int type, int hn, freq_t f_dip, freq_t target) {
  float k = type < 3 ? 71.5e6f : 143e6f * (float)hn;
  return k / (float)f_dip - k / (float)target;
}
// A length in the Cable Check units: cm (m from 1 m), or inches (ft from 3 ft)
static void l_fmt_len(char *b, int n, float m) {
  if (L_CFG_FLAGS & L_FLAG_METRES) {
    if (m >= 1.0f) plot_printf(b, n, "%.2f m", ARG_F(m));
    else plot_printf(b, n, m < 0.1f ? "%.1f cm" : "%.0f cm", ARG_F(m * 100.0f));
  } else {
    float in = m * 39.3701f;
    if (in >= 36.0f) plot_printf(b, n, "%.1f ft", ARG_F(in / 12.0f));
    else plot_printf(b, n, in < 10.0f ? "%.1f in" : "%.0f in", ARG_F(in));
  }
}
// The advice line (b) and the line under it (sb), and the advice's colour
static pixel_t l_advice(char *b, int n, char *sb, int sn, freq_t target, bool ok) {
  b[0] = sb[0] = 0;
  if (!l_cal_ok()) { plot_printf(b, n, "NOT CALIBRATED"); return C_WARN; }
  if (!ok) return C_MUTED;
  if (L.res.flags & 0x20) { plot_printf(b, n, "NO DIP"); plot_printf(sb, sn, "Dummy load, lossy coax or broadband."); return C_MUTED; }
  float ratio = (float)L.res.f_dip / (float)target;
  float pct = (ratio < 1.0f ? 1.0f - ratio : ratio - 1.0f) * 100.0f;
  // The dip past the low end of the sweep (flag 0x01): too long, even with TARGET at that end;
  // past the high end, too short; otherwise the dip below TARGET is too long.
  // A dip at (or within 2 points of) an end, with TARGET away from it: the real one may be past
  // it, so the amount is the least to change. Same advice line either way, so it stays put while
  // the lowest point moves between the edge and the next points.
  freq_t edge = 2 * getFrequencyStep();
  bool low = (L.res.flags & 0x01) || (!(L.res.flags & 0x02) && L.res.f_dip <= frequency0 + edge);
  bool shorten = (L.res.flags & 0x03) ? low : ratio < 1.0f;
  bool at_edge = (low || (L.res.flags & 0x02) || L.res.f_dip + edge >= frequency1) && low == shorten;
  if (pct < 0.3f && !at_edge) { plot_printf(b, n, "ON TARGET"); return C_GOOD; }
  const char *w = shorten ? "SHORTEN" : "LENGTHEN";
  int t = L_ANT_TYPE, hn = t >= 3 ? l_efhw_n(t, dt_band >= 0 ? dt_band_center(dt_band) : target) : 1;   // by band: the same all through it
  if (pct < 0.3f) plot_printf(b, n, "%s", w);   // (at an end) no amount yet
  else if (!t || !hn) {
    plot_printf(b, n, "%s %.1f%%", w, ARG_F(pct));
    if (t) plot_printf(sb, sn, "No length: this band is not a harmonic.");
  } else {
    float m = l_trim_m(t, hn, L.res.f_dip, target);
    char len[16];
    l_fmt_len(len, sizeof len, m < 0 ? -m : m);
    plot_printf(b, n, "%s %s", w, len);
    if (hn > 1) plot_printf(sb, sn, "%s, %d half waves, %.1f%%", l_ant_what[t], hn, ARG_F(pct));
    else plot_printf(sb, sn, "%s, %.1f%%", l_ant_what[t], ARG_F(pct));
  }
  if (at_edge) plot_printf(sb, sn, "or more: the dip is %s the sweep.", low ? "below" : "above");
  return C_ACCENT;
}

static void l_check_screen(void) {
  char b[32];
  freq_t target = dt_target_freq ? dt_target_freq : get_sweep_frequency(ST_CENTER);
  bool ok = L.have && (L.res.flags & 0x80) && !(L.res.flags & 0x40);
  uint8_t mode = !L.have ? 0 : !ok ? 1 : 2;          // the layout changes with these: draw it all
  if (mode != L.mode) l_live = false;
  L.mode = mode;
  l_title("ANTENNA CHECK", dt_band >= 0 ? dt_bands[dt_band].name : NULL);
  if (!l_live) l_fill(0, L_BAR_H, L_W, L_KEYS_Y - L_BAR_H, C_BG);
  float t_swr = 99, t_r = 0, t_x = 0;
  if (ok) dt_at_freq(target, &t_swr, &t_r, &t_x);
  // Big SWR at the target, verdict and stars beside it
  if (mode == 0) l_text(8, 34, 0, 2, C_MUTED, C_BG, "Measuring...");
  else if (mode == 1) {
    l_text(8, 26, 0, 4, C_BAD, C_BG, "No load");
    l_text(8, 70, 0, 1, C_MUTED, C_BG, "Check the coax and connector.");
  } else {
    if (t_swr < 10.0f) plot_printf(b, sizeof b, "%.2f", ARG_F(t_swr)); else strcpy(b, "HIGH");
    pixel_t c = l_swr_color(t_swr);
    l_textf(8, 26, 0, 5, c, C_BG, 166, b);
    l_textf(L_W - 8, 28, 2, 2, c, C_BG, 64, t_swr <= 1.5f ? "GOOD" : t_swr <= 2.0f ? "OK" : "HIGH");
    if (l_cal_ok() && !(L.res.flags & 0x20)) l_draw_stars(L_W - 74, 58, l_stars(t_swr));
    else l_fill(L_W - 74, 58, 70, 10, C_BG);
  }
  int y = 88;
  if (!l_live) l_hline(y - 4, C_LINE);
  if (ok) {
    plot_printf(b, sizeof b, "%.2f at %.3f", ARG_F(L.res.swr), ARG_F((float)L.res.f_dip / 1e6f));
    l_row(y, "BEST SWR", b, C_TEXT); y += 14;
    plot_printf(b, sizeof b, "%.1f %c j%.1f", ARG_F(t_r), t_x < 0 ? '-' : '+', ARG_F(t_x < 0 ? -t_x : t_x));
    l_row(y, "Z AT TARGET", b, C_TEXT); y += 14;
  } else y += 28;
  l_fmt_mhz(b, sizeof b, target);
  l_row(y, "TARGET (TAP TO TYPE)", b, C_ACCENT); y += 14;
  // MODE sits under TARGET; tap it or push the jog to step the band-plan segment
  { int lw = l_text(16, y, 0, 1, C_MUTED, C_BG, "MODE (TAP OR PUSH)");
    l_textf(L_W - 8, y, 2, 1, C_ACCENT, C_BG, L_W - 32 - lw, dt_band >= 0 ? dt_mode_name(dt_mode) : "-"); }
  y += 16;
  // Trim advice (with a length when an antenna type is set)
  { char sb[48];
    pixel_t ac = l_advice(b, sizeof b, sb, sizeof sb, target, ok);
    l_textf(8, y, 0, 2, ac, C_BG, L_W - 16, b);
    l_textf(8, y + 24, 0, 1, C_MUTED, C_BG, L_W - 16, sb); }
  // SWR across the band, 1:1 to 3:1, with the target marked
  int gx = 20, gy = 188, gw = L_W - 28, gh = 62;          // 24 px under it for the band axis
  const int16_t grid[2] = {(int16_t)(gy + gh - 1), (int16_t)(gy + gh / 2)};   // 1:1, 2:1
  const pixel_t gcol[2] = {C_LINE, C_LINE};
  if (!l_live) {
    l_text(8, gy, 0, 1, C_MUTED, C_BG, "3");
    l_text(8, gy + gh / 2 - 5, 0, 1, C_MUTED, C_BG, "2");
    l_band_axis(gx, gy + gh, gw);
  }
  if (L.have && sweep_points > 1) {
    int mark = -1;
    if (target >= frequency0 && target <= frequency1 && frequency1 > frequency0)
      mark = gx + (int)((float)(target - frequency0) / (float)(frequency1 - frequency0) * (gw - 2));
    l_curve(gx, gy, gw, gh, 3.0f, grid, gcol, 2, mark);
  } else for (int k = 0; k < 2; k++) l_fill(gx, grid[k], gw, 1, gcol[k]);
  l_keys("MENU", "BAND-", "BAND+", l_cal_ok() ? "BANDS" : "CAL");
}

static void l_tune_screen(void) {
  char b[32];
  l_title("TUNE MODE", NULL);
  if (!l_live) l_fill(0, L_BAR_H, L_W, L_KEYS_Y - L_BAR_H, C_BG);
  if (L.tune_swr > 0 && L.tune_swr < 10.0f) {
    plot_printf(b, sizeof b, "%.2f", ARG_F(L.tune_swr));
    l_textf(8, 26, 0, 5, l_cal_ok() ? l_swr_color(L.tune_swr) : C_MUTED, C_BG, 166, b);
  } else l_textf(8, 26, 0, 5, C_BAD, C_BG, 166, "HIGH");
  b[0] = 0;
  if (L.tune_best > 0) plot_printf(b, sizeof b, "best %.2f", ARG_F(L.tune_best));
  l_textf(L_W - 8, 32, 2, 1, C_MUTED, C_BG, 70, b);
  l_textf(L_W - 8, 48, 2, 1, C_WARN, C_BG, 70, l_cal_ok() ? "" : "NO CAL");   // no calibration at this frequency
  int y = 88;
  if (!l_live) l_hline(y - 4, C_LINE);
  l_text(8, y, 0, 1, C_MUTED, C_BG, "FREQUENCY (TAP TO TYPE)");
  l_fmt_mhz(b, sizeof b, L.tune_f);
  l_textf(8, y + 14, 0, 2, C_ACCENT, C_BG, L_W - 16, b); y += 44;
  plot_printf(b, sizeof b, "%u kHz", (unsigned)(l_tune_steps[L.tune_step] / 1000));
  l_row(y, "STEP", b, C_TEXT); y += 14;
  plot_printf(b, sizeof b, "%.1f %c j%.1f", ARG_F(L.tune_r), L.tune_x < 0 ? '-' : '+', ARG_F(L.tune_x < 0 ? -L.tune_x : L.tune_x));
  l_row(y, "IMPEDANCE", b, C_TEXT);
  // Meter: 1 to 3, green to 1.5, yellow to 2
  int mx = 8, my = 200, mw = L_W - 16, mh = 24;
  float v = L.tune_swr > 0 ? L.tune_swr : 3.0f;
  if (!(v < 3.0f)) v = 3.0f;
  int w = (int)((v - 1.0f) / 2.0f * mw);
  if (w < 2) w = 2;
  if (w > mw) w = mw;
  l_fill(mx, my - 3, mw, 3, C_BG); l_fill(mx, my + mh, mw, 3, C_BG);   // old best marker ends
  l_fill(mx, my, w, mh, l_cal_ok() ? l_swr_color(v) : C_MUTED);       // bar, then the rest: no clear first
  if (w < mw) l_fill(mx + w, my, mw - w, mh, C_KEY);
  if (L.tune_best > 0 && L.tune_best < 3.0f) l_fill(mx + (int)((L.tune_best - 1.0f) / 2.0f * mw), my - 3, 2, mh + 6, C_TEXT);
  l_text(mx, my + mh + 4, 0, 1, C_MUTED, C_BG, "1"); l_text(mx + mw / 4, my + mh + 4, 1, 1, C_MUTED, C_BG, "1.5");
  l_text(mx + mw / 2, my + mh + 4, 1, 1, C_MUTED, C_BG, "2"); l_text(mx + mw, my + mh + 4, 2, 1, C_MUTED, C_BG, "3+");
  l_keys_plain("MENU", "STEP", "-", "+");
}

#define L_CHART_X 22
#define L_CHART_W (L_W - L_CHART_X - 8)
static void l_chart_screen(void) {
  char b[40];
  l_title("SWR CHART", dt_band >= 0 ? dt_bands[dt_band].name : NULL);
  int gx = L_CHART_X, gy = 50, gw = L_CHART_W, gh = 186, n = sweep_points;
  int16_t grid[4]; pixel_t gcol[4];
  for (int k = 1; k <= 4; k++) {                               // 1 to 4 : 1
    grid[k - 1] = gy + gh - 1 - (k - 1) * (gh - 1) / 3;
    gcol[k - 1] = k == 2 ? C_MUTED : C_LINE;
  }
  if (!l_live) {
    l_fill(0, L_BAR_H, L_W, L_KEYS_Y - L_BAR_H, C_BG);
    for (int k = 0; k < 4; k++) {
      plot_printf(b, sizeof b, "%d", k + 1);
      l_text(gx - 6, grid[k] - 5, 2, 1, C_MUTED, C_BG, b);
    }
    l_band_axis(gx, gy + gh, gw);
  }
  if (L.marker < 0) L.marker = 0;
  if (L.marker >= n) L.marker = n - 1;
  if (L.have && n > 1) {
    // Where the dip is: its frequency, or that it is past an end of this sweep
    bool vok = (L.res.flags & 0x80) && !(L.res.flags & 0x60);
    if (!vok) b[0] = 0;
    else if (L.res.flags & 0x03) plot_printf(b, sizeof b, "dip %s", (L.res.flags & 0x01) ? "below" : "above");
    else plot_printf(b, sizeof b, "dip %.3f", ARG_F((float)L.res.f_dip / 1e6f));
    l_textf(gx + gw / 2, gy + gh + 25, 1, 1, C_TEXT, C_BG, 110, b);
    l_curve(gx, gy, gw, gh, 4.0f, grid, gcol, 4, gx + L.marker * (gw - 2) / (n - 1));
    float v = dt_swr_point(L.marker);
    plot_printf(b, sizeof b, "%.3f MHz", ARG_F((float)getFrequency(L.marker) / 1e6f));
    l_textf(8, L_BAR_H + 6, 0, 1, C_TEXT, C_BG, 100, b);
    if (v < 10.0f) plot_printf(b, sizeof b, "SWR %.2f", ARG_F(v)); else strcpy(b, "SWR HIGH");
    l_textf(L_W - 8, L_BAR_H + 4, 2, 2, v < 10.0f ? l_swr_color(v) : C_BAD, C_BG, 120, b);
  } else for (int k = 0; k < 4; k++) l_fill(gx, grid[k], gw, 1, gcol[k]);
  l_keys("MENU", "BAND-", "BAND+", l_zoom_key[L.zoom]);
}

#ifdef DT_LITE_SMITH
// One point of a circle outline, drawn only where it falls inside the chart
#define L_SM_CX (L_W / 2)
#define L_SM_CY 166
#define L_SM_R  100
static int16_t l_sm_box[4];                       // grid dots are drawn only inside this box (x0, y0, x1, y1)
static void l_sm_dot(int x, int y, pixel_t c) {
  int dx = x - L_SM_CX, dy = y - L_SM_CY;
  if (x < l_sm_box[0] || x > l_sm_box[2] || y < l_sm_box[1] || y > l_sm_box[3]) return;
  if (dx * dx + dy * dy <= L_SM_R * L_SM_R + L_SM_R) l_fill(x, y, 1, 1, c);
}
static void l_sm_grow(int x, int y) {              // widen the box to hold a wiped spot (with its edges)
  if (x - 3 < l_sm_box[0]) l_sm_box[0] = x - 3;
  if (y - 3 < l_sm_box[1]) l_sm_box[1] = y - 3;
  if (x + 4 > l_sm_box[2]) l_sm_box[2] = x + 4;
  if (y + 4 > l_sm_box[3]) l_sm_box[3] = y + 4;
}
static void l_sm_circle(int cx, int cy, int r, pixel_t c) {
  for (int x = r, y = 0, e = 1 - r; x >= y; y++) {
    l_sm_dot(cx + x, cy + y, c); l_sm_dot(cx - x, cy + y, c); l_sm_dot(cx + x, cy - y, c); l_sm_dot(cx - x, cy - y, c);
    l_sm_dot(cx + y, cy + x, c); l_sm_dot(cx - y, cy + x, c); l_sm_dot(cx + y, cy - x, c); l_sm_dot(cx - y, cy - x, c);
    if (e < 0) e += 2 * y + 3; else { e += 2 * (y - x) + 5; x--; }
  }
}
// Where a reflection lands on the chart (kept inside the rim)
static void l_sm_xy(int i, int *x, int *y) {
  float re = measured[0][i][0], im = measured[0][i][1], m2 = re * re + im * im;
  if (m2 > 1.0f) { float k = 1.0f / vna_sqrtf(m2); re *= k; im *= k; }
  *x = L_SM_CX + (int)(re * (L_SM_R - 1)); *y = L_SM_CY - (int)(im * (L_SM_R - 1));
}
// The trace now on screen (offsets from the chart's corner). A new sweep wipes only the
// segments that moved, repairs the grid just there and redraws: clearing the chart every
// sweep flickered on the device, and so did redrawing a trace that only shook with noise,
// so a point stays where it is drawn until the reading moves it more than two pixels.
static uint8_t l_sm_old[SWEEP_POINTS_MAX][2];
static uint8_t l_sm_oldn, l_sm_oldm;
static freq_t l_sm_f0, l_sm_f1;
#define L_SM_X0 (L_SM_CX - L_SM_R)
#define L_SM_Y0 (L_SM_CY - L_SM_R)
static void l_sm_seg(const uint8_t *p, const uint8_t *q, pixel_t c) {       // two pixels thick
  int x0 = L_SM_X0 + p[0], y0 = L_SM_Y0 + p[1], dx = q[0] - p[0], dy = q[1] - p[1];
  int ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy, st = ax > ay ? ax : ay;
  for (int k = 0; k <= st; k++) l_fill(x0 + (st ? dx * k / st : 0), y0 + (st ? dy * k / st : 0), 2, 2, c);
}
static void l_smith_screen(void) {
  char b[40];
  int n = sweep_points;
  bool redraw = !l_live;
  l_title("SMITH CHART", dt_band >= 0 ? dt_bands[dt_band].name : NULL);
  if (L.marker < 0) L.marker = 0;
  if (L.marker >= n) L.marker = n - 1;
  if (!L.have || n < 2) n = 0;
  if (l_sm_f0 != frequency0 || l_sm_f1 != frequency1) { l_sm_oldn = 0; l_sm_f0 = frequency0; l_sm_f1 = frequency1; }
  if (!l_live) {                                    // a full redraw: everything, and nothing to wipe
    l_fill(0, L_BAR_H, L_W, L_KEYS_Y - L_BAR_H, C_BG);
    l_sm_box[0] = 0; l_sm_box[1] = 0; l_sm_box[2] = L_W; l_sm_box[3] = L_H;
  } else { l_sm_box[0] = L_W; l_sm_box[1] = L_H; l_sm_box[2] = -1; l_sm_box[3] = -1; }
  // Wipe the parts of the old trace that moved, and remember the new one
  uint8_t om[2] = {0, 0}, os[2] = {0, 0}, prev[2] = {0, 0}, cur[2];
  bool had = l_sm_oldn > 0, pmoved = false;
  if (had) { om[0] = l_sm_old[l_sm_oldm][0]; om[1] = l_sm_old[l_sm_oldm][1]; os[0] = l_sm_old[0][0]; os[1] = l_sm_old[0][1]; }
  for (int i = 0; i < n || i < l_sm_oldn; i++) {
    bool ho = i < l_sm_oldn, moved = true;
    cur[0] = ho ? l_sm_old[i][0] : 0; cur[1] = ho ? l_sm_old[i][1] : 0;
    if (i < n) {
      int x, y;
      l_sm_xy(i, &x, &y);
      x -= L_SM_X0; y -= L_SM_Y0;
      int ex = x - cur[0], ey = y - cur[1];
      moved = !ho || ex > 2 || ex < -2 || ey > 2 || ey < -2;
      if (moved) { l_sm_old[i][0] = x; l_sm_old[i][1] = y; }
    }
    if (ho && i > 0 && (moved || pmoved)) {
      if (l_live) {
        l_sm_seg(prev, cur, C_BG);
        l_sm_grow(L_SM_X0 + prev[0], L_SM_Y0 + prev[1]); l_sm_grow(L_SM_X0 + cur[0], L_SM_Y0 + cur[1]);
      }
      redraw = true;
    }
    if (!ho && i < n) redraw = true;
    prev[0] = cur[0]; prev[1] = cur[1]; pmoved = moved;
  }
  if (had && l_live && (n == 0 || l_sm_oldm != L.marker || om[0] != l_sm_old[L.marker][0] || om[1] != l_sm_old[L.marker][1])) {
    l_fill(L_SM_X0 + om[0] - 2, L_SM_Y0 + om[1] - 2, 5, 5, C_BG); l_sm_grow(L_SM_X0 + om[0], L_SM_Y0 + om[1]); redraw = true;
  }
  if (had && l_live && (n == 0 || os[0] != l_sm_old[0][0] || os[1] != l_sm_old[0][1])) {
    l_fill(L_SM_X0 + os[0] - 1, L_SM_Y0 + os[1] - 1, 3, 3, C_BG); l_sm_grow(L_SM_X0 + os[0], L_SM_Y0 + os[1]); redraw = true;
  }
  l_sm_oldn = n; l_sm_oldm = L.marker;
  if (redraw) {
    // Grid: the rim, the 50 ohm circle, the X = +-50 arcs, the resistance axis, and SWR 2:1
    l_sm_circle(L_SM_CX, L_SM_CY, L_SM_R, C_MUTED);
    l_sm_circle(L_SM_CX + L_SM_R / 2, L_SM_CY, L_SM_R / 2, C_LINE);
    l_sm_circle(L_SM_CX + L_SM_R, L_SM_CY - L_SM_R, L_SM_R, C_LINE);
    l_sm_circle(L_SM_CX + L_SM_R, L_SM_CY + L_SM_R, L_SM_R, C_LINE);
    l_sm_circle(L_SM_CX, L_SM_CY, L_SM_R / 3, C_GOOD);
    if (L_SM_CY >= l_sm_box[1] && L_SM_CY <= l_sm_box[3]) {
      int x0 = L_SM_CX - L_SM_R, x1 = L_SM_CX + L_SM_R;
      if (x0 < l_sm_box[0]) x0 = l_sm_box[0];
      if (x1 > l_sm_box[2] + 1) x1 = l_sm_box[2] + 1;
      if (x1 > x0) l_fill(x0, L_SM_CY, x1 - x0, 1, C_LINE);
    }
  }
  if (n) {
    if (redraw) for (int i = 1; i < n; i++) l_sm_seg(l_sm_old[i - 1], l_sm_old[i], C_ACCENT);
    l_fill(L_SM_X0 + l_sm_old[0][0] - 1, L_SM_Y0 + l_sm_old[0][1] - 1, 3, 3, C_MUTED);               // where the sweep starts
    l_fill(L_SM_X0 + l_sm_old[L.marker][0] - 2, L_SM_Y0 + l_sm_old[L.marker][1] - 2, 5, 5, C_TEXT);  // the marker
    float re = measured[0][L.marker][0], im = measured[0][L.marker][1];
    float d = (1.0f - re) * (1.0f - re) + im * im, v = dt_swr_point(L.marker);
    plot_printf(b, sizeof b, "%.3f MHz", ARG_F((float)getFrequency(L.marker) / 1e6f));
    l_textf(8, L_BAR_H + 6, 0, 1, C_TEXT, C_BG, 100, b);
    if (v < 10.0f) plot_printf(b, sizeof b, "SWR %.2f", ARG_F(v)); else strcpy(b, "SWR HIGH");
    l_textf(L_W - 8, L_BAR_H + 4, 2, 2, v < 10.0f ? l_swr_color(v) : C_BAD, C_BG, 120, b);
    if (d > 1e-6f) {
      float r = 50.0f * (1.0f - re * re - im * im) / d, x = 100.0f * im / d;
      plot_printf(b, sizeof b, "%.1f %c j%.1f ohm", ARG_F(r), x < 0 ? '-' : '+', ARG_F(x < 0 ? -x : x));
      l_textf(8, L_BAR_H + 26, 0, 1, C_TEXT, C_BG, 140, b);
      l_textf(L_W - 8, L_BAR_H + 26, 2, 1, C_MUTED, C_BG, 80, x < 0 ? "capacitive" : "inductive");
    } else {                                                                 // a perfect open: no impedance to show
      l_textf(8, L_BAR_H + 26, 0, 1, C_TEXT, C_BG, 140, "");
      l_textf(L_W - 8, L_BAR_H + 26, 2, 1, C_MUTED, C_BG, 80, "");
    }
  } else if (l_live) l_fill(0, L_BAR_H, L_W, 44, C_BG);
  l_keys("MENU", "BAND-", "BAND+", "BANDS");
}
#endif

static void l_hf_screen(void) {
  char b[24];
  l_title("HF OVERVIEW", NULL);
  if (!l_live) l_fill(0, L_BAR_H, L_W, L_KEYS_Y - L_BAR_H, C_BG);
  if (!L.hf_ok) {
    l_text(8, 30, 0, 2, C_WARN, C_BG, "No HF calibration");
    l_text(8, 58, 0, 1, C_MUTED, C_BG, "Calibrate HF ALL first.");
    l_keys("MENU", NULL, NULL, "CAL");
    return;
  }
  // SWR 1 to 4 over 1.5-31 MHz, the same chart geometry as SWR Chart (taps too)
  int gx = L_CHART_X, gy = 50, gw = L_CHART_W, gh = 120, n = sweep_points;
  int16_t grid[4]; pixel_t gcol[4];
  for (int k = 1; k <= 4; k++) {
    grid[k - 1] = gy + gh - 1 - (k - 1) * (gh - 1) / 3;
    gcol[k - 1] = k == 2 ? C_MUTED : C_LINE;
  }
  if (!l_live) {
    for (int k = 0; k < 4; k++) {
      plot_printf(b, sizeof b, "%d", k + 1);
      l_text(gx - 6, grid[k] - 5, 2, 1, C_MUTED, C_BG, b);
    }
    // The HF bands as marks under the chart
    for (int k = 0; k < L_HF_BANDS; k++) {
      int x0 = gx + (int)((float)(dt_band_lo(l_row_band(k)) - L_HF_LO) / (L_HF_HI - L_HF_LO) * (gw - 2));
      int x1 = gx + (int)((float)(dt_band_hi(l_row_band(k)) - L_HF_LO) / (L_HF_HI - L_HF_LO) * (gw - 2));
      l_fill(x0, gy + gh + 3, x1 - x0 + 2, 5, C_ACCENT);
    }
    l_text(gx, gy + gh + 10, 0, 1, C_MUTED, C_BG, "1.5");
    l_text(gx + gw, gy + gh + 10, 2, 1, C_MUTED, C_BG, "31 MHz");
  }
  if (L.marker < 0) L.marker = 0;
  if (L.marker >= n) L.marker = n - 1;
  if (!L.have || n < 2) { for (int k = 0; k < 4; k++) l_fill(gx, grid[k], gw, 1, gcol[k]); l_keys("MENU", NULL, NULL, "CHECK"); return; }
  l_curve(gx, gy, gw, gh, 4.0f, grid, gcol, 4, gx + L.marker * (gw - 2) / (n - 1));
  float v = dt_swr_point(L.marker);
  plot_printf(b, sizeof b, "%.3f MHz", ARG_F((float)getFrequency(L.marker) / 1e6f));
  l_textf(8, L_BAR_H + 6, 0, 1, C_TEXT, C_BG, 100, b);
  if (v < 10.0f) plot_printf(b, sizeof b, "SWR %.2f", ARG_F(v)); else strcpy(b, "SWR HIGH");
  l_textf(L_W - 8, L_BAR_H + 4, 2, 2, v < 10.0f ? l_swr_color(v) : C_BAD, C_BG, 120, b);
  // Best SWR in each band, in two columns
  for (int k = 0; k < L_HF_BANDS; k++) {
    int x = k < 6 ? 8 : 124, y = 197 + (k % 6) * 14, bd = l_row_band(k);
    float s = l_hf_best(bd);
    l_text(x, y, 0, 1, C_MUTED, C_BG, dt_bands[bd].name);   // every time: the first full redraw has no sweep yet
    if (s < 10.0f) plot_printf(b, sizeof b, "%.1f", ARG_F(s)); else strcpy(b, "HIGH");
    l_textf(x + 104, y, 2, 1, s < 10.0f ? l_swr_color(s) : C_BAD, C_BG, 50, b);
  }
  l_keys("MENU", NULL, NULL, "CHECK");
}

static void l_cable_screen(void) {
  char b[32];
  l_title("CABLE CHECK", NULL);
  l_fill(0, L_BAR_H, L_W, L_KEYS_Y - L_BAR_H, C_BG);
  int ci = L_CFG_COAX % L_COAX_COUNT;
  bool feet = !(L_CFG_FLAGS & L_FLAG_METRES);
  if (!L.cab_done) {
    l_lines(8, 30, 2, C_TEXT, 26, "Far end open,\nthen MEASURE");
  } else if (!(L.cab.flags & DT_CABLE_VALID) || (L.cab.flags & DT_CABLE_ALIAS)) {
    l_text(8, 30, 0, 2, C_WARN, C_BG, (L.cab.flags & DT_CABLE_ALIAS) ? "Too long" : "No reading");
    l_text(8, 58, 0, 1, C_MUTED, C_BG, (L.cab.flags & DT_CABLE_ALIAS) ? "Too long to measure." : "Calibrate the HF range first.");
  } else if (L.cab.flags & DT_CABLE_LOADED) {
    l_text(8, 30, 0, 2, C_WARN, C_BG, "Far end loaded");
    l_lines(8, 58, 1, C_MUTED, 12, "Take the antenna or load off.\nA very long or lossy cable\nreads this way too.");
  } else {
    float len = 299792458.0f * l_coax[ci].vf * L.cab.delay / 2;
    plot_printf(b, sizeof b, feet ? "%.1f" : "%.2f", ARG_F(feet ? len * 3.28084f : len));
    int w = l_text(8, 26, 0, 5, C_TEXT, C_BG, b);
    l_text(14 + w, 56, 0, 2, C_TEXT, C_BG, feet ? "ft" : "m");
    bool sh = L.cab.flags & DT_CABLE_SHORT;
    l_text(8, 86, 0, 2, sh ? C_WARN : C_GOOD, C_BG, sh ? "SHORT" : "OPEN END");
    if (sh) {
      l_lines(8, 112, 1, C_MUTED, 12, "Should it be open? Then there's\na short at this distance.");
    }
  }
  int y = 150;
  l_hline(y - 6, C_LINE);
  plot_printf(b, sizeof b, "%s  VF %.2f", l_coax[ci].name, ARG_F(l_coax[ci].vf));
  l_row(y, "COAX (jog)", b, C_ACCENT);
  l_text(8, y + 18, 0, 1, C_MUTED, C_BG, "Length uses the coax's VF.");
  l_keys("MENU", "COAX", feet ? "M" : "FT", "MEASURE");
}

static void l_stub_len(char *b, int n, float m) {
  if (L_CFG_FLAGS & L_FLAG_METRES) plot_printf(b, n, m < 1 ? "%.1f cm" : "%.2f m", ARG_F(m < 1 ? m * 100 : m));
  else { float in = m * 39.3701f; plot_printf(b, n, in < 36 ? "%.1f in" : "%.2f ft", ARG_F(in < 36 ? in : in / 12)); }
}

static void l_stub_screen(void) {
  static const char *const head[] = {"Finding...", "No calibration", "No stub", "Far end loaded", "Too long"};
  static const char *const help[] = {
    "Looking for the stub on PORT 1.", "No calibration covers the target.\nCalibrate HF ALL or VHF/UHF.",
    "Connect the stub to PORT 1 (CH0).", "The far end must be open or\nshorted, with nothing else on it.",
    "Too long to measure, or not a stub."
  };
  char b[40];
  const __typeof__(l_coax[0]) *cx = &l_coax[L_CFG_COAX % L_COAX_COUNT];
  bool ok = L.st_state >= ST_FAR;
  if (L.mode != L.st_state) l_live = false;       // the layout changes with the state: draw it all
  L.mode = L.st_state;
  l_title("STUB TUNER", cx->name);
  if (!l_live) l_fill(0, L_BAR_H, L_W, L_KEYS_Y - L_BAR_H, C_BG);
  const char *wave[2] = {"1/4 WAVE", "1/2 WAVE"};
  float t = L.st_target * 1e-6f, e = L.st_f / t - 1.0f, ae = e < 0 ? -e : e;
  bool done = L.st_state == ST_OK && ae <= L_STUB_ON_TARGET;
  if (ok) {
    plot_printf(b, sizeof b, L.st_f < 100 ? "%.3f" : "%.2f", ARG_F(L.st_f));
    l_textf(L_W / 2, 26, 1, 5, done ? C_GOOD : C_TEXT, C_BG, L_W - 8, b);
    l_text(8, 88, 0, 2, C_ACCENT, C_BG, wave[L.st_half]);
    l_text(L_W - 8, 88, 2, 2, C_TEXT, C_BG, L.st_short ? "SHORTED" : "OPEN");
  } else {
    l_text(8, 30, 0, 2, L.st_state == ST_FIND ? C_TEXT : C_WARN, C_BG, head[L.st_state]);
    l_lines(8, 58, 1, C_MUTED, 12, help[L.st_state]);
    l_text(8, 88, 0, 2, C_ACCENT, C_BG, wave[L.st_half]);
  }
  l_hline(116, C_LINE);
  plot_printf(b, sizeof b, "%.3f MHz", ARG_F(t));
  l_row(124, "TARGET (TAP TO TYPE)", b, C_ACCENT);
  plot_printf(b, sizeof b, "%s  VF %.2f", cx->name, ARG_F(cx->vf));
  l_row(140, "COAX (jog)", b, C_ACCENT);
  if (ok) {
    plot_printf(b, sizeof b, "%s%.3f MHz", e < 0 ? "-" : "+", ARG_F(ae * t));
    l_row(156, "OFF BY", b, C_TEXT);
    plot_printf(b, sizeof b, "%.3f MHz", ARG_F(L.st_half ? L.st_f / 2 : L.st_f * 2));
    l_row(172, L.st_half ? "1/4 WAVE (calc)" : "1/2 WAVE (calc)", b, C_MUTED);
    l_hline(192, C_LINE);
    // The length for a frequency is c VF / 4f, twice that for a 1/2 wave
    float m = 299.792458f * cx->vf / (L.st_half ? 2 : 4) * (1.0f / L.st_f - 1.0f / t);
    bool part = m > 0 && ae > L_STUB_NEAR;
    if (done) strcpy(b, "ON TARGET");
    else {
      char v[16];
      l_stub_len(v, sizeof v, m < 0 ? -m : part ? m * L_STUB_SAFE : m);
      plot_printf(b, sizeof b, m < 0 ? "SHORT BY %s" : "CUT %s", v);
    }
    l_textf(8, 204, 0, 3, done ? C_GOOD : m < 0 ? C_BAD : C_ACCENT, C_BG, L_W - 16, b);
    l_textf(8, 236, 0, 1, C_MUTED, C_BG, L_W - 16, done ? "Within 0.5% of the target." : m < 0 ? "Too short for this target." :
            part ? "80% of the full cut: then measure again." : "The full cut. Measure again after it.");
    l_textf(8, 252, 0, 1, C_WARN, C_BG, L_W - 16, L.st_state == ST_FAR ? "Outside the calibration: estimate only." : "");
    // What the finished stub does across a line: a short there blocks, an open passes.
    // A 1/4 wave turns its far end over, a 1/2 wave doesn't.
    bool blocks = L.st_half == L.st_short;
    plot_printf(b, sizeof b, "%s %.3f, %s %.3f", blocks ? "BLOCKS" : "PASSES", ARG_F(t), blocks ? "PASSES" : "BLOCKS", ARG_F(L.st_half ? t / 2 : t * 2));
    l_textf(8, 265, 0, 1, C_TEXT, C_BG, L_W - 16, b);
  }
  l_keys("MENU", "1/4-1/2", "TARGET", "COAX");
}

static pixel_t l_choke_color(int db) { return db >= L_CHOKE_GOOD ? C_GOOD : db >= L_CHOKE_OK ? C_ACCENT : C_BAD; }
static void l_choke_screen(void) {
  char b[24];
  l_title("CHOKE TEST", NULL);
  if (!l_live) l_fill(0, L_BAR_H, L_W, L_KEYS_Y - L_BAR_H, C_BG);
  if (L.ch_state != CH_RUN) {
    bool bad = L.ch_state == CH_BADREF;
    l_text(8, 30, 0, 2, bad ? C_WARN : C_TEXT, C_BG, bad ? "Leads not joined" : "Join the leads");
    l_lines(8, 62, 1, C_MUTED, 16, "Clip the PORT 1 and PORT 2 centers\ntogether, and their grounds together.\nLeave the choke out. Press MEASURE.\n \nThen put the choke between the two\ncenters. At each end of the choke, join\nits coax center and shield.");
    l_keys("MENU", NULL, NULL, "MEASURE");
    return;
  }
  int worst = 0;
  float wr = 0;
  bool open = vna_log10f_x_10(L.ch_now[0] / L.ch_ref[0]) < -L_CHOKE_OPEN;   // no choke there: don't show it as a good one
  for (int k = 0; k < L_HF_BANDS; k++) {
    float r = L.ch_now[k] / L.ch_ref[k];         // power, 1 = nothing blocked
    if (r > wr) { wr = r; worst = k; }
    int db = r < 1 ? (int)(0.5f - vna_log10f_x_10(r)) : 0, y = 70 + k * 17;
    int w = (db > 40 ? 40 : db) * 7 / 2;         // 3.5 pixels a dB, full at 40
    l_text(8, y + 2, 0, 1, C_TEXT, C_BG, dt_bands[l_row_band(k)].name);
    l_fill(44, y, w, 13, open ? C_MUTED : l_choke_color(db));
    l_fill(44 + w, y, 140 - w, 13, C_BG);
    l_fill(44 + L_CHOKE_GOOD * 7 / 2, y, 1, 13, C_TEXT);
    plot_printf(b, sizeof b, "%d dB", db);
    l_textf(L_W - 8, y + 2, 2, 1, C_TEXT, C_BG, 44, b);
  }
  int db = wr < 1 ? (int)(0.5f - vna_log10f_x_10(wr)) : 0;
  plot_printf(b, sizeof b, open ? "OPEN?" : "%d dB", db);
  l_textf(8, 28, 0, 4, open ? C_WARN : l_choke_color(db), C_BG, 116, b);
  plot_printf(b, sizeof b, "WORST: %s", dt_bands[l_row_band(worst)].name);
  l_textf(L_W - 8, 28, 2, 1, C_TEXT, C_BG, 112, b);
  // A choke in a 50 ohm system passes 100 / (100 + Z), taking Z as resistance
  plot_printf(b, sizeof b, "about %.1fk ohm", ARG_F(wr < 1 ? 0.1f / vna_sqrtf(wr) - 0.1f : 0));
  l_textf(L_W - 8, 46, 2, 1, C_MUTED, C_BG, 112, b);
  l_hline(65, C_LINE);
  const char *t = L.ch_hold ? "HOLDING" : wr > 0.5f ? "Put the choke between the leads." :
                  open ? "Is the choke connected?" : "Line: 30 dB, a good choke.";
  l_textf(8, 264, 0, 1, L.ch_hold || t[0] != 'L' ? C_WARN : C_MUTED, C_BG, L_W - 16, t);
  l_keys("MENU", "NEW REF", NULL, L.ch_hold ? "RUN" : "HOLD");
}

static void l_coax_screen(void) {
  char b[40];
  bool feet = !(L_CFG_FLAGS & L_FLAG_METRES);
  const char *u = feet ? "ft" : "m";
  l_title("COAX TEST", NULL);
  if (!l_live || L.cx_step) l_fill(0, L_BAR_H, L_W, L_KEYS_Y - L_BAR_H, C_BG);
  else l_fill(0, 44, L_W, 62, C_BG);            // a jog step: only the length
  if (L.cx_step == 0) {
    l_text(8, 28, 0, 1, C_MUTED, C_BG, "Real length of the cable (optional)");
    if (L.cx_len10) {
      plot_printf(b, sizeof b, "%d.%d", L.cx_len10 / 10, L.cx_len10 % 10);
      int w = l_text(8, 50, 0, 5, C_TEXT, C_BG, b);
      l_text(14 + w, 80, 0, 2, C_TEXT, C_BG, u);
    } else l_text(8, 66, 0, 2, C_MUTED, C_BG, "Not given");
    int st = l_cx_steps[L.cx_lstep];
    if (st < 10) plot_printf(b, sizeof b, "0.1 %s", u);
    else plot_printf(b, sizeof b, "%d %s", st / 10, u);
    l_row(116, "STEP (TAP TO CHANGE)", b, C_ACCENT);
    l_lines(8, 144, 1, C_TEXT, 14, "Enter the length you measured and\nCoax Test works out its velocity\nfactor (VF). Leave it at 0 to skip:\nthe impedance (Z0) needs no length.");
    l_keys("MENU", "-", "+", "NEXT");
    return;
  }
  if (L.cx_step == 1 || L.cx_step == 2) {
    plot_printf(b, sizeof b, "Step %d of 2", L.cx_step);
    l_text(8, 28, 0, 1, C_MUTED, C_BG, b);
    l_text(8, 48, 0, 1, C_TEXT, C_BG, L.cx_step == 1 ? "Cable on PORT 1 (CH0), far end" : "Now put a SHORT on the far end");
    l_text(8, 70, 0, 4, C_ACCENT, C_BG, L.cx_step == 1 ? "OPEN" : "SHORTED");
    l_text(8, 104, 0, 1, C_MUTED, C_BG, L.cx_step == 1 ? "Nothing on the far end." : "A shorting plug, or the centre");
    if (L.cx_step == 2) l_text(8, 118, 0, 1, C_MUTED, C_BG, "pin tied to the shield.");
    if (L.cx_err) {
      const char *m1 = L.cx_err == L_CX_NOCAL ? "No reading: calibrate HF ALL" : L.cx_err == L_CX_LOADED ? "Far end loaded: take the" :
                       L.cx_err == L_CX_LONG ? "Too long to measure." : L.cx_err == L_CX_SHORTED ? "The far end reads as a short." : "The far end doesn't read as";
      const char *m2 = L.cx_err == L_CX_NOCAL ? "(and VHF/UHF for short cables)." : L.cx_err == L_CX_LOADED ? "antenna or load off." :
                       L.cx_err == L_CX_LONG ? "" : L.cx_err == L_CX_SHORTED ? "Open it (or a fault?) and MEASURE." : "a short. Check it and MEASURE.";
      l_text(8, 150, 0, 1, C_WARN, C_BG, m1);
      l_text(8, 164, 0, 1, C_WARN, C_BG, m2);
    }
    l_keys("BACK", NULL, NULL, "MEASURE");
    return;
  }
  // Results
  l_text(8, 28, 0, 1, C_MUTED, C_BG, "IMPEDANCE (Z0)");
  if (L.cx_z0 > 0) {
    plot_printf(b, sizeof b, L.cx_z0 < 100 ? "%.1f" : "%.0f", ARG_F(L.cx_z0));
    int w = l_text(8, 44, 0, 5, C_TEXT, C_BG, b);
    l_text(14 + w, 74, 0, 2, C_TEXT, C_BG, "ohm");
  } else {
    l_text(8, 52, 0, 2, C_WARN, C_BG, "Couldn't tell");
    l_text(8, 78, 0, 1, C_MUTED, C_BG, "Try a longer cable, or check both ends.");
  }
  int y = 110;
  l_hline(y - 6, C_LINE);
  float len = l_cx_len_m();
  if (len > 0 && L.cx.delay > 0) {
    float vf = 2.0f * len / (299792458.0f * L.cx.delay);
    plot_printf(b, sizeof b, "%.2f", ARG_F(vf));
    l_row(y, "VELOCITY FACTOR", b, vf < 0.3f || vf > 1.0f ? C_WARN : C_ACCENT); y += 16;
    plot_printf(b, sizeof b, "%d.%d %s", L.cx_len10 / 10, L.cx_len10 % 10, u);
    l_row(y, "LENGTH (YOURS)", b, C_TEXT); y += 16;
    if (vf < 0.3f || vf > 1.0f) { l_text(8, y + 4, 0, 1, C_WARN, C_BG, "That VF is unlikely: check the length."); y += 18; }
  } else { l_row(y, "VELOCITY FACTOR", "enter a length", C_MUTED); y += 16; }
  plot_printf(b, sizeof b, "%.1f ns", ARG_F(L.cx.delay * 0.5e9f));
  l_row(y, "DELAY (ONE WAY)", b, C_TEXT); y += 24;
  l_text(8, y, 0, 1, C_MUTED, C_BG, "Z0 from open and short: needs no VF.");
  l_text(8, y + 14, 0, 1, C_MUTED, C_BG, "Most coax is 50 or 75 ohm.");
  l_keys("MENU", feet ? "M" : "FT", NULL, "AGAIN");
}

static void l_cal_step_screen(void) {
  char b[40];
  l_title("CALIBRATE", l_cal_ranges[L.cal_range].name);
  l_fill(0, L_BAR_H, L_W, L_KEYS_Y - L_BAR_H, C_BG);
  plot_printf(b, sizeof b, "Step %d of 3", L.cal_step + 1);
  l_text(8, 26, 0, 1, C_MUTED, C_BG, b);
  l_text(8, 46, 0, 1, C_TEXT, C_BG, "Attach the");
  l_text(8, 66, 0, 4, C_ACCENT, C_BG, l_cal_part[L.cal_step]);
  l_lines(8, 112, 1, C_MUTED, 12, "On PORT 1 (CH0), finger-tight,\nthen MEASURE.");
  for (int i = 0; i < 3; i++) {
    int y = 148 + i * 26;
    pixel_t c = i < L.cal_step ? C_GOOD : i == L.cal_step ? C_ACCENT : C_MUTED;
    l_text(16, y, 0, 2, c, C_BG, l_cal_part[i]);
    l_text(L_W - 16, y + 4, 2, 1, c, C_BG, i < L.cal_step ? "done" : i == L.cal_step ? "now" : "");
  }
  if (L.cal_warn) {
    static const char *const looks[5] = {"", "an OPEN", "a SHORT", "a LOAD", "a LOAD"};
    if (L.cal_warn == 4) {
      l_lines(8, 232, 1, C_WARN, 12, L.cal_step == 2 ? "OPEN and LOAD read alike:\nredo OPEN." : "The OPEN step read a LOAD:\nredo OPEN.");
    } else {
      plot_printf(b, sizeof b, "That reads like %s.", looks[L.cal_warn]);
      l_text(8, 232, 0, 1, C_WARN, C_BG, b);
      l_text(8, 244, 0, 1, C_WARN, C_BG, "Check the part.");
    }
    l_keys("BACK", "IGNORE", NULL, L.cal_warn == 4 ? "REDO" : "MEASURE");
  } else l_keys("BACK", NULL, NULL, "MEASURE");
}

static void l_cal_done_screen(void) {
  l_title("CALIBRATE", NULL);
  l_fill(0, L_BAR_H, L_W, L_KEYS_Y - L_BAR_H, C_BG);
  if (L.cal_bad) {
    l_text(8, 30, 0, 3, C_WARN, C_BG, "Not saved");
    l_lines(8, 70, 1, C_TEXT, 12, "Flash didn't keep the calibration.\nTry again; if it fails again,\nplease open an issue on GitHub.");
  } else {
    l_text(8, 30, 0, 3, C_GOOD, C_BG, "Calibrated");
    l_text(8, 70, 0, 2, C_TEXT, C_BG, l_cal_ranges[L.cal_range].name);
    l_lines(8, 96, 1, C_MUTED, 12, "Every band in this range now\nuses it.");
  }
  l_keys("MENU", "REDO", NULL, "CHECK");
}

static void l_about_screen(void) {
  l_title("ABOUT", NULL);
  l_fill(0, L_BAR_H, L_W, L_KEYS_Y - L_BAR_H, C_BG);
  l_text(8, 28, 0, 3, C_ACCENT, C_BG, "DipStick");
  l_text(8, 62, 0, 2, C_ACCENT, C_BG, "Lite");
  l_text(L_W - 8, 68, 2, 1, C_TEXT, C_BG, DT_LITE_VERSION);
  l_text(8, 86, 0, 1, C_ACCENT, C_BG, "Community built");     // for everyone who tests, reports and sends code
  l_text(8, 99, 0, 1, C_TEXT, C_BG, "by Dude Tested and Friends");
  l_lines(8, 118, 1, C_MUTED, 12, "Free and open source (GPL).\nBuilt on NanoVNA-D by DiSlord,\nfrom the original NanoVNA by edy555.");
  l_lines(8, 160, 1, C_MUTED, 12, "github.com/HamRadioDude/\nNanoVNA-DipStick");
  if (L.about_taps >= 5) {
    l_fill(12, 196, L_W - 24, 40, C_ACCENT);
    l_text(L_W / 2, 206, 1, 2, C_BG, C_ACCENT, "DUDE APPROVED");
  }
  l_keys("BACK", NULL, NULL, NULL);                 // back to Settings
}

static void l_keypad_screen(void) {
  l_title(L.kp_target ? "ENTER TARGET" : "ENTER FREQUENCY", NULL);
  if (!l_live) {
    l_fill(0, L_BAR_H, L_W, L_KEYS_Y - L_BAR_H, C_BG);
    for (int i = 0; i < 12; i++) {
      int x = (i % 3) * (L_W / 3), y = L_KP_Y + (i / 3) * L_KP_ROW_H;
      char t[2] = {l_kp_keys[i], 0};
      l_fill(x + 2, y + 2, L_W / 3 - 4, L_KP_ROW_H - 4, C_KEY);
      l_text(x + L_W / 6, y + (L_KP_ROW_H - 20) / 2, 1, 2, C_TEXT, C_KEY, t);
    }
  }
  l_textf(L_W - 10, 30, 2, 3, C_TEXT, C_BG, L_W - 20, L.kp);
  l_textf(8, 68, 0, 1, L.kp_err ? C_WARN : C_MUTED, C_BG, L_W - 16, L.kp_err ? L.kp_err : "Type it, then press kHz or MHz.");
  l_keys("BACK", L.kp_target == 1 ? "RESET" : NULL, "kHz", "MHz");    // RESET: the target back to the MODE's frequency
}

static void l_render(void) {
  l_live = !L.dirty;                     // only a sweep or a value change: no clear, no flash
  L.dirty = L.live = false;
  switch (L.view) {
    case LV_MENU:      l_list("DIPSTICK LITE", LM_MAIN_N, l_menu_label, l_menu_value); l_keys(NULL, "UP", "DOWN", "OPEN"); break;
    case LV_SETTINGS:  l_list("SETTINGS", LM_SET_N, l_set_label, l_set_value); l_keys("MENU", "UP", "DOWN", "OPEN"); break;
    case LV_BANDS:     l_list("BANDS", DT_BAND_COUNT, l_band_label, l_band_value); l_keys("MENU", "UP", "DOWN", "OPEN"); break;
    case LV_CAL_SETUP: l_list("CALIBRATE", L_CAL_PRESETS, l_cal_label, l_cal_value); l_keys("MENU", "UP", "DOWN", "START"); break;
    case LV_CHECK:     l_check_screen(); break;
    case LV_TUNE:      l_tune_screen(); break;
    case LV_CHART:     l_chart_screen(); break;
#ifdef DT_LITE_SMITH
    case LV_SMITH:     l_smith_screen(); break;
#endif
    case LV_CABLE:     l_cable_screen(); break;
    case LV_COAX:      l_coax_screen(); break;
    case LV_STUB:      l_stub_screen(); break;
    case LV_CHOKE:     l_choke_screen(); break;
    case LV_CAL_STEP:  l_cal_step_screen(); break;
    case LV_CAL_DONE:  l_cal_done_screen(); break;
    case LV_ABOUT:     l_about_screen(); break;
    case LV_HF:        l_hf_screen(); break;
    case LV_KEYPAD:    l_keypad_screen(); break;
  }
}

//------------------------------------------------------------------------------
// Input: jog (up/down/push, long push = back), soft keys and taps
//------------------------------------------------------------------------------
static int l_list_len(void) {
  return L.view == LV_MENU ? LM_MAIN_N : L.view == LV_SETTINGS ? LM_SET_N : L.view == LV_BANDS ? DT_BAND_COUNT : L.view == LV_CAL_SETUP ? L_CAL_PRESETS : 0;
}

static void l_open_check(void) {
  if (dt_band < 0) { l_go(LV_BANDS, 5); return; }
  l_open_band(dt_band);
  l_go(LV_CHECK, 0);
}

static void l_back(void) {
  switch (L.view) {
    case LV_TUNE: l_tune_leave(); l_go(LV_MENU, LM_TUNE); break;
    case LV_HF: if (dt_band >= 0) dt_select_band(dt_band); l_go(LV_MENU, LM_HF); break;
    case LV_CAL_STEP: if (dt_band >= 0) dt_select_band(dt_band); l_go(LV_CAL_SETUP, L.cal_range); break;
    case LV_KEYPAD: l_kp_back(); break;   // (Tune Mode keeps running under its number pad)
    case LV_COAX:
      if (L.cx_step == 1 || L.cx_step == 2) { L.cx_step--; L.cx_err = 0; L.dirty = true; break; }
      l_go(LV_MENU, LM_COAX); break;
    case LV_SETTINGS: l_go(LV_MENU, LM_SET); break;
    case LV_STUB: l_save_coax(); l_cx_restore(); l_go(LV_MENU, LM_STUB); break;
    case LV_CHOKE: l_cx_restore(); l_go(LV_MENU, LM_CHOKE); break;
    case LV_ABOUT: l_go(LV_SETTINGS, LM_ABOUT - LM_GEN); break;
    case LV_CABLE: l_save_coax(); l_go(LV_MENU, LM_CABLE); break;
    case LV_BANDS: case LV_CHECK: case LV_CHART: case LV_SMITH: case LV_CAL_SETUP: case LV_CAL_DONE:
      l_go(LV_MENU, L.view == LV_CHECK ? LM_CHECK : L.view == LV_CHART ? LM_CHART : L.view == LV_SMITH ? LM_SMITH :
                    L.view == LV_BANDS ? LM_CHECK : LM_CAL);
      break;
    default: break;
  }
}

// The stock screens Lite still shows (ui.c: touch calibration and test,
// firmware update) are landscape: turn the screen for them and back
void dtl_ui_landscape(bool on) {
  if (on) { lcd_set_rotation(0); return; }
  l_rotate();
  L.dirty = true;
}
// The message box (ui.c) is drawn over the portrait screen: redraw it afterwards
void dtl_ui_redraw(void) { L.dirty = true; }
static void l_select(void) {
  switch (L.view) {
    case LV_MENU: case LV_SETTINGS:
      switch (L.view == LV_SETTINGS ? LM_GEN + L.sel : L.sel) {
        case LM_CHECK: l_open_check(); break;
        case LM_TUNE:  l_tune_open(); break;
        case LM_CHART: if (dt_band < 0) { l_go(LV_BANDS, 5); break; } l_open_band(dt_band); l_go(LV_CHART, 0); break;
#ifdef DT_LITE_SMITH
        case LM_SMITH: if (dt_band < 0) { l_go(LV_BANDS, 5); break; } l_open_band(dt_band); l_go(LV_SMITH, 0); break;
#endif
        case LM_HF:    l_hf_open(); break;
        case LM_CABLE: L.saved_coax = L_CFG_COAX; L.cab_done = 0; l_go(LV_CABLE, 0); break;
        case LM_COAX:  L.cx_step = 0; L.cx_err = 0; if (!L.cx_lstep) L.cx_lstep = 1; l_go(LV_COAX, 0); break;
        case LM_STUB:  L.saved_coax = L_CFG_COAX; if (L.st_target) l_stub_open(); else l_kp_open(2); break;   // a target first
        case LM_CHOKE: l_choke_open(); break;
        case LM_CAL:   l_go(LV_CAL_SETUP, 0); break;
        case LM_SET:   l_go(LV_SETTINGS, 0); break;
        case LM_ANT: {
          int t = (L_ANT_TYPE + 1) % L_ANT_N;
          L_CFG_FLAGS = (uint8_t)((L_CFG_FLAGS & ~0x88) | ((t & 1) << 3) | ((t & 2) << 6));
          L_CFG_BAND = (uint8_t)((L_CFG_BAND & ~0x40) | ((t & 4) << 4));
          config_save(); L.dirty = true; break;
        }
        case LM_GEN:   config._band_mode = (config._band_mode + 1) % 3; si5351_set_band_mode(config._band_mode); config_save(); L.dirty = true; break;
        case LM_ROT:   L_CFG_FLAGS ^= L_FLAG_ROT_ALT; config_save(); l_rotate(); L.dirty = true; break;
        case LM_JOG:   L_CFG_FLAGS ^= L_FLAG_JOG_REV; config_save(); L.dirty = true; break;
        case LM_PWR:   L_CFG_BAND ^= L_BAND_PWR_MENU; config_save(); L.dirty = true; break;
        case LM_ITU: {
          int r = dt_itu >= DT_ITU_R3 ? DT_ITU_R1 : dt_itu + 1;
          l_itu_store(r);
          dt_itu_apply(r);
          if (dt_band >= 0) dt_select_band(dt_band);
          config_save();
          L.dirty = true;
          break;
        }
        case LM_LINK:  apply_VNA_mode(VNA_MODE_CONNECTION, VNA_MODE_TOGGLE); config_save(); L.dirty = true; break;   // also moves the shell over
        case LM_TOUCH:
          // Started by a tap, the finger is still on the row: let it lift first, or the
          // stock routine takes that same tap as its first point and shows only the
          // second (issue #19). It runs in landscape and turns back (dtl_ui_landscape).
          l_touch_wait_up();
          ui_touch_cal_exec();
          config_save();                             // (it was lost at power-off unless another setting was changed)
          L.dirty = true; break;
        case LM_DFU:                                 // first press asks, second goes dark for a flash
          if (!L.dfu_armed) { L.dfu_armed = 1; L.dirty = true; break; }
#ifdef __DFU_SOFTWARE_MODE__
          ui_enter_dfu();
#endif
          break;
        case LM_ABOUT: l_go(LV_ABOUT, 0); break;
      }
      break;
    case LV_BANDS: l_open_band(l_row_band(L.sel)); l_go(LV_CHECK, 0); break;
    case LV_CAL_SETUP: l_cal_begin(L.sel); break;
    case LV_CAL_STEP:
      if (L.cal_warn == 4) { L.cal_step = 0; L.cal_warn = 0; L.dirty = true; }
      else l_cal_measure();
      break;
    case LV_CAL_DONE: l_open_check(); break;
    case LV_CHECK: dt_mode_cycle(1); L.dirty = true; break;   // jog push: next MODE (long push or MENU: back)
    case LV_CHART: case LV_SMITH: case LV_ABOUT: l_back(); break;
    case LV_HF: l_hf_zoom(); break;
    case LV_KEYPAD: l_kp_enter(1000000); break;  // jog push: MHz
    case LV_TUNE: L.tune_step = (L.tune_step + 1) % L_TUNE_STEPS; L.live = true; break;
    case LV_CABLE: l_cable_measure(); break;
    case LV_STUB: l_kp_open(2); break;
    case LV_CHOKE: l_choke_main(); break;
    case LV_COAX:                                // jog push: the main key
      if (L.cx_step == 0) { L.cx_step = 1; L.dirty = true; }
      else if (L.cx_step == 1) l_cx_open();
      else if (L.cx_step == 2) l_cx_short();
      else l_back();
      break;
  }
}

static void l_move(int dir) {
  int n = l_list_len();
  if (n) { L.sel = (L.sel + n + dir) % n; L.dfu_armed = 0; L.dirty = true; return; }
  switch (L.view) {
    case LV_CHECK: l_band_step(dir); break;
    case LV_CHART: case LV_SMITH: case LV_HF: L.marker += dir * (sweep_points > 60 ? 2 : 1); L.live = true; break;
    case LV_TUNE: {
      freq_t st = l_tune_steps[L.tune_step], f = L.tune_f;
      if (dir > 0 && f + st <= FREQUENCY_MAX) f += st;
      if (dir < 0 && f >= FREQUENCY_MIN + st) f -= st;
      if (f != L.tune_f) { L.tune_f = f; l_tune_apply(); }
      break;
    }
    case LV_CABLE: case LV_STUB: L_CFG_COAX = (L_CFG_COAX + L_COAX_COUNT + dir) % L_COAX_COUNT; L.dirty = true; break;
    case LV_COAX:
      if (L.cx_step == 0) {
        int v = L.cx_len10 + dir * l_cx_steps[L.cx_lstep];
        if (v < 0) v = 0;
        if (v > 9999) v = 9999;
        L.cx_len10 = v; L.live = true;
      }
      break;
    default: break;
  }
}

// UP/DOWN keys on a list: a whole page at a time, onto the page's first row,
// so a long list is a press or two and a tap. Pages wrap round. UP from a page
// the jog has scrolled part way goes to the start of that page first. A list
// of up to two pages steps one row per press; the jog always moves one row.
static void l_page(int dir) {
  int n = l_list_len();
  if (n <= 2 * L_ROWS) { l_move(dir); return; }   // paging only pays on a long list; a row or two over a page steps by row
  int pages = (n + L_ROWS - 1) / L_ROWS, p = L.top / L_ROWS;
  if (dir > 0) p = (p + 1) % pages;
  else if (L.top % L_ROWS == 0) p = (p + pages - 1) % pages;
  L.top = p * L_ROWS; L.sel = L.top; L.dfu_armed = 0; L.dirty = true;
}

static void l_key(int k) {
  int n = l_list_len();
  if (n) {                                         // lists: MENU (not on the main menu), UP, DOWN, the action
    if (k == 0) l_back();
    if (k == 1) l_page(-1);
    if (k == 2) l_page(1);
    if (k == 3) l_select();
    return;
  }
  switch (L.view) {
    case LV_CHECK: case LV_CHART: case LV_SMITH:    // MENU, BAND-, BAND+, BANDS (CAL when not calibrated)
      if (k == 0) l_back();
      if (k == 1) l_band_step(-1);
      if (k == 2) l_band_step(1);
      if (k == 3 && L.view == LV_CHART) { L.zoom = (L.zoom + 1) % 3; l_open_band(dt_band); L.dirty = true; }   // the SWR Chart's key is ZOOM
      else if (k == 3) { if (L.view == LV_CHECK && !l_cal_ok()) l_go(LV_CAL_SETUP, 0); else l_go(LV_BANDS, dt_band >= 0 ? l_band_row(dt_band) : 0); }
      break;
    case LV_TUNE:                                   // MENU, STEP, -, +
      if (k == 0) l_back();
      if (k == 1) { L.tune_step = (L.tune_step + 1) % L_TUNE_STEPS; L.live = true; }
      if (k == 2) l_move(-1);
      if (k == 3) l_move(1);
      break;
    case LV_CABLE:                                  // MENU, COAX, M or FT, MEASURE
      if (k == 0) l_back();
      if (k == 1) l_move(1);
      if (k == 2) { L_CFG_FLAGS ^= L_FLAG_METRES; config_save(); L.saved_coax = L_CFG_COAX; L.dirty = true; }
      if (k == 3) l_cable_measure();
      break;
    case LV_STUB:                                   // MENU, 1/4-1/2, TARGET, COAX
      if (k == 0) l_back();
      if (k == 1) { L.st_half = !L.st_half; l_stub_find(); L.dirty = true; }
      if (k == 2) l_kp_open(2);
      if (k == 3) l_move(1);
      break;
    case LV_CHOKE:                                  // MENU, NEW REF, -, MEASURE or HOLD
      if (k == 0) l_back();
      if (k == 1 && L.ch_state == CH_RUN) { L.ch_state = CH_ASK; L.dirty = true; }
      if (k == 3) l_choke_main();
      break;
    case LV_COAX:
      if (L.cx_step == 0) {
        if (k == 0) { l_back(); break; }           // MENU (STEP: tap the STEP row)
        if (k == 1) l_move(-1);
        if (k == 2) l_move(1);
        if (k == 3) l_select();
      } else if (L.cx_step < 3) {
        if (k == 0) l_back();
        if (k == 3) l_select();
      } else {                                     // MENU, M or FT, -, AGAIN
        if (k == 0) l_go(LV_MENU, LM_COAX);
        if (k == 3) { L.cx_step = 0; L.dirty = true; }
        if (k == 1) {                            // units: keep the length the same
          float m = l_cx_len_m();
          L_CFG_FLAGS ^= L_FLAG_METRES; config_save();
          float v = (L_CFG_FLAGS & L_FLAG_METRES) ? m : m * 3.28084f;
          L.cx_len10 = (int16_t)(v * 10.0f + 0.5f);
          L.dirty = true;
        }
      }
      break;
    case LV_CAL_STEP:
      if (k == 0) l_back();
      if (k == 1 && L.cal_warn) l_cal_advance();
      if (k == 3) l_select();
      break;
    case LV_CAL_DONE:                               // MENU, REDO, -, CHECK
      if (k == 0) l_back();
      if (k == 1) l_cal_begin(L.cal_range);
      if (k == 3) l_open_check();
      break;
    case LV_ABOUT: if (k == 0) l_back(); break;
    case LV_KEYPAD:                                 // BACK, RESET (the target only), kHz, MHz
      if (k == 0) l_back();
      if (k == 1 && L.kp_target == 1) { dt_mode_apply(); l_go(LV_CHECK, 0); }
      if (k == 2) l_kp_enter(1000);
      if (k == 3) l_kp_enter(1000000);
      break;
    case LV_HF:                                     // MENU, -, -, CHECK (CAL when there is no HF calibration)
      if (k == 0) l_back();
      if (k == 3) l_hf_zoom();
      break;
  }
}

static void l_touch(int x, int y) {
  if (y >= L_KEYS_Y) { l_key((x * 4 / L_W + 1) & 3); return; }   // screen position to key (see l_keys5)
  int n = l_list_len();
  if (n && y >= L_BAR_H) {
    // only the rows on screen: under the last one, above the keys, is not a row
    int r = (y - L_BAR_H) / L_ROW_H, i = L.top + r;
    if (r < L_ROWS && i < n) { if (L.sel != i) L.dfu_armed = 0; L.sel = i; l_select(); }
    return;
  }
  if (L.view == LV_ABOUT) { if (L.about_taps < 5 && ++L.about_taps == 5) L.dirty = true; return; }
  if (L.view == LV_KEYPAD) {
    if (y >= L_KP_Y) l_kp_press(l_kp_keys[(y - L_KP_Y) / L_KP_ROW_H * 3 + x * 3 / L_W]);
    return;
  }
  if (L.view == LV_TUNE && y >= 88 && y < 132) { l_kp_open(0); return; }   // tap FREQUENCY: type it
  if (L.view == LV_STUB && y >= 116 && y < 136) { l_kp_open(2); return; }  // tap TARGET: type it
  if (L.view == LV_CHECK) {
    // TARGET at y=116, MODE just under it (same layout as l_check_screen)
    if (y >= 116 && y < 130) { l_kp_open(1); return; }                     // tap TARGET: type it
    if (y >= 130 && y < 146) { dt_mode_cycle(1); L.dirty = true; return; }
  }
  if (L.view == LV_COAX && L.cx_step == 0 && y >= 108 && y < 136) {   // tap STEP: 0.1, 1, 10
    L.cx_lstep = (L.cx_lstep + 1) % 3; L.live = true; return;
  }
  if ((L.view == LV_CHART || (L.view == LV_HF && L.hf_ok && y < 180)) && y > L_BAR_H) {   // HF: the chart, not the band table          // tap the chart: move the marker there
    if (x >= L_CHART_X && x < L_CHART_X + L_CHART_W) { L.marker = (x - L_CHART_X) * (sweep_points - 1) / (L_CHART_W - 1); L.live = true; }
  }
}

// Jog held left or right: keep moving until it is let go, as on the H4 (dt_jog_hold).
// Starts after 0.4 s, then about 8 steps a second, faster after 2 s and again after
// 4 s. The screen updates every step; sweeps wait until the jog is released.
// Keep band and coax selection at one step per press.
#define L_HOLD_DELAY MS2ST(400)
static void l_jog_hold(int d) {
  if (L.view == LV_CHECK || L.view == LV_CABLE || L.view == LV_STUB) return;
  systime_t t0 = chVTGetSystemTimeX(), last = t0;
  int n = 0;
  if (L.dirty || L.live) l_render();
  while (get_buttons() & (BUTTON_UP | BUTTON_DOWN)) {
    chThdSleepMilliseconds(10);
    systime_t now = chVTGetSystemTimeX();
    if (now - t0 < L_HOLD_DELAY) continue;
    if (now - last < (n < 8 ? MS2ST(120) : MS2ST(60))) continue;
    last = now;
    int steps = l_list_len() || n < 24 ? 1 : n < 48 ? 3 : 8;   // lists: one row at a time
    for (int i = 0; i < steps; i++) l_move(d);
    n++;
    if (L.dirty || L.live) l_render();
  }
  last_button = get_buttons();                     // the release is not a new press
  last_button_down_ticks = chVTGetSystemTimeX();
}

// A PC program's `scan`, `freq` or `pause` leaves sweeping paused on its own frequencies and
// point count, and stock starts it again only on the console's `resume`. Lite has no RESUME key,
// so its screens waited for a sweep that never came until a power cycle (issue #174; #259 on the
// H4). Lite does what `resume` does once the program is done with the unit (dtl_host_done(),
// main.c: idle after a `scan`, the port let go after `pause` or `freq`), or on a key or a touch
// on the unit; a screen that sweeps a band or a tune frequency sets that up again, as when it
// opened. Of the console's commands only `touch` (a tap sent from the PC) raises OP_LEVER or
// OP_TOUCH, so a PC program's commands keep their pause.
void dtl_resume_sweep(void);                        // main.c
// A PC program's `scan` may have left other frequencies, fewer points (it keeps its own)
// and another calibration: each screen sweeps again what it swept before
static void l_resume(void) {
  freq_t target = dt_target_freq;
  int v = L.view == LV_KEYPAD ? (L.kp_target == 2 ? LV_STUB : L.kp_target ? LV_CHECK : LV_TUNE) : L.view;
  dtl_resume_sweep();
  set_sweep_points(SWEEP_POINTS_MAX);
  switch (v) {
    case LV_TUNE: dt_tune_reset(); l_tune_apply(); break;
    case LV_CHECK: case LV_CHART: case LV_SMITH:
      if (dt_band >= 0) { dt_select_band(dt_band); l_zoom_apply(); dt_target_freq = target; }   // a typed TARGET too
      break;
    case LV_HF: l_hf_sweep(); break;
    case LV_STUB: l_stub_find(); break;
    case LV_CHOKE:
      cal_status = 0;
      set_sweep_frequency(ST_START, L_CHOKE_LO);
      set_sweep_frequency(ST_STOP, L_CHOKE_HI);
      break;
    case LV_CAL_STEP: l_cal_begin(L.cal_range); break;   // a part measured before the scan may not match: from OPEN
  }
  L.have = false;
  L.dirty = true;
}

static void dt_ui_input(void) {
  // The press that starts sweeping again in the calibration wizard only does that: the wizard
  // is back at OPEN, so a MEASURE would take the part on now (the SHORT, say) as the OPEN
  bool idle = false;
  if (!(sweep_mode & SWEEP_ENABLE) && ((operation_requested & (OP_LEVER | OP_TOUCH)) || dtl_host_done())) {
    l_resume();
    idle = L.view == LV_CAL_STEP;
  }
  if (operation_requested & OP_LEVER) {
    uint16_t status = btn_check();
    if (status & EVT_BUTTON_SINGLE_CLICK) {
      if (btn_wait_release() == EVT_BUTTON_DOWN_LONG) l_back();
      else if (!idle) l_select();
    }
    // As on the H4: with the ports on top, the wheel's UP is down the screen;
    // the other orientation swaps it back, and Jog: reversed swaps both
    int d = (status & EVT_UP) ? 1 : (status & EVT_DOWN) ? -1 : 0;
    if (L_CFG_FLAGS & L_FLAG_ROT_ALT) d = -d;
    if (L_CFG_FLAGS & L_FLAG_JOG_REV) d = -d;
    if (d && !idle) { l_move(d); l_jog_hold(d); }
  }
  if (operation_requested & OP_TOUCH) {
    if (touch_check() == EVT_TOUCH_PRESSED) {
      int lx, ly;
      touch_position(&lx, &ly);                  // landscape panel coordinates
      if (!idle) {
        if (L_CFG_FLAGS & L_FLAG_ROT_ALT) l_touch(ly, LCD_WIDTH - 1 - lx);
        else                              l_touch(LCD_HEIGHT - 1 - ly, lx);
      }
      l_touch_wait_up_or_cmd();   // (not "until RELEASED": a routine run by the tap may have seen the release already)
    }
  }
  if ((L.dirty || L.live) && L.active) l_render();
}

//------------------------------------------------------------------------------
// Sweep results, start
//------------------------------------------------------------------------------
bool dt_ui_draw(uint16_t redraw) {
  if (!L.active) return false;
  if ((redraw & REDRAW_PLOT) && !dt_sweep_fresh) {
    // What is swept changed (update_frequencies() asks for REDRAW_PLOT too) and no sweep of
    // it has completed: measured[] still holds the old one, so show nothing until it has
    // Tune Mode keeps its last reading on screen until the new one: a full redraw blinks at every step
    if (L.view != LV_TUNE) { L.have = false; L.dirty = true; }
  } else if (redraw & REDRAW_PLOT) {
    dt_sweep_fresh = false;
    if (L.view == LV_TUNE) {
      dt_tune_read(&L.tune_swr, &L.tune_r, &L.tune_x);
      if (L.tune_swr < 50.0f && (!L.tune_best || L.tune_swr < L.tune_best)) L.tune_best = L.tune_swr;
      L.live = true;
    } else if (L.view == LV_STUB) {
      l_stub_sweep();
      L.live = true;
    } else if (L.view == LV_CHOKE) {
      if (L.ch_state == CH_RUN && !L.ch_hold) { l_choke_read(L.ch_now); L.live = true; }
    } else if (L.view == LV_CHECK || L.view == LV_CHART || L.view == LV_SMITH || (L.view == LV_HF && L.hf_ok)) {
      dt_analyze(&L.res);
      L.have = true;
      L.live = true;
    }
  }
  if (L.dirty || L.live) l_render();
  return true;
}

void dt_ui_enter(void) {
  L.active = true;
  l_rotate();
  l_go(LV_MENU, LM_CHECK);
}

// Power-on logo, about 1.5 seconds. The jog, a tap or a console command ends it early.
#include "dtl_splash.h"
#define L_SPLASH_MS 1500
static void l_splash(void) {
  l_fill(0, 0, L_W, L_H, C_BG);
  const pixel_t col[2] = {C_ACCENT, C_TEXT};       // the mast, the callsign
  const uint8_t *p = l_splash_bits;
  int run = 0, a = 0, rows = SPI_BUFFER_SIZE / L_SPLASH_W;
  for (int y = 0; y < L_SPLASH_H; y += rows) {
    if (rows > L_SPLASH_H - y) rows = L_SPLASH_H - y;
    pixel_t *buf = spi_buffer;
    for (int r = y; r < y + rows; r++) {
      uint16_t c = L_SWAP(col[r >= L_SPLASH_SPLIT]);
      for (int x = 0; x < L_SPLASH_W; x++) {
        if (!run) {                                // next byte: a run, or one edge pixel
          uint8_t b = *p++;
          if (b & 0x80) { run = 1; a = b & 15; }
          else          { run = (b & 63) + 1; a = (b & 0x40) ? 15 : 0; }
        }
        run--;
        // the background is black, so a shade is that part of each colour
        uint16_t v = !a ? 0 : a == 15 ? c : (uint16_t)(((c >> 11) * a / 15) << 11 | (((c >> 5) & 63) * a / 15) << 5 | (c & 31) * a / 15);
        *buf++ = L_SWAP(v);
      }
    }
    lcd_bulk((L_W - L_SPLASH_W) / 2, 30 + y, L_SPLASH_W, rows);
  }
  l_text(L_W / 2, 268, 1, 1, C_MUTED, C_BG, "DipStick " DT_LITE_VERSION);
  for (int t = 0; t < L_SPLASH_MS && !operation_requested && !dt_console_waiting(); t += 20) chThdSleepMilliseconds(20);
  // Use up the press that ended it, so it does not also open something
  if (operation_requested & OP_LEVER) btn_check();
  if (operation_requested & OP_TOUCH) l_touch_wait_up_or_cmd();
  operation_requested = 0;
}

void dt_ui_start(void) {
  dt_itu_apply(l_itu_load());
  dt_ui_enter();
  l_splash();
  int b = (int)(L_CFG_BAND & 0x1F) - 1;
  if (b >= 0 && b < DT_BAND_COUNT && dt_band_cal_slot(b) >= 0) {
    l_open_band(b);                              // the band is kept either way: Antenna Check opens on it
    if (!(L_CFG_BAND & L_BAND_PWR_MENU)) l_go(LV_CHECK, 0);
  }
}
