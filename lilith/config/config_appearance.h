/* --- Focus --- */
static const int sloppyfocus                       = 0;  /* 1 = focus follows the mouse pointer */
static const int bypass_surface_visibility         = 0;  /* 1 = idle inhibitors from any surface count, even invisible ones; 0 = only visible surfaces inhibit idle */

/* Background color of the empty canvas (0xRRGGBBAA). */
static const float rootcolor[]                     = COLOR(0x35264ffff);

/* --- Wallpaper (leave wallpaper_path empty to disable it) --- */
static const char *wallpaper_path = "/home/pdydkaa/Pictures/Wallpapers/spookbusters.png";  /* path to the image file; "" = no wallpaper */
static const int wallpaper_mode = 0;  /* 1 = wallpaper follows canvas zoom and pan, 0 = static image fitted to the monitor (see wallpaper_fit) */
static const float wallpaper_bgcolor[] = COLOR(0x35264ffff);  /* fill color shown where the image does not cover the monitor */
static const int wallpaper_fit = 0;  /* mode 0 only: 0 = cover (fill and crop), 1 = contain (fit inside), other = stretch */
static const double wallpaper_zoom_strength = 1.0;  /* mode 1 only: exponent applied to the zoom factor; 1.0 = zooms with the windows, 0 = never zooms */
static const double wallpaper_pan_factor = 0.3;  /* mode 1 only: share of the canvas pan applied to the wallpaper; 1.0 = moves with windows, 0 = fixed, in between = parallax */
static const int wallpaper_edge = 1;  /* mode 1 only: 1 = never show the background color at the edges (image always covers the monitor) */

/* --- Window borders: each window has an inner and an outer border --- */
static const unsigned int innerborderpx                 = 5;
static const float        focused_inner_border_color[]  = COLOR(0xc7c1d1ff);  /* Light lavender */
static const float        urgent_inner_border_color[]   = COLOR(0xc7c1d1ff);  /* High-contrast magenta/pink alert */
static const float        unfocused_inner_border_color[] = COLOR(0xc7c1d1ff);  /* Deep muted purple */

static const unsigned int outerborderpx                 = 6;
static const float        focused_outer_border_color[]  = COLOR(0xb2abbfff);  /* Dark slate purple */
static const float        urgent_outer_border_color[]   = COLOR(0xb2abbfff);  /* Deepest purple */
static const float        unfocused_outer_border_color[] = COLOR(0xb2abbfff);  /* Deepest purple */

/* window gap + magnet o algo */
#define WINDOW_GAP 0
#define MAGNET_SNAP_DIST 0
#define ALIGN_SNAP_DIST 0
#define RESIZE_MAGNET_SNAP_DIST 0   
#define RESIZE_MAGNET_RELEASE_DIST 0

/* --- Spawn region: the rectangle drawn while dragging out an area on the
 *     empty canvas to choose where a new window opens --- */

/* Appearance: 0 = invisible, 1 = filled with SPAWNREGION_COLOR,
 * 2 = outlined using the spawnregion_* border settings below. */
#define SPAWNREGION_STYLE 2

/* Fill color for style 1 (0xRRGGBBAA). */
#define SPAWNREGION_COLOR COLOR(0x887e9970)

/* Border settings used by style 2: inner border width in pixels. */
static const unsigned int spawnregion_innerborderpx        = 5;
static const unsigned int spawnregion_outerborderpx        = 6;
static const float        spawnregion_inner_border_color[] = COLOR(0xc7c1d1ff);
static const float        spawnregion_outer_border_color[] = COLOR(0xb2abbf00);

/* rio shit */
static const int riomenu_borderpx = 4;
static const uint32_t riomenu_bordercolor = 0xc7c1d1ff;
static const uint32_t riomenu_bgcolor = 0xdcd7e4ff;
static const uint32_t riomenu_fgcolor = 0xb2abbfff;
static const uint32_t riomenu_selbgcolor = 0xb2abbfff;
static const uint32_t riomenu_selfgcolor = 0xdcd7e4ff;
static const int riomenu_vpad = 4;
static const int riomenu_hpad = 8;

static const int      riogadget_borderpx    = 4;
static const uint32_t riogadget_bordercolor = 0xb2abbfff;
static const int      riogadget_x   = 0;    /* offset from monitor left edge */
static const int      riogadget_y   = 0;    /* offset from monitor top edge */
static const int      rioclock_w    = 90;    /* width of the clock face */
static const uint32_t rioclock_facecolor   = 0xf1eef7ff;  /* Canvas background */
static const uint32_t rioclock_dotcolor    = 0x493c61ff;  
static const uint32_t rioclock_minutecolor = 0x736887ff;  
static const uint32_t rioclock_hourcolor   = 0x35264fff;  

static const int      riostats_w    = 160;   /* width of the stats panel, px */
static const int      riostats_h    = 114;    /* height of both stats and clock */
static const int      riostats_show = 1;     /* 1 = show stats graphs at startup */
static const int      riostats_interval = 250; /* ms between samples */
static const uint32_t riostats_bgcolor     = 0xdcd7e4ff;
static const uint32_t riostats_fgcolor     = 0xb2abbfff;

static const uint32_t riostats_graphcol[5][3] = {
	/*  back        line        peak */
	{ 0xdcd7e4ff, 0xb2abbfff, 0x9d95acff },
	{ 0xdcd7e4ff, 0xb2abbfff, 0x9d95acff },
	{ 0xdcd7e4ff, 0xb2abbfff, 0x9d95acff },
	{ 0xdcd7e4ff, 0xb2abbfff, 0x9d95acff },
	{ 0xdcd7e4ff, 0xb2abbfff, 0x9d95acff }
};

/* Background color (RGBA floats) behind fullscreen windows. */
static const float fullscreen_bg[]         = {0.0f, 0.0f, 0.0f, 1.0f};