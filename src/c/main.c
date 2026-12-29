#include <pebble.h>

// ============================================================================
// PEBBLESCOPE WATCHFACE (Vintage Mint - Jump Hour & Retrograde Minute)
// Designed for Pebble Time (basalt 144x168) with dynamic scaling for emery.
// ============================================================================

#define RETRO_START_DEG10 (-1350) // 00 minutes (-135.0 deg, lower-left)
#define RETRO_SPAN_DEG10  (2700)  // 60 minutes -> +135.0 deg (4.5 deg/min)
#define FLYBACK_STEPS     10
#define FLYBACK_MS        35
#define FLICK_REVERT_MS   3500

#define PERSIST_KEY_SETTINGS 2
#define PERSIST_KEY_WEATHER  3
#define WEATHER_MAX_AGE_SEC  (3 * 3600)
#define DEFAULT_SUNRISE_MIN  (7 * 60)
#define DEFAULT_SUNSET_MIN   (19 * 60)

// Flick mode values (matches JS settings)
#define FLICK_OFF           0
#define FLICK_BATTERY_ONLY  1
#define FLICK_STEPS_ONLY    2
#define FLICK_BOTH          3
#define FLICK_ALL           4
#define FLICK_WEATHER_ONLY  5

// Active display mode inside the recessed date window
#define WINDOW_DATE         0
#define WINDOW_BATTERY      1
#define WINDOW_STEPS        2
#define WINDOW_WEATHER      3

// Top-right weather pill modes
#define WEATHER_PILL_OFF       0
#define WEATHER_PILL_TEMP      1
#define WEATHER_PILL_ICON_TEMP 2

// Weather condition icon codes
#define WCOND_NONE          0
#define WCOND_SUN           1
#define WCOND_PARTLY        2
#define WCOND_CLOUD         3
#define WCOND_RAIN          4
#define WCOND_SNOW          5
#define WCOND_STORM         6

// Theme IDs (matches JS settings)
#define THEME_VINTAGE_MINT    0
#define THEME_CLASSIC_PANDA   1
#define THEME_STEALTH_NIGHT   2
#define THEME_NAVY_COCKPIT    3
#define THEME_CAUTION_YELLOW  4
#define THEME_COUNT           5

typedef struct {
    bool use_24h;
    bool show_day;
    bool show_battery;
    bool show_ampm;
    bool show_bt_alert;
    uint8_t flick_mode;
    uint8_t weather_pill_mode;
    uint8_t theme_id;
    bool auto_day_night;
    uint8_t night_theme_id;
} PebblescopeSettings;

#ifdef PBL_COLOR
typedef struct {
    uint8_t dial;
    uint8_t rib;
    uint8_t primary;
    uint8_t minor_tick;
    uint8_t hand;
    uint8_t pivot_outer;
    uint8_t pivot_inner;
    uint8_t pill_bg;
    uint8_t pill_fg;
    uint8_t bezel_outer;
    uint8_t bezel_mid;
    uint8_t window_bg;
    uint8_t window_text;
    uint8_t peek_text;
} PebblescopeTheme;

static const PebblescopeTheme s_themes[THEME_COUNT] = {
    // 0: Vintage Mint (Electric Mint & Crimson - tuned for e-paper pop)
    {
        .dial        = GColorMediumSpringGreenARGB8,
        .rib         = GColorMintGreenARGB8,
        .primary     = GColorBlackARGB8,
        .minor_tick  = GColorOrangeARGB8,
        .hand        = GColorDarkCandyAppleRedARGB8,
        .pivot_outer = GColorBlackARGB8,
        .pivot_inner = GColorDarkGrayARGB8,
        .pill_bg     = GColorBlackARGB8,
        .pill_fg     = GColorWhiteARGB8,
        .bezel_outer = GColorBlackARGB8,
        .bezel_mid   = GColorLightGrayARGB8,
        .window_bg   = GColorWhiteARGB8,
        .window_text = GColorBlackARGB8,
        .peek_text   = GColorMidnightGreenARGB8
    },
    // 1: Classic Panda (High Contrast Light)
    {
        .dial        = GColorWhiteARGB8,
        .rib         = GColorLightGrayARGB8,
        .primary     = GColorBlackARGB8,
        .minor_tick  = GColorDarkGrayARGB8,
        .hand        = GColorRedARGB8,
        .pivot_outer = GColorBlackARGB8,
        .pivot_inner = GColorLightGrayARGB8,
        .pill_bg     = GColorBlackARGB8,
        .pill_fg     = GColorWhiteARGB8,
        .bezel_outer = GColorBlackARGB8,
        .bezel_mid   = GColorLightGrayARGB8,
        .window_bg   = GColorWhiteARGB8,
        .window_text = GColorBlackARGB8,
        .peek_text   = GColorBlackARGB8
    },
    // 2: Stealth Night (High Contrast Dark)
    {
        .dial        = GColorBlackARGB8,
        .rib         = GColorDarkGrayARGB8,
        .primary     = GColorWhiteARGB8,
        .minor_tick  = GColorChromeYellowARGB8,
        .hand        = GColorOrangeARGB8,
        .pivot_outer = GColorWhiteARGB8,
        .pivot_inner = GColorBlackARGB8,
        .pill_bg     = GColorDarkGrayARGB8,
        .pill_fg     = GColorWhiteARGB8,
        .bezel_outer = GColorLightGrayARGB8,
        .bezel_mid   = GColorDarkGrayARGB8,
        .window_bg   = GColorWhiteARGB8,
        .window_text = GColorBlackARGB8,
        .peek_text   = GColorBlackARGB8
    },
    // 3: Navy Cockpit
    {
        .dial        = GColorOxfordBlueARGB8,
        .rib         = GColorDukeBlueARGB8,
        .primary     = GColorWhiteARGB8,
        .minor_tick  = GColorPictonBlueARGB8,
        .hand        = GColorOrangeARGB8,
        .pivot_outer = GColorWhiteARGB8,
        .pivot_inner = GColorOxfordBlueARGB8,
        .pill_bg     = GColorDukeBlueARGB8,
        .pill_fg     = GColorWhiteARGB8,
        .bezel_outer = GColorLightGrayARGB8,
        .bezel_mid   = GColorDarkGrayARGB8,
        .window_bg   = GColorWhiteARGB8,
        .window_text = GColorBlackARGB8,
        .peek_text   = GColorOxfordBlueARGB8
    },
    // 4: Caution Yellow (High-Vis Racing)
    {
        .dial        = GColorPastelYellowARGB8,
        .rib         = GColorWhiteARGB8,
        .primary     = GColorBlackARGB8,
        .minor_tick  = GColorOrangeARGB8,
        .hand        = GColorRedARGB8,
        .pivot_outer = GColorBlackARGB8,
        .pivot_inner = GColorDarkGrayARGB8,
        .pill_bg     = GColorBlackARGB8,
        .pill_fg     = GColorWhiteARGB8,
        .bezel_outer = GColorDarkGrayARGB8,
        .bezel_mid   = GColorLightGrayARGB8,
        .window_bg   = GColorWhiteARGB8,
        .window_text = GColorBlackARGB8,
        .peek_text   = GColorBlackARGB8
    }
};

static inline GColor c8(uint8_t argb) {
    return (GColor8){ .argb = argb };
}
#endif

typedef struct {
    int16_t temp;
    uint8_t cond;
    bool valid;
    time_t updated_at;
    uint16_t sunrise_min;
    uint16_t sunset_min;
} PebblescopeWeather;

static PebblescopeSettings s_settings = {
    .use_24h = false,
    .show_day = true,
    .show_battery = true,
    .show_ampm = false,
    .show_bt_alert = true,
    .flick_mode = FLICK_ALL,
    .weather_pill_mode = WEATHER_PILL_ICON_TEMP,
    .theme_id = THEME_VINTAGE_MINT,
    .auto_day_night = false,
    .night_theme_id = THEME_STEALTH_NIGHT
};

static PebblescopeWeather s_weather = {
    .temp = 0,
    .cond = WCOND_NONE,
    .valid = false,
    .updated_at = 0,
    .sunrise_min = DEFAULT_SUNRISE_MIN,
    .sunset_min = DEFAULT_SUNSET_MIN
};

static Window *s_main_window;
static Layer *s_canvas_layer;

// Current displayed time & status
static int s_hour = 3;
static int s_minute = 12;
static int s_day = 26;
static int s_wday = 6; // 0=SUN..6=SAT
static int s_battery_pct = 100;
static bool s_is_charging = false;
static bool s_bt_connected = true;

// Active service subscription tracking
static bool s_accel_sub = false;
static bool s_batt_sub = false;
static bool s_bt_sub = false;

// Date window wrist-flick state
static uint8_t s_window_mode = WINDOW_DATE;
static AppTimer *s_flick_timer = NULL;

// Brief retrograde flyback animation state (runs only on hour rollover)
static AppTimer *s_flyback_timer = NULL;
static bool s_flyback_active = false;
static int s_flyback_step = 0;

// Cached layout metrics, precomputed tick geometry, and fonts
static int s_scale = 100;  // percentage relative to 144x168 basalt
static GPoint s_pivot;
static GPoint s_hour_center;
static GPoint s_tick_in[61];
static GPoint s_tick_out[61];
static GFont s_font_num;
static GFont s_font_hour;
static GFont s_font_date;
static GFont s_font_peek;
static GFont s_font_day;
static GFont s_font_ampm;

static inline int sc(int v) {
    return (v * s_scale + (v >= 0 ? 50 : -50)) / 100;
}

static inline int32_t deg10_to_trig(int32_t deg10) {
    int32_t norm = deg10 % 3600;
    if (norm < 0) norm += 3600;
    return (norm * TRIG_MAX_ANGLE) / 3600;
}

static GPoint polar_point(GPoint origin, int32_t angle, int radius) {
    return GPoint(
        origin.x + (sin_lookup(angle) * radius) / TRIG_MAX_RATIO,
        origin.y - (cos_lookup(angle) * radius) / TRIG_MAX_RATIO
    );
}

static void init_layout(GRect bounds) {
    int sx = (bounds.size.w * 100) / 144;
    int sy = (bounds.size.h * 100) / 168;
    s_scale = (sx < sy) ? sx : sy;

    int cx = bounds.origin.x + bounds.size.w / 2;
    int cy = bounds.origin.y + bounds.size.h / 2;

    s_pivot = GPoint(cx, cy - sc(6));
    s_hour_center = GPoint(cx, cy + sc(49));

    // Precompute all 61 tick endpoints along the stadium bezel contour
    int d_in_major = sc(32);
    int d_in_minor = sc(36);
    for (int m = 0; m <= 60; m++) {
        int32_t deg10 = RETRO_START_DEG10 + m * 45;
        int32_t abs_deg10 = (deg10 < 0) ? -deg10 : deg10;
        int32_t angle = deg10_to_trig(deg10);

        int d_in;
        int tick_len;
        if (m % 10 == 0) {
            d_in = d_in_major;
            tick_len = sc(15);
        } else if (m % 5 == 0) {
            d_in = d_in_major;
            tick_len = sc(13);
        } else {
            d_in = d_in_minor;
            tick_len = sc(8);
        }

        int r_in = d_in;
        if (abs_deg10 > 900) {
            int32_t s = sin_lookup(deg10_to_trig(abs_deg10));
            if (s > 0) {
                r_in = (int)(((int32_t)d_in * TRIG_MAX_RATIO + s / 2) / s);
            }
        }
        int r_out = r_in + tick_len;

        s_tick_in[m] = polar_point(s_pivot, angle, r_in);
        s_tick_out[m] = polar_point(s_pivot, angle, r_out);
    }

    // Cache system fonts for the active scale
    bool large = (s_scale >= 125);
    s_font_num  = fonts_get_system_font(large ? FONT_KEY_GOTHIC_24_BOLD : FONT_KEY_GOTHIC_18_BOLD);
    s_font_hour = fonts_get_system_font(large ? FONT_KEY_LECO_32_BOLD_NUMBERS : FONT_KEY_GOTHIC_28_BOLD);
    s_font_date = fonts_get_system_font(large ? FONT_KEY_GOTHIC_24_BOLD : FONT_KEY_GOTHIC_18_BOLD);
    s_font_peek = fonts_get_system_font(large ? FONT_KEY_GOTHIC_18_BOLD : FONT_KEY_GOTHIC_14_BOLD);
    s_font_day  = fonts_get_system_font(large ? FONT_KEY_GOTHIC_18_BOLD : FONT_KEY_GOTHIC_14_BOLD);
    s_font_ampm = fonts_get_system_font(FONT_KEY_GOTHIC_14_BOLD);
}

static bool weather_is_fresh(void) {
    if (!s_weather.valid) return false;
    time_t age = time(NULL) - s_weather.updated_at;
    return (age >= 0 && age <= WEATHER_MAX_AGE_SEC);
}

static int get_today_steps(void) {
#if defined(PBL_HEALTH)
    HealthMetric metric = HealthMetricStepCount;
    time_t start = time_start_of_today();
    time_t end = time(NULL);
    HealthServiceAccessibilityMask mask = health_service_metric_accessible(metric, start, end);
    if (mask & HealthServiceAccessibilityMaskAvailable) {
        return (int)health_service_sum_today(metric);
    }
#endif
    return 0;
}

// ============================================================================
// DRAWING FUNCTIONS
// ============================================================================

#ifdef PBL_COLOR
static const PebblescopeTheme *get_theme(void) {
    uint8_t id = s_settings.theme_id;
    if (s_settings.auto_day_night) {
        int now_min = s_hour * 60 + s_minute;
        int sr = (int)s_weather.sunrise_min;
        int ss = (int)s_weather.sunset_min;
        bool is_day = (sr < ss) ? (now_min >= sr && now_min < ss)
                                : (now_min >= sr || now_min < ss);
        id = is_day ? s_settings.theme_id : s_settings.night_theme_id;
    }
    if (id >= THEME_COUNT) id = THEME_VINTAGE_MINT;
    return &s_themes[id];
}
#endif

static void draw_dial_background(GContext *ctx, GRect bounds) {
#ifdef PBL_COLOR
    GColor dial_color = c8(get_theme()->dial);
#else
    GColor dial_color = GColorWhite;
#endif
    graphics_context_set_fill_color(ctx, dial_color);
    graphics_fill_rect(ctx, bounds, 0, GCornerNone);
}

static void draw_stadium_arch(GContext *ctx) {
#ifdef PBL_COLOR
    const PebblescopeTheme *th = get_theme();
    GColor line_color = c8(th->primary);
    GColor dial_color = c8(th->dial);
    GColor rib_color = c8(th->rib);
#else
    GColor line_color = GColorBlack;
    GColor dial_color = GColorWhite;
    GColor rib_color = GColorWhite;
#endif

    int r_outer = sc(28);
    int stroke = (s_scale >= 125) ? 3 : 2;
    int gap = sc(3);
    int r_inner = r_outer - stroke - gap;

    int top_y = s_pivot.y - r_outer;
    int bot_y = s_hour_center.y + r_outer;
    int full_h = bot_y - top_y;

    // 1. Outer stadium ring
    GRect outer_rect = GRect(s_pivot.x - r_outer, top_y, r_outer * 2, full_h);
    graphics_context_set_fill_color(ctx, line_color);
    graphics_fill_rect(ctx, outer_rect, r_outer, GCornersAll);

    int r1 = r_outer - stroke;
    GRect outer_hole = GRect(s_pivot.x - r1, top_y + stroke, r1 * 2, full_h - stroke * 2);
    graphics_context_set_fill_color(ctx, dial_color);
    graphics_fill_rect(ctx, outer_hole, r1, GCornersAll);

    // 2. Inner stadium ring
    int off = r_outer - r_inner;
    GRect inner_rect = GRect(s_pivot.x - r_inner, top_y + off, r_inner * 2, full_h - off * 2);
    graphics_context_set_fill_color(ctx, line_color);
    graphics_fill_rect(ctx, inner_rect, r_inner, GCornersAll);

    int r2 = r_inner - stroke;
    GRect inner_hole = GRect(s_pivot.x - r2, top_y + off + stroke, r2 * 2, full_h - (off + stroke) * 2);
    graphics_context_set_fill_color(ctx, dial_color);
    graphics_fill_rect(ctx, inner_hole, r2, GCornersAll);

    // 3. Subtle symmetrical vertical pinstripes inside the center stadium
#ifdef PBL_COLOR
    graphics_context_set_stroke_color(ctx, rib_color);
    graphics_context_set_stroke_width(ctx, 1);
    int y_start = s_pivot.y - r2 + sc(6);
    int y_end = s_hour_center.y - sc(18);
    const int stripe_offsets[4] = {-13, -6, 6, 13};
    for (int i = 0; i < 4; i++) {
        int x = s_pivot.x + sc(stripe_offsets[i]);
        graphics_draw_line(ctx, GPoint(x, y_start), GPoint(x, y_end));
    }
#else
    (void)rib_color;
#endif
}

static void draw_date_window(GContext *ctx) {
#ifdef PBL_COLOR
    const PebblescopeTheme *th = get_theme();
    GColor outer_border = (s_window_mode == WINDOW_DATE) ? c8(th->bezel_outer) : GColorOrange;
    GColor inner_bevel = c8(th->bezel_mid);
    GColor window_bg = c8(th->window_bg);
    GColor text_color = (s_window_mode == WINDOW_DATE) ? c8(th->window_text) : c8(th->peek_text);
#else
    GColor outer_border = GColorBlack;
    GColor inner_bevel = GColorBlack;
    GColor window_bg = GColorWhite;
    GColor text_color = GColorBlack;
#endif

    int win_w = sc(34);
    int win_h = sc(20);
    int win_cx = s_pivot.x;
    int win_cy = s_pivot.y + sc(22);
    int rad = sc(3);

    // Recessed rectangular aperture (border accents orange during wrist-flick peek)
    GRect outer_rect = GRect(win_cx - win_w / 2, win_cy - win_h / 2, win_w, win_h);
    graphics_context_set_fill_color(ctx, outer_border);
    graphics_fill_rect(ctx, outer_rect, rad, GCornersAll);

    GRect mid_rect = GRect(outer_rect.origin.x + 1, outer_rect.origin.y + 1,
                           win_w - 2, win_h - 2);
    graphics_context_set_fill_color(ctx, inner_bevel);
    graphics_fill_rect(ctx, mid_rect, (rad > 1) ? rad - 1 : 0, GCornersAll);

    GRect inner_rect = GRect(outer_rect.origin.x + 2, outer_rect.origin.y + 2,
                             win_w - 4, win_h - 4);
    graphics_context_set_fill_color(ctx, window_bg);
    graphics_fill_rect(ctx, inner_rect, (rad > 2) ? rad - 2 : 0, GCornersAll);

    static char win_buf[16];
    GFont win_font;
    int text_h;
    int y_off;

    if (s_window_mode == WINDOW_WEATHER) {
        if (weather_is_fresh()) {
            snprintf(win_buf, sizeof(win_buf), "%d\xC2\xB0", (int)s_weather.temp);
        } else {
            snprintf(win_buf, sizeof(win_buf), "--\xC2\xB0");
        }
        win_font = s_font_peek;
        text_h = (s_scale >= 125) ? 22 : 16;
        y_off = (s_scale >= 125) ? 12 : 9;
    } else if (s_window_mode == WINDOW_BATTERY) {
        snprintf(win_buf, sizeof(win_buf), "%d%%", s_battery_pct);
        win_font = s_font_peek;
        text_h = (s_scale >= 125) ? 22 : 16;
        y_off = (s_scale >= 125) ? 12 : 9;
#ifdef PBL_COLOR
        if (s_battery_pct <= 20) text_color = GColorRed;
#endif
    } else if (s_window_mode == WINDOW_STEPS) {
        int steps = get_today_steps();
        if (steps >= 10000) {
            snprintf(win_buf, sizeof(win_buf), "%dk", steps / 1000);
        } else if (steps >= 1000) {
            snprintf(win_buf, sizeof(win_buf), "%d.%dk", steps / 1000, (steps % 1000) / 100);
        } else {
            snprintf(win_buf, sizeof(win_buf), "%d", steps);
        }
        win_font = s_font_peek;
        text_h = (s_scale >= 125) ? 22 : 16;
        y_off = (s_scale >= 125) ? 12 : 9;
    } else {
        snprintf(win_buf, sizeof(win_buf), "%d", s_day);
        win_font = s_font_date;
        text_h = (s_scale >= 125) ? 28 : 22;
        y_off = (s_scale >= 125) ? 16 : 12;
    }

    graphics_context_set_text_color(ctx, text_color);
    graphics_draw_text(
        ctx,
        win_buf,
        win_font,
        GRect(win_cx - win_w / 2, win_cy - y_off, win_w, text_h),
        GTextOverflowModeTrailingEllipsis,
        GTextAlignmentCenter,
        NULL
    );
}

static void draw_minute_scale(GContext *ctx) {
#ifdef PBL_COLOR
    const PebblescopeTheme *th = get_theme();
    GColor major_color = c8(th->primary);
    GColor minor_color = c8(th->minor_tick);
#else
    GColor major_color = GColorBlack;
    GColor minor_color = GColorBlack;
#endif

    // Draw precomputed ticks with zero per-frame trigonometry or division
    for (int m = 0; m <= 60; m++) {
        int width;
        if (m % 10 == 0) {
            width = (s_scale >= 125) ? 3 : 2;
            graphics_context_set_stroke_color(ctx, major_color);
        } else if (m % 5 == 0) {
            width = (s_scale >= 125) ? 2 : 1;
            graphics_context_set_stroke_color(ctx, major_color);
        } else {
            width = 1;
            graphics_context_set_stroke_color(ctx, minor_color);
        }

        graphics_context_set_stroke_width(ctx, width);
        graphics_draw_line(ctx, s_tick_in[m], s_tick_out[m]);
    }

    // Draw the 7 major minute numerals (00, 10, 20, 30, 40, 50, 60) tightly framed around ticks
    static const char *labels[7] = {"00", "10", "20", "30", "40", "50", "60"};
    const int dx_tbl[7] = {-57, -60, -45,   0,  45,  60,  57};
    const int dy_tbl[7] = { 49,   0, -48, -63, -48,   0,  49};

    int box_w = sc(26);
    int box_h = (s_scale >= 125) ? 28 : 22;
    int text_y_nudge = (s_scale >= 125) ? 16 : 12;

    graphics_context_set_text_color(ctx, major_color);
    for (int i = 0; i < 7; i++) {
        int lx = s_pivot.x + sc(dx_tbl[i]) - box_w / 2;
        int ly = s_pivot.y + sc(dy_tbl[i]) - text_y_nudge;
        graphics_draw_text(
            ctx,
            labels[i],
            s_font_num,
            GRect(lx, ly, box_w, box_h),
            GTextOverflowModeTrailingEllipsis,
            GTextAlignmentCenter,
            NULL
        );
    }
}

static void draw_mini_cloud(GContext *ctx, int cx, int cy, GColor col) {
    graphics_context_set_fill_color(ctx, col);
    graphics_fill_circle(ctx, GPoint(cx - sc(2), cy + sc(1)), sc(2));
    graphics_fill_circle(ctx, GPoint(cx, cy - sc(1)), sc(2));
    graphics_fill_circle(ctx, GPoint(cx + sc(2), cy + sc(1)), sc(2));
    graphics_fill_rect(ctx, GRect(cx - sc(3), cy + sc(1), sc(7), sc(2)), 0, GCornerNone);
}

static void draw_weather_icon(GContext *ctx, int cx, int cy, uint8_t cond) {
#ifdef PBL_COLOR
    GColor sun_col = GColorChromeYellow;
    GColor cloud_col = GColorWhite;
    GColor rain_col = GColorCeleste;
    GColor bolt_col = GColorYellow;
#else
    GColor sun_col = GColorWhite;
    GColor cloud_col = GColorWhite;
    GColor rain_col = GColorWhite;
    GColor bolt_col = GColorWhite;
#endif

    switch (cond) {
        case WCOND_SUN:
            graphics_context_set_fill_color(ctx, sun_col);
            graphics_fill_circle(ctx, GPoint(cx, cy), sc(2));
            graphics_context_set_stroke_color(ctx, sun_col);
            graphics_context_set_stroke_width(ctx, 1);
            graphics_draw_line(ctx, GPoint(cx, cy - sc(4)), GPoint(cx, cy - sc(3)));
            graphics_draw_line(ctx, GPoint(cx, cy + sc(3)), GPoint(cx, cy + sc(4)));
            graphics_draw_line(ctx, GPoint(cx - sc(4), cy), GPoint(cx - sc(3), cy));
            graphics_draw_line(ctx, GPoint(cx + sc(3), cy), GPoint(cx + sc(4), cy));
            break;
        case WCOND_PARTLY:
            graphics_context_set_fill_color(ctx, sun_col);
            graphics_fill_circle(ctx, GPoint(cx + sc(2), cy - sc(2)), sc(2));
            draw_mini_cloud(ctx, cx - sc(1), cy + sc(1), cloud_col);
            break;
        case WCOND_CLOUD:
            draw_mini_cloud(ctx, cx, cy, cloud_col);
            break;
        case WCOND_RAIN:
            draw_mini_cloud(ctx, cx, cy - sc(2), cloud_col);
            graphics_context_set_stroke_color(ctx, rain_col);
            graphics_context_set_stroke_width(ctx, 1);
            graphics_draw_line(ctx, GPoint(cx - sc(2), cy + sc(3)), GPoint(cx - sc(3), cy + sc(4)));
            graphics_draw_line(ctx, GPoint(cx + sc(1), cy + sc(3)), GPoint(cx, cy + sc(4)));
            break;
        case WCOND_SNOW:
            draw_mini_cloud(ctx, cx, cy - sc(2), cloud_col);
            graphics_context_set_fill_color(ctx, cloud_col);
            graphics_fill_circle(ctx, GPoint(cx - sc(2), cy + sc(4)), 1);
            graphics_fill_circle(ctx, GPoint(cx + sc(2), cy + sc(4)), 1);
            break;
        case WCOND_STORM:
            draw_mini_cloud(ctx, cx, cy - sc(1), cloud_col);
            graphics_context_set_stroke_color(ctx, bolt_col);
            graphics_context_set_stroke_width(ctx, 1);
            graphics_draw_line(ctx, GPoint(cx + sc(1), cy + sc(2)), GPoint(cx - sc(1), cy + sc(3)));
            graphics_draw_line(ctx, GPoint(cx - sc(1), cy + sc(3)), GPoint(cx + sc(1), cy + sc(5)));
            break;
        default:
            break;
    }
}

static void draw_complications(GContext *ctx, GRect bounds) {
#ifdef PBL_COLOR
    const PebblescopeTheme *th = get_theme();
    GColor fg = c8(th->primary);
    GColor pill_bg = c8(th->pill_bg);
    GColor pill_fg = c8(th->pill_fg);
    GColor alert = GColorOrange;
    GColor low_bat = GColorRed;
#else
    GColor fg = GColorBlack;
    GColor pill_bg = GColorBlack;
    GColor pill_fg = GColorWhite;
    GColor alert = GColorBlack;
    GColor low_bat = GColorBlack;
#endif

    // 1. Bottom-Left: Day of Week (SAT)
    if (s_settings.show_day) {
        static const char *wdays[7] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
        int idx = (s_wday >= 0 && s_wday < 7) ? s_wday : 0;
        int box_h = (s_scale >= 125) ? 22 : 16;
        int y = bounds.origin.y + bounds.size.h - box_h - sc(3);
        graphics_context_set_text_color(ctx, fg);
        graphics_draw_text(
            ctx,
            wdays[idx],
            s_font_day,
            GRect(bounds.origin.x + sc(5), y, sc(36), box_h),
            GTextOverflowModeTrailingEllipsis,
            GTextAlignmentLeft,
            NULL
        );
    }

    // 2. Bottom-Right: 4-Segment Retro Battery Gauge
    if (s_settings.show_battery) {
        int bw = sc(22);
        int bh = sc(10);
        int nub_w = sc(2);
        int bx = bounds.origin.x + bounds.size.w - bw - nub_w - sc(6);
        int by = bounds.origin.y + bounds.size.h - bh - sc(6);

        graphics_context_set_stroke_color(ctx, fg);
        graphics_context_set_stroke_width(ctx, 1);
        graphics_draw_rect(ctx, GRect(bx, by, bw, bh));

        graphics_context_set_fill_color(ctx, fg);
        graphics_fill_rect(ctx, GRect(bx + bw, by + sc(3), nub_w, bh - sc(6)), 0, GCornerNone);

        int segs = (s_battery_pct + 12) / 25;
        if (segs < 1 && s_battery_pct > 0) segs = 1;
        if (segs > 4) segs = 4;

#ifdef PBL_COLOR
        GColor seg_col = s_is_charging ? GColorChromeYellow :
                         ((s_battery_pct <= 20) ? low_bat : ((s_battery_pct <= 35) ? alert : fg));
#else
        GColor seg_col = fg;
        (void)low_bat;
#endif
        graphics_context_set_fill_color(ctx, seg_col);

        int inner_w = bw - 4;
        int seg_gap = 1;
        int seg_w = (inner_w - seg_gap * 3) / 4;
        for (int i = 0; i < segs; i++) {
            int sx = bx + 2 + i * (seg_w + seg_gap);
            graphics_fill_rect(ctx, GRect(sx, by + 2, seg_w, bh - 4), 0, GCornerNone);
        }
    }

    // Shared symmetric top-pill geometry (AM/PM left & Weather right match exactly)
    bool bt_alert_active = s_settings.show_bt_alert && !s_bt_connected;
    bool weather_visible = !bt_alert_active &&
                           (s_settings.weather_pill_mode != WEATHER_PILL_OFF) &&
                           weather_is_fresh();
    bool weather_icon = weather_visible &&
                        (s_settings.weather_pill_mode == WEATHER_PILL_ICON_TEMP) &&
                        (s_weather.cond != WCOND_NONE);
    bool weather_wide = weather_visible && (s_weather.temp >= 100 || s_weather.temp <= -10);

    int pill_h = sc(15);
    if (pill_h < 15) pill_h = 15;
    int min_pw;
    int pill_w;
    if (weather_icon) {
        min_pw = weather_wide ? 45 : 38;
        pill_w = weather_wide ? sc(45) : sc(38);
    } else if (weather_visible) {
        min_pw = weather_wide ? 33 : 28;
        pill_w = weather_wide ? sc(33) : sc(28);
    } else {
        min_pw = 28;
        pill_w = sc(28);
    }
    if (pill_w < min_pw) pill_w = min_pw;

    int pill_y = bounds.origin.y + sc(3);
    int pill_inset = sc(4);
    int pill_rad = sc(3);
    int pill_y_adj = (s_scale >= 125) ? 0 : -2;

    // 3. Top-Left: AM/PM Pill (only in 12-hour mode when enabled)
    if (s_settings.show_ampm && !s_settings.use_24h) {
        int px = bounds.origin.x + pill_inset;
        graphics_context_set_fill_color(ctx, pill_bg);
        graphics_fill_rect(ctx, GRect(px, pill_y, pill_w, pill_h), pill_rad, GCornersAll);

        graphics_context_set_text_color(ctx, pill_fg);
        graphics_draw_text(
            ctx,
            (s_hour >= 12) ? "PM" : "AM",
            s_font_ampm,
            GRect(px, pill_y + pill_y_adj, pill_w, pill_h + 2),
            GTextOverflowModeTrailingEllipsis,
            GTextAlignmentCenter,
            NULL
        );
    }

    // 4. Top-Right: Bluetooth Disconnect Alert Dot takes priority and hides Weather Pill
    if (bt_alert_active) {
        GPoint dot = GPoint(bounds.origin.x + bounds.size.w - sc(10), bounds.origin.y + sc(10));
        graphics_context_set_fill_color(ctx, fg);
        graphics_fill_circle(ctx, dot, sc(5));
        graphics_context_set_fill_color(ctx, alert);
        graphics_fill_circle(ctx, dot, sc(4));
    } else if (weather_visible) {
        static char tbuf[12];
        snprintf(tbuf, sizeof(tbuf), "%d\xC2\xB0", (int)s_weather.temp);
        int px = bounds.origin.x + bounds.size.w - pill_w - pill_inset;

        graphics_context_set_fill_color(ctx, pill_bg);
        graphics_fill_rect(ctx, GRect(px, pill_y, pill_w, pill_h), pill_rad, GCornersAll);

        int tx = px;
        int tw = pill_w;
        if (weather_icon) {
            int icon_off = (sc(7) < 7) ? 7 : sc(7);
            int text_off = (sc(13) < 13) ? 13 : sc(13);
            draw_weather_icon(ctx, px + icon_off, pill_y + pill_h / 2, s_weather.cond);
            tx = px + text_off;
            tw = pill_w - text_off;
        }
        graphics_context_set_text_color(ctx, pill_fg);
        graphics_draw_text(
            ctx,
            tbuf,
            s_font_ampm,
            GRect(tx, pill_y + pill_y_adj, tw, pill_h + 2),
            GTextOverflowModeTrailingEllipsis,
            GTextAlignmentCenter,
            NULL
        );
    }
}

static void draw_hour_porthole(GContext *ctx) {
#ifdef PBL_COLOR
    const PebblescopeTheme *th = get_theme();
    GColor outer_ring = c8(th->bezel_outer);
    GColor mid_ring = c8(th->bezel_mid);
    GColor inner_rim = c8(th->bezel_outer);
    GColor window_bg = c8(th->window_bg);
    GColor text_color = c8(th->window_text);
#else
    GColor outer_ring = GColorBlack;
    GColor mid_ring = GColorWhite;
    GColor inner_rim = GColorBlack;
    GColor window_bg = GColorWhite;
    GColor text_color = GColorBlack;
#endif

    // Concentric recessed metallic bezel rings
    graphics_context_set_fill_color(ctx, outer_ring);
    graphics_fill_circle(ctx, s_hour_center, sc(20));

    graphics_context_set_fill_color(ctx, mid_ring);
    graphics_fill_circle(ctx, s_hour_center, sc(18));

    graphics_context_set_fill_color(ctx, inner_rim);
    graphics_fill_circle(ctx, s_hour_center, sc(16));

    graphics_context_set_fill_color(ctx, window_bg);
    graphics_fill_circle(ctx, s_hour_center, sc(15));

    // Format jump hour: 12-hour (1-12) by default, toggleable to 24-hour (0-23) via settings
    int display_hour = s_hour;
    if (!s_settings.use_24h) {
        display_hour = s_hour % 12;
        if (display_hour == 0) display_hour = 12;
    }

    static char hour_buf[4];
    snprintf(hour_buf, sizeof(hour_buf), "%d", display_hour);

    int box_w = sc(32);
    int box_h = (s_scale >= 125) ? 38 : 32;
    int y_off = (s_scale >= 125) ? 20 : 19;

    graphics_context_set_text_color(ctx, text_color);
    graphics_draw_text(
        ctx,
        hour_buf,
        s_font_hour,
        GRect(s_hour_center.x - box_w / 2, s_hour_center.y - y_off, box_w, box_h),
        GTextOverflowModeTrailingEllipsis,
        GTextAlignmentCenter,
        NULL
    );
}

static void draw_minute_hand(GContext *ctx) {
    int32_t deg10;
    if (s_flyback_active) {
        // Sweep back from +135.0 deg (60) to -135.0 deg (00)
        deg10 = (RETRO_START_DEG10 + RETRO_SPAN_DEG10) -
                (RETRO_SPAN_DEG10 * s_flyback_step) / FLYBACK_STEPS;
    } else {
        deg10 = RETRO_START_DEG10 + s_minute * 45;
    }

    int32_t angle = deg10_to_trig(deg10);
    int32_t tail_angle = deg10_to_trig(deg10 + 1800);

    // Stop tip cleanly at the outer edge of minor ticks while clearing numerals
    GPoint tip = polar_point(s_pivot, angle, sc(46));
    GPoint tail = polar_point(s_pivot, tail_angle, sc(9));

    // Bold baton hand using thick anti-aliased stroke
#ifdef PBL_COLOR
    const PebblescopeTheme *th = get_theme();
    graphics_context_set_stroke_color(ctx, c8(th->hand));
#else
    graphics_context_set_stroke_color(ctx, GColorBlack);
#endif
    graphics_context_set_stroke_width(ctx, (s_scale >= 125) ? 6 : 4);
    graphics_draw_line(ctx, tail, tip);

    // Center pivot cap
#ifdef PBL_COLOR
    graphics_context_set_fill_color(ctx, c8(th->pivot_outer));
    graphics_fill_circle(ctx, s_pivot, sc(5));
    graphics_context_set_fill_color(ctx, c8(th->pivot_inner));
    graphics_fill_circle(ctx, s_pivot, sc(1));
#else
    graphics_context_set_fill_color(ctx, GColorBlack);
    graphics_fill_circle(ctx, s_pivot, sc(5));
#endif
}

// ============================================================================
// LAYER UPDATE, TIMERS, & EVENT HANDLERS
// ============================================================================

static void canvas_update_proc(Layer *layer, GContext *ctx) {
    GRect bounds = layer_get_bounds(layer);
    GRect ubounds = s_main_window
                        ? layer_get_unobstructed_bounds(window_get_root_layer(s_main_window))
                        : bounds;

    draw_dial_background(ctx, bounds);
    draw_stadium_arch(ctx);
    draw_minute_scale(ctx);
    draw_complications(ctx, ubounds);
    draw_date_window(ctx);
    draw_hour_porthole(ctx);
    draw_minute_hand(ctx);
}

static void flyback_timer_callback(void *context) {
    s_flyback_timer = NULL;
    s_flyback_step++;
    if (s_flyback_step >= FLYBACK_STEPS) {
        s_flyback_active = false;
        s_flyback_step = 0;
    } else {
        s_flyback_timer = app_timer_register(FLYBACK_MS, flyback_timer_callback, NULL);
    }
    if (s_canvas_layer) {
        layer_mark_dirty(s_canvas_layer);
    }
}

static void start_flyback_animation(void) {
    if (s_flyback_timer) {
        app_timer_cancel(s_flyback_timer);
        s_flyback_timer = NULL;
    }
    s_flyback_active = true;
    s_flyback_step = 0;
    s_flyback_timer = app_timer_register(FLYBACK_MS, flyback_timer_callback, NULL);
}

static void flick_revert_callback(void *context) {
    s_flick_timer = NULL;
    s_window_mode = WINDOW_DATE;
    if (s_canvas_layer) {
        layer_mark_dirty(s_canvas_layer);
    }
}

static void tap_handler(AccelAxisType axis, int32_t direction) {
    (void)axis;
    (void)direction;

    if (s_settings.flick_mode == FLICK_OFF) return;

    if (s_settings.flick_mode == FLICK_BATTERY_ONLY) {
        s_window_mode = (s_window_mode == WINDOW_DATE) ? WINDOW_BATTERY : WINDOW_DATE;
    } else if (s_settings.flick_mode == FLICK_STEPS_ONLY) {
        s_window_mode = (s_window_mode == WINDOW_DATE) ? WINDOW_STEPS : WINDOW_DATE;
    } else if (s_settings.flick_mode == FLICK_WEATHER_ONLY) {
        s_window_mode = (s_window_mode == WINDOW_DATE) ? WINDOW_WEATHER : WINDOW_DATE;
    } else if (s_settings.flick_mode == FLICK_ALL) {
        // FLICK_ALL: cycle Date -> Weather -> Battery -> Steps -> Date
        if (s_window_mode == WINDOW_DATE) {
            s_window_mode = WINDOW_WEATHER;
        } else if (s_window_mode == WINDOW_WEATHER) {
            s_window_mode = WINDOW_BATTERY;
        } else if (s_window_mode == WINDOW_BATTERY) {
            s_window_mode = WINDOW_STEPS;
        } else {
            s_window_mode = WINDOW_DATE;
        }
    } else {
        // FLICK_BOTH: cycle Date -> Battery -> Steps -> Date
        if (s_window_mode == WINDOW_DATE) {
            s_window_mode = WINDOW_BATTERY;
        } else if (s_window_mode == WINDOW_BATTERY) {
            s_window_mode = WINDOW_STEPS;
        } else {
            s_window_mode = WINDOW_DATE;
        }
    }

    if (s_flick_timer) {
        app_timer_cancel(s_flick_timer);
        s_flick_timer = NULL;
    }
    if (s_window_mode != WINDOW_DATE) {
        BatteryChargeState bstate = battery_state_service_peek();
        s_battery_pct = bstate.charge_percent;
        s_is_charging = bstate.is_charging;
        s_flick_timer = app_timer_register(FLICK_REVERT_MS, flick_revert_callback, NULL);
    }

    if (s_canvas_layer) {
        layer_mark_dirty(s_canvas_layer);
    }
}

static void battery_callback(BatteryChargeState state) {
    bool changed = (s_battery_pct != state.charge_percent) || (s_is_charging != state.is_charging);
    s_battery_pct = state.charge_percent;
    s_is_charging = state.is_charging;
    if (changed && s_canvas_layer && (s_settings.show_battery || s_window_mode == WINDOW_BATTERY)) {
        layer_mark_dirty(s_canvas_layer);
    }
}

static void bt_callback(bool connected) {
    bool was_connected = s_bt_connected;
    s_bt_connected = connected;
    if (was_connected && !connected && s_settings.show_bt_alert && !quiet_time_is_active()) {
        vibes_double_pulse();
    }
    if (was_connected != connected && s_settings.show_bt_alert && s_canvas_layer) {
        layer_mark_dirty(s_canvas_layer);
    }
}

static void sync_service_subscriptions(void) {
    bool need_accel = (s_settings.flick_mode != FLICK_OFF);
    if (need_accel && !s_accel_sub) {
        accel_tap_service_subscribe(tap_handler);
        s_accel_sub = true;
    } else if (!need_accel && s_accel_sub) {
        accel_tap_service_unsubscribe();
        s_accel_sub = false;
    }

    bool need_batt = s_settings.show_battery ||
                     s_settings.flick_mode == FLICK_BATTERY_ONLY ||
                     s_settings.flick_mode == FLICK_BOTH ||
                     s_settings.flick_mode == FLICK_ALL;
    if (need_batt && !s_batt_sub) {
        BatteryChargeState bstate = battery_state_service_peek();
        s_battery_pct = bstate.charge_percent;
        s_is_charging = bstate.is_charging;
        battery_state_service_subscribe(battery_callback);
        s_batt_sub = true;
    } else if (!need_batt && s_batt_sub) {
        battery_state_service_unsubscribe();
        s_batt_sub = false;
    }

    bool need_bt = s_settings.show_bt_alert;
    if (need_bt && !s_bt_sub) {
        s_bt_connected = connection_service_peek_pebble_app_connection();
        connection_service_subscribe((ConnectionHandlers) {
            .pebble_app_connection_handler = bt_callback
        });
        s_bt_sub = true;
    } else if (!need_bt && s_bt_sub) {
        connection_service_unsubscribe();
        s_bt_sub = false;
    }
}

static void unobstructed_change(AnimationProgress progress, void *context) {
    (void)progress;
    (void)context;
    if (!s_main_window || !s_canvas_layer) return;
    GRect ubounds = layer_get_unobstructed_bounds(window_get_root_layer(s_main_window));
    init_layout(ubounds);
    layer_mark_dirty(s_canvas_layer);
}

static void unobstructed_did_change(void *context) {
    (void)context;
    if (!s_main_window || !s_canvas_layer) return;
    GRect ubounds = layer_get_unobstructed_bounds(window_get_root_layer(s_main_window));
    init_layout(ubounds);
    layer_mark_dirty(s_canvas_layer);
}

static void update_time(struct tm *tick_time, bool allow_flyback) {
    if (!tick_time) return;

    int prev_min = s_minute;
    s_hour = tick_time->tm_hour;
    s_minute = tick_time->tm_min;
    s_day = tick_time->tm_mday;
    s_wday = tick_time->tm_wday;

    if (allow_flyback && prev_min == 59 && s_minute == 0) {
        start_flyback_animation();
    }

    if (s_canvas_layer) {
        layer_mark_dirty(s_canvas_layer);
    }
}

static void tick_handler(struct tm *tick_time, TimeUnits units_changed) {
    update_time(tick_time, true);
}

static void inbox_received_callback(DictionaryIterator *iterator, void *context) {
    (void)context;
    bool settings_changed = false;
    bool weather_changed = false;
    Tuple *t;

    if ((t = dict_find(iterator, MESSAGE_KEY_THEME_ID))) {
        int32_t id = t->value->int32;
        s_settings.theme_id = (id >= 0 && id < THEME_COUNT) ? (uint8_t)id : THEME_VINTAGE_MINT;
        settings_changed = true;
    }
    if ((t = dict_find(iterator, MESSAGE_KEY_AUTO_DAY_NIGHT))) {
        s_settings.auto_day_night = (t->value->int32 != 0);
        settings_changed = true;
    }
    if ((t = dict_find(iterator, MESSAGE_KEY_NIGHT_THEME_ID))) {
        int32_t nid = t->value->int32;
        s_settings.night_theme_id = (nid >= 0 && nid < THEME_COUNT) ? (uint8_t)nid : THEME_STEALTH_NIGHT;
        settings_changed = true;
    }
    if ((t = dict_find(iterator, MESSAGE_KEY_HOUR_FORMAT_24H))) {
        s_settings.use_24h = (t->value->int32 != 0);
        settings_changed = true;
    }
    if ((t = dict_find(iterator, MESSAGE_KEY_SHOW_DAY))) {
        s_settings.show_day = (t->value->int32 != 0);
        settings_changed = true;
    }
    if ((t = dict_find(iterator, MESSAGE_KEY_SHOW_BATTERY))) {
        s_settings.show_battery = (t->value->int32 != 0);
        settings_changed = true;
    }
    if ((t = dict_find(iterator, MESSAGE_KEY_SHOW_AMPM))) {
        s_settings.show_ampm = (t->value->int32 != 0);
        settings_changed = true;
    }
    if ((t = dict_find(iterator, MESSAGE_KEY_SHOW_BT_ALERT))) {
        s_settings.show_bt_alert = (t->value->int32 != 0);
        settings_changed = true;
    }
    if ((t = dict_find(iterator, MESSAGE_KEY_WEATHER_PILL_MODE))) {
        s_settings.weather_pill_mode = (uint8_t)t->value->int32;
        settings_changed = true;
    }
    if ((t = dict_find(iterator, MESSAGE_KEY_FLICK_MODE))) {
        uint8_t new_mode = (uint8_t)t->value->int32;
        if (new_mode != s_settings.flick_mode) {
            s_settings.flick_mode = new_mode;
            if (s_flick_timer) {
                app_timer_cancel(s_flick_timer);
                s_flick_timer = NULL;
            }
            s_window_mode = WINDOW_DATE;
        }
        settings_changed = true;
    }

    if ((t = dict_find(iterator, MESSAGE_KEY_WEATHER_TEMP))) {
        s_weather.temp = (int16_t)t->value->int32;
        s_weather.valid = true;
        s_weather.updated_at = time(NULL);
        weather_changed = true;
    }
    if ((t = dict_find(iterator, MESSAGE_KEY_WEATHER_COND))) {
        s_weather.cond = (uint8_t)t->value->int32;
        weather_changed = true;
    }
    if ((t = dict_find(iterator, MESSAGE_KEY_SUNRISE_MIN))) {
        int32_t sr = t->value->int32;
        if (sr >= 0 && sr <= 1439) {
            s_weather.sunrise_min = (uint16_t)sr;
            weather_changed = true;
        }
    }
    if ((t = dict_find(iterator, MESSAGE_KEY_SUNSET_MIN))) {
        int32_t ss = t->value->int32;
        if (ss >= 0 && ss <= 1439) {
            s_weather.sunset_min = (uint16_t)ss;
            weather_changed = true;
        }
    }

    if (settings_changed) {
        sync_service_subscriptions();
        persist_write_data(PERSIST_KEY_SETTINGS, &s_settings, sizeof(s_settings));
    }
    if (weather_changed) {
        persist_write_data(PERSIST_KEY_WEATHER, &s_weather, sizeof(s_weather));
    }
    if ((settings_changed || weather_changed) && s_canvas_layer) {
        layer_mark_dirty(s_canvas_layer);
    }
}

// ============================================================================
// WINDOW & APP LIFECYCLE
// ============================================================================

static void main_window_load(Window *window) {
    Layer *window_layer = window_get_root_layer(window);
    GRect bounds = layer_get_bounds(window_layer);
    GRect ubounds = layer_get_unobstructed_bounds(window_layer);

    init_layout(ubounds);

    s_canvas_layer = layer_create(bounds);
    layer_set_update_proc(s_canvas_layer, canvas_update_proc);
    layer_add_child(window_layer, s_canvas_layer);

    unobstructed_area_service_subscribe((UnobstructedAreaHandlers) {
        .change = unobstructed_change,
        .did_change = unobstructed_did_change
    }, NULL);

    time_t now = time(NULL);
    update_time(localtime(&now), false);
}

static void main_window_unload(Window *window) {
    unobstructed_area_service_unsubscribe();
    if (s_flyback_timer) {
        app_timer_cancel(s_flyback_timer);
        s_flyback_timer = NULL;
    }
    if (s_flick_timer) {
        app_timer_cancel(s_flick_timer);
        s_flick_timer = NULL;
    }
    if (s_canvas_layer) {
        layer_destroy(s_canvas_layer);
        s_canvas_layer = NULL;
    }
}

static void init(void) {
    if (persist_exists(PERSIST_KEY_SETTINGS) &&
        persist_get_size(PERSIST_KEY_SETTINGS) == (int)sizeof(s_settings)) {
        persist_read_data(PERSIST_KEY_SETTINGS, &s_settings, sizeof(s_settings));
    }
    if (persist_exists(PERSIST_KEY_WEATHER) &&
        persist_get_size(PERSIST_KEY_WEATHER) == (int)sizeof(s_weather)) {
        persist_read_data(PERSIST_KEY_WEATHER, &s_weather, sizeof(s_weather));
    }

    app_message_register_inbox_received(inbox_received_callback);
    app_message_open(256, 64);

    s_main_window = window_create();
    window_set_window_handlers(s_main_window, (WindowHandlers) {
        .load = main_window_load,
        .unload = main_window_unload
    });
    window_stack_push(s_main_window, true);

    // Battery-efficient subscriptions (dynamic per user settings)
    tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
    sync_service_subscriptions();
}

static void deinit(void) {
    if (s_accel_sub) {
        accel_tap_service_unsubscribe();
        s_accel_sub = false;
    }
    if (s_bt_sub) {
        connection_service_unsubscribe();
        s_bt_sub = false;
    }
    if (s_batt_sub) {
        battery_state_service_unsubscribe();
        s_batt_sub = false;
    }
    tick_timer_service_unsubscribe();
    if (s_main_window) {
        window_destroy(s_main_window);
        s_main_window = NULL;
    }
}

int main(void) {
    init();
    app_event_loop();
    deinit();
    return 0;
}
