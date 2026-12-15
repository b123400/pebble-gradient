#include <pebble.h>

#define SETTINGS_KEY 1

typedef struct {
  uint32_t start;  // 0xRRGGBB
  uint32_t end;
  bool border;
  uint8_t border_width;
} Settings;

static Settings s_settings = { PBL_IF_COLOR_ELSE(0xFF7417, 0xFFFFFF), PBL_IF_COLOR_ELSE(0x0673FF, 0x000000), false, 5 };
static Window *s_window;
static Layer *s_layer;

// 8x8 ordered-dither thresholds 0..63, so ~65 shades between any two palette levels
static const uint8_t BAYER[8][8] = {
  { 0, 32,  8, 40,  2, 34, 10, 42}, {48, 16, 56, 24, 50, 18, 58, 26},
  {12, 44,  4, 36, 14, 46,  6, 38}, {60, 28, 52, 20, 62, 30, 54, 22},
  { 3, 35, 11, 43,  1, 33,  9, 41}, {51, 19, 59, 27, 49, 17, 57, 25},
  {15, 47,  7, 39, 13, 45,  5, 37}, {63, 31, 55, 23, 61, 29, 53, 21},
};

#ifdef PBL_COLOR
#define LEVELS 4  // 2 bits per channel
#else
#define LEVELS 2  // black/white
#endif

// Colour at t (0..1023 between start and end), per channel scaled to 0..(LEVELS-1)*64:
// integer part is the palette level, low 6 bits the fraction the dither decides on.
#ifdef PBL_COLOR
// HSV with hue 0..1535 (256 per sextant), s and v 0..255.
static void prv_rgb_to_hsv(uint32_t rgb, int hsv[3]) {
  int r = (rgb >> 16) & 0xFF, g = (rgb >> 8) & 0xFF, b = rgb & 0xFF;
  int max = r > g ? (r > b ? r : b) : (g > b ? g : b);
  int min = r < g ? (r < b ? r : b) : (g < b ? g : b);
  int d = max - min, h = 0;
  if (d) {
    if (max == r) h = (g - b) * 256 / d;
    else if (max == g) h = 512 + (b - r) * 256 / d;
    else h = 1024 + (r - g) * 256 / d;
  }
  hsv[0] = (h + 1536) % 1536;
  hsv[1] = max ? d * 255 / max : 0;
  hsv[2] = max;
}

static void prv_hsv_to_rgb(int h, int s, int v, int c[3]) {
  int f = h % 256;
  int p = v * (255 - s) / 255;
  int q = v * (255 - s * f / 256) / 255;
  int u = v * (255 - s * (256 - f) / 256) / 255;
  switch (h / 256) {
    case 0: c[0] = v; c[1] = u; c[2] = p; break;
    case 1: c[0] = q; c[1] = v; c[2] = p; break;
    case 2: c[0] = p; c[1] = v; c[2] = u; break;
    case 3: c[0] = p; c[1] = q; c[2] = v; break;
    case 4: c[0] = u; c[1] = p; c[2] = v; break;
    default: c[0] = v; c[1] = p; c[2] = q; break;
  }
}
#endif

static void prv_scaled(int t, int out[3]) {
  int c[3];
#ifdef PBL_COLOR
  // Blend through hue (shorter way round), so complementary colours don't meet in grey.
  int a[3], z[3];
  prv_rgb_to_hsv(s_settings.start, a);
  prv_rgb_to_hsv(s_settings.end, z);
  if (!a[1]) a[0] = z[0];  // greys have no hue: take the other end's
  if (!z[1]) z[0] = a[0];
  int dh = z[0] - a[0];
  if (dh > 768) dh -= 1536;
  if (dh < -768) dh += 1536;
  prv_hsv_to_rgb((a[0] + dh * t / 1023 + 1536) % 1536,
                 (a[1] * (1023 - t) + z[1] * t) / 1023,
                 (a[2] * (1023 - t) + z[2] * t) / 1023, c);
#else
  // B&W: straight RGB blend keeps luminance monotonic, so time stays readable.
  uint32_t a = s_settings.start, z = s_settings.end;
  for (int i = 0; i < 3; i++) {
    int sh = 16 - 8 * i;
    c[i] = (((a >> sh) & 0xFF) * (1023 - t) + ((z >> sh) & 0xFF) * t) / 1023;
  }
  c[0] = (c[0] * 77 + c[1] * 151 + c[2] * 28) >> 8;  // luminance
#endif
  for (int i = 0; i < 3; i++) out[i] = c[i] * (LEVELS - 1) * 64 / 255;
}

// Level for scaled value s at dither threshold th: floor(s/64) + (s%64 > th).
#define DITHER(s, th) (((s) + 63 - (th)) >> 6)

static void prv_update_proc(Layer *layer, GContext *ctx) {
  GRect bounds = layer_get_bounds(layer);
  int w = bounds.size.w, h = bounds.size.h, bw = s_settings.border_width;
  int cx = w / 2, cy = h / 2, inner = cx - bw;

  time_t now = time(NULL);
  struct tm *tm = localtime(&now);
  int now_s[3], border_s[3];
  prv_scaled((tm->tm_hour * 60 + tm->tm_min) * 1023 / 1439, now_s);  // 00:00 → start, 23:59 → end

  GBitmap *fb = graphics_capture_frame_buffer(ctx);
  if (!fb) return;
  for (int y = 0; y < h; y++) {
    GBitmapDataRowInfo row = gbitmap_get_data_row_info(fb, y);
    for (int x = row.min_x; x <= row.max_x; x++) {
      int dx = x - cx, dy = y - cy;
      int *s = now_s;
      if (s_settings.border && PBL_IF_ROUND_ELSE(dx * dx + dy * dy >= inner * inner,
                                                 x < bw || y < bw || x >= w - bw || y >= h - bw)) {
        // Border: clockwise from 12 o'clock, like a clock hand.
        prv_scaled(atan2_lookup(dx, -dy) * 1023 / TRIG_MAX_ANGLE, border_s);
        s = border_s;
      }
      int th = BAYER[y & 7][x & 7];
#ifdef PBL_COLOR
      row.data[x] = 0xC0 | DITHER(s[0], th) << 4 | DITHER(s[1], th) << 2 | DITHER(s[2], th);
#else
      if (DITHER(s[0], th)) row.data[x / 8] |= 1 << (x % 8);
      else row.data[x / 8] &= ~(1 << (x % 8));
#endif
    }
  }
  graphics_release_frame_buffer(ctx, fb);
}

static void prv_tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  layer_mark_dirty(s_layer);
}

static void prv_inbox_received(DictionaryIterator *iter, void *context) {
  Tuple *t;
  if ((t = dict_find(iter, MESSAGE_KEY_StartColor))) s_settings.start = t->value->int32;
  if ((t = dict_find(iter, MESSAGE_KEY_EndColor))) s_settings.end = t->value->int32;
  if ((t = dict_find(iter, MESSAGE_KEY_Border))) s_settings.border = t->value->int32;
  if ((t = dict_find(iter, MESSAGE_KEY_BorderWidth))) s_settings.border_width = t->value->int32;
  persist_write_data(SETTINGS_KEY, &s_settings, sizeof(s_settings));
  layer_mark_dirty(s_layer);
}

static void prv_window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  s_layer = layer_create(layer_get_bounds(root));
  layer_set_update_proc(s_layer, prv_update_proc);
  layer_add_child(root, s_layer);
}

static void prv_window_unload(Window *window) {
  layer_destroy(s_layer);
}

int main(void) {
  persist_read_data(SETTINGS_KEY, &s_settings, sizeof(s_settings));
  s_window = window_create();
  window_set_window_handlers(s_window, (WindowHandlers) {
    .load = prv_window_load,
    .unload = prv_window_unload,
  });
  window_stack_push(s_window, true);
  tick_timer_service_subscribe(MINUTE_UNIT, prv_tick_handler);
  app_message_register_inbox_received(prv_inbox_received);
  app_message_open(128, 0);
  app_event_loop();
  window_destroy(s_window);
}
