#ifndef BAR_H
#define BAR_H

#include <dirent.h>
#include <errno.h>
#include <fcft/fcft.h>
#include <fcntl.h>
#include <math.h>
#include <pixman.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <wlr/interfaces/wlr_buffer.h>

#ifndef DRM_FORMAT_ARGB8888
#define DRM_FORMAT_ARGB8888 0x34325241
#endif

#ifndef BAR_FONT
#define BAR_FONT "Times New Roman Mono:size=11.5"
#endif
#ifndef TITLEBAR_FONT
#define TITLEBAR_FONT "Times New Roman Mono:size=11.5"
#endif
#ifndef RIOMENU_FONT
#define RIOMENU_FONT "Times New Roman Mono:size=11.5"
#endif
#ifndef RIOSTATS_FONT
#define RIOSTATS_FONT "Times New Roman Mono:size=11.5"
#endif

typedef struct {
	struct wlr_buffer base;
	pixman_image_t *image;
	int pooled;
} BarBuffer;

/* NULL until bar_init() succeeds.  The per-widget pointers fall back to
 * bar_font when their font is unset or cannot be loaded, so after a
 * successful bar_init() they are either NULL (no font at all) or valid. */
static struct fcft_font *bar_font;
static struct fcft_font *bar_font_title;
static struct fcft_font *bar_font_menu;
static struct fcft_font *bar_font_stats;
static int bar_lrpad;

static int bar_imin(int a, int b) { return a < b ? a : b; }
static int bar_imax(int a, int b) { return a > b ? a : b; }

static uint64_t
bar_now_ms(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (uint64_t)ts.tv_sec * 1000ULL + (uint64_t)ts.tv_nsec / 1000000ULL;
}

static ssize_t
bar_slurp(const char *path, char *buf, size_t n)
{
	int fd;
	ssize_t r;

	if (!buf || n == 0)
		return -1;
	fd = open(path, O_RDONLY | O_CLOEXEC);
	if (fd < 0)
		return -1;
	r = read(fd, buf, n - 1);
	close(fd);
	if (r < 0)
		return -1;
	buf[r] = '\0';
	return r;
}

static void
barbuf_destroy(struct wlr_buffer *buffer)
{
	BarBuffer *bb = wl_container_of(buffer, bb, base);
	pixman_image_unref(bb->image);
	free(bb);
}

static bool
barbuf_begin(struct wlr_buffer *buffer, uint32_t flags, void **data,
		uint32_t *format, size_t *stride)
{
	BarBuffer *bb = wl_container_of(buffer, bb, base);
	if (flags & WLR_BUFFER_DATA_PTR_ACCESS_WRITE)
		return false;
	*data = pixman_image_get_data(bb->image);
	*format = DRM_FORMAT_ARGB8888;
	*stride = pixman_image_get_stride(bb->image);
	return true;
}

static void
barbuf_end(struct wlr_buffer *buffer)
{
	(void)buffer;
}

static const struct wlr_buffer_impl barbuf_impl = {
	.destroy = barbuf_destroy,
	.begin_data_ptr_access = barbuf_begin,
	.end_data_ptr_access = barbuf_end,
};

static BarBuffer *
bar_newbuf(int w, int h, int pooled)
{
	BarBuffer *bb;

	if (w <= 0 || h <= 0)
		return NULL;
	bb = ecalloc(1, sizeof(*bb));
	bb->image = pixman_image_create_bits(PIXMAN_a8r8g8b8, w, h, NULL, 0);
	if (!bb->image) {
		free(bb);
		return NULL;
	}
	bb->pooled = pooled;
	wlr_buffer_init(&bb->base, &barbuf_impl, w, h);
	return bb;
}

static pixman_color_t
bar_pcolor(uint32_t rgba)
{
	uint32_t r = (rgba >> 24) & 0xff, g = (rgba >> 16) & 0xff;
	uint32_t b = (rgba >> 8) & 0xff, a = rgba & 0xff;
	pixman_color_t c;
	c.red   = (uint16_t)((r * 257 * a) / 255);
	c.green = (uint16_t)((g * 257 * a) / 255);
	c.blue  = (uint16_t)((b * 257 * a) / 255);
	c.alpha = (uint16_t)(a * 257);
	return c;
}

static uint32_t
bar_premul(uint32_t rgba)
{
	uint32_t r = (rgba >> 24) & 0xff, g = (rgba >> 16) & 0xff;
	uint32_t b = (rgba >> 8) & 0xff, a = rgba & 0xff;
	return (a << 24) | ((r * a / 255) << 16) | ((g * a / 255) << 8) | (b * a / 255);
}

static float
bar_sqrtf(float v)
{
	float x;
	int i;
	if (v <= 0.f)
		return 0.f;
	x = v > 1.f ? v / 2 : 1.f;
	for (i = 0; i < 16; i++)
		x = 0.5f * (x + v / x);
	return x;
}

static void
bar_rect(pixman_image_t *img, int x, int y, int w, int h, uint32_t rgba)
{
	pixman_color_t c;
	pixman_box32_t box;
	int iw = pixman_image_get_width(img), ih = pixman_image_get_height(img);

	box.x1 = bar_imax(x, 0);
	box.y1 = bar_imax(y, 0);
	box.x2 = bar_imin(x + w, iw);
	box.y2 = bar_imin(y + h, ih);
	if (w <= 0 || h <= 0 || box.x1 >= box.x2 || box.y1 >= box.y2)
		return;
	c = bar_pcolor(rgba);
	pixman_image_fill_boxes(PIXMAN_OP_SRC, img, &c, 1, &box);
}

static void
bar_px_lerp(pixman_image_t *img, int x, int y, uint32_t pre, float cov)
{
	int w = pixman_image_get_width(img), h = pixman_image_get_height(img), sh;
	uint32_t *row, d, o = 0;

	if (x < 0 || y < 0 || x >= w || y >= h || cov <= 0.f)
		return;
	if (cov > 1.f)
		cov = 1.f;
	row = (uint32_t *)((uint8_t *)pixman_image_get_data(img)
			+ (size_t)y * (size_t)pixman_image_get_stride(img));
	d = row[x];
	for (sh = 0; sh < 32; sh += 8) {
		float dc = (float)((d >> sh) & 0xff), sc = (float)((pre >> sh) & 0xff);
		o |= (uint32_t)(dc + (sc - dc) * cov + 0.5f) << sh;
	}
	row[x] = o;
}

static void
bar_rrect(pixman_image_t *img, int x, int y, int w, int h, int r, uint32_t rgba)
{
	uint32_t pre;
	int cx, cy;

	if (w <= 0 || h <= 0)
		return;
	r = bar_imin(r, bar_imin(w, h) / 2);
	if (r <= 0) {
		bar_rect(img, x, y, w, h, rgba);
		return;
	}
	pre = bar_premul(rgba);
	bar_rect(img, x + r, y, w - 2 * r, h, rgba);
	bar_rect(img, x, y + r, r, h - 2 * r, rgba);
	bar_rect(img, x + w - r, y + r, r, h - 2 * r, rgba);
	for (cy = 0; cy < r; cy++) {
		for (cx = 0; cx < r; cx++) {
			float dx = (float)r - ((float)cx + 0.5f);
			float dy = (float)r - ((float)cy + 0.5f);
			float cov = (float)r - bar_sqrtf(dx * dx + dy * dy) + 0.5f;
			bar_px_lerp(img, x + cx, y + cy, pre, cov);
			bar_px_lerp(img, x + w - 1 - cx, y + cy, pre, cov);
			bar_px_lerp(img, x + cx, y + h - 1 - cy, pre, cov);
			bar_px_lerp(img, x + w - 1 - cx, y + h - 1 - cy, pre, cov);
		}
	}
}

static pixman_image_t *
bar_solid(uint32_t rgba)
{
	pixman_color_t c = bar_pcolor(rgba);
	return pixman_image_create_solid_fill(&c);
}

static uint32_t
bar_nextcp(const char **p)
{
	const unsigned char *s = (const unsigned char *)*p;
	uint32_t cp;
	int n, i;

	if (s[0] < 0x80) { cp = s[0]; n = 1; }
	else if ((s[0] & 0xE0) == 0xC0) { cp = s[0] & 0x1F; n = 2; }
	else if ((s[0] & 0xF0) == 0xE0) { cp = s[0] & 0x0F; n = 3; }
	else if ((s[0] & 0xF8) == 0xF0) { cp = s[0] & 0x07; n = 4; }
	else { *p += 1; return 0xFFFD; }
	for (i = 1; i < n; i++) {
		if ((s[i] & 0xC0) != 0x80) { *p += i; return 0xFFFD; }
		cp = (cp << 6) | (s[i] & 0x3F);
	}
	*p += n;
	return cp;
}

/* An explicit font can be NULL to mean "the default bar font". */
static struct fcft_font *
bar_whichfont(struct fcft_font *font)
{
	return font ? font : bar_font;
}

static int
bar_run_font(struct fcft_font *font, pixman_image_t *img, int x, int y0, int h,
		const char *s, size_t len, uint32_t fg, int xmax)
{
	const char *p = s, *end = s + len;
	uint32_t prev = 0;
	int x0 = x;
	pixman_image_t *solid = NULL;
	int baseline;

	font = bar_whichfont(font);
	if (!font || !s)
		return 0;
	baseline = y0 + (h - font->height) / 2 + font->ascent;

	if (img && !(solid = bar_solid(fg)))
		img = NULL;
	while (p < end) {
		uint32_t cp = bar_nextcp(&p);
		const struct fcft_glyph *g;
		long kx = 0;

		if (cp < 0x20)
			continue;
		if (!(g = fcft_rasterize_char_utf32(font, cp, FCFT_SUBPIXEL_NONE)))
			continue;
		if (prev && fcft_kerning(font, prev, cp, &kx, NULL))
			x += (int)kx;
		if (xmax >= 0 && x + g->advance.x > xmax)
			break;
		if (img) {
			int gx = x + g->x, gy = baseline - g->y;
			if (pixman_image_get_format(g->pix) == PIXMAN_a8r8g8b8)
				pixman_image_composite32(PIXMAN_OP_OVER, g->pix, NULL, img,
						0, 0, 0, 0, gx, gy, g->width, g->height);
			else
				pixman_image_composite32(PIXMAN_OP_OVER, solid, g->pix, img,
						0, 0, 0, 0, gx, gy, g->width, g->height);
		}
		x += g->advance.x;
		prev = cp;
	}
	if (solid)
		pixman_image_unref(solid);
	return x - x0;
}

static int
bar_textw_font(struct fcft_font *font, const char *s, size_t len)
{
	return bar_run_font(font, NULL, 0, 0, 0, s, len, 0, -1);
}

/* Draws s centered in the [x, x+w) box, dropping whole UTF-8 code points
 * from the end until it fits. */
static void
bar_text_center_font(struct fcft_font *font, pixman_image_t *img, int x,
		int y0, int w, int h, const char *s, uint32_t fg)
{
	size_t len, cut;
	int tw;

	font = bar_whichfont(font);
	if (!font || !s || w <= 0)
		return;
	len = strlen(s);
	if (!len)
		return;
	tw = bar_textw_font(font, s, len);
	while (len && tw > w) {
		cut = len - 1;
		while (cut > 0 && ((unsigned char)s[cut] & 0xC0) == 0x80)
			cut--;
		len = cut;
		tw = bar_textw_font(font, s, len);
	}
	if (!len)
		return;
	bar_run_font(font, img, x + (w - tw) / 2, y0, h, s, len, fg, -1);
}

static int
bar_menu_textw(const char *s, size_t len)
{
	return bar_textw_font(bar_font_menu, s, len);
}

static void
bar_menu_text_center(pixman_image_t *img, int x, int y0, int w, int h,
		const char *s, uint32_t fg)
{
	bar_text_center_font(bar_font_menu, img, x, y0, w, h, s, fg);
}

static int
bar_stats_textw(const char *s, size_t len)
{
	return bar_textw_font(bar_font_stats, s, len);
}

static int
bar_stats_run(pixman_image_t *img, int x, int y0, int h, const char *s,
		size_t len, uint32_t fg, int xmax)
{
	return bar_run_font(bar_font_stats, img, x, y0, h, s, len, fg, xmax);
}

static void
bar_stats_text_center(pixman_image_t *img, int x, int y0, int w, int h,
		const char *s, uint32_t fg)
{
	bar_text_center_font(bar_font_stats, img, x, y0, w, h, s, fg);
}

static struct fcft_font *
bar_loadfont(const char *name)
{
	const char *names[1];

	if (!name || !*name)
		return NULL;
	names[0] = name;
	return fcft_from_name(1, names, NULL);
}

static struct fcft_font *
bar_widgetfont(const char *name, const char *what)
{
	struct fcft_font *font;

	if (!name || !*name)
		return bar_font;
	if (!(font = bar_loadfont(name))) {
		fprintf(stderr, "lilith: %s font \"%s\" not found, using \"%s\"\n",
				what, name, BAR_FONT);
		return bar_font;
	}
	return font;
}

static void
bar_init(void)
{
	if (!fcft_init(FCFT_LOG_COLORIZE_NEVER, false, FCFT_LOG_CLASS_ERROR)) {
		fprintf(stderr, "lilith: could not initialize fcft\n");
		return;
	}
	if (!(bar_font = bar_loadfont(BAR_FONT))) {
		fprintf(stderr, "lilith: font \"%s\" not found\n", BAR_FONT);
		fcft_fini();
		return;
	}
	bar_font_title = bar_widgetfont(TITLEBAR_FONT, "title bar");
	bar_font_menu = bar_widgetfont(RIOMENU_FONT, "menu");
	bar_font_stats = bar_widgetfont(RIOSTATS_FONT, "stats");
	bar_lrpad = bar_font->height;
}

static void
bar_cleanup(void)
{
	if (!bar_font)
		return;
	if (bar_font_title && bar_font_title != bar_font)
		fcft_destroy(bar_font_title);
	if (bar_font_menu && bar_font_menu != bar_font)
		fcft_destroy(bar_font_menu);
	if (bar_font_stats && bar_font_stats != bar_font)
		fcft_destroy(bar_font_stats);
	bar_font_title = bar_font_menu = bar_font_stats = NULL;
	fcft_destroy(bar_font);
	bar_font = NULL;
	fcft_fini();
}

#endif
