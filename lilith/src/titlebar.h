// titlebar.h - Window title bars for lilith
#ifndef TITLEBAR_H
#define TITLEBAR_H

/* Minimum bar height; it grows automatically if TITLEBAR_FONT is taller. */
#ifndef TITLEBAR_HEIGHT
#define TITLEBAR_HEIGHT 22
#endif
#ifndef TITLEBAR_H_PADDING
#define TITLEBAR_H_PADDING 8
#endif
#ifndef TITLEBAR_FGCOLOR
#define TITLEBAR_FGCOLOR 0xFFFFFFFF
#endif

/* Renders the title at 1x.  The scene buffer is scaled to the monitor zoom
 * later, so rendering at the zoomed size here would stretch the glyphs. */
static pixman_image_t *
titlebar_render_text(const char *text, int max_width, int height, uint32_t fg, int *out_w)
{
	pixman_color_t clear = {0, 0, 0, 0};
	pixman_rectangle16_t rect;
	pixman_image_t *img;
	size_t len;
	int tw, w;

	if (out_w)
		*out_w = 0;
	if (!bar_font_title || !text || !(len = strlen(text))
			|| max_width <= 0 || height <= 0)
		return NULL;

	tw = bar_textw_font(bar_font_title, text, len);
	w = bar_imax(tw + (TITLEBAR_H_PADDING * 2), 1);
	w = bar_imin(w, max_width);

	img = pixman_image_create_bits(PIXMAN_a8r8g8b8, w, height, NULL, 0);
	if (!img)
		return NULL;

	rect = (pixman_rectangle16_t){ .x = 0, .y = 0,
		.width = (uint16_t)w, .height = (uint16_t)height };
	pixman_image_fill_rectangles(PIXMAN_OP_SRC, img, &clear, 1, &rect);

	bar_run_font(bar_font_title, img, TITLEBAR_H_PADDING, 0, height, text, len,
			fg, w - TITLEBAR_H_PADDING);

	if (out_w)
		*out_w = w;
	return img;
}

static void
titlebar_init(Client *c)
{
	if (!c->scene || client_is_unmanaged(c) || !bar_font_title)
		return;
	c->title_bar_height = bar_imax(TITLEBAR_HEIGHT, bar_font_title->height + 4);
	c->title_bar_text_w = 0;
	c->title_bar_w = 0;
	c->last_title[0] = '\0';

	c->title_bar_bg = wlr_scene_rect_create(c->scene, 0, 0, unfocused_inner_border_color);
	if (!c->title_bar_bg)
		return;

	c->title_bar_text = wlr_scene_buffer_create(c->scene, NULL);
	if (!c->title_bar_text) {
		wlr_scene_node_destroy(&c->title_bar_bg->node);
		c->title_bar_bg = NULL;
		return;
	}

	/* The title bar must not take input away from the client. */
	c->title_bar_bg->node.data = NULL;
	c->title_bar_text->point_accepts_input = false;
}

static void
titlebar_update(Client *c)
{
	Monitor *m;
	double s;
	int win_w, title_h, text_w;
	const float *bg_color;
	const char *title;
	pixman_image_t *text_img;
	BarBuffer *text_buf;

	if (!c->title_bar_bg || !c->title_bar_text || !c->mon
			|| !client_surface(c)->mapped)
		return;

	m = c->mon;
	s = m->zoom_scale;
	if (fabs(s) < 1e-9)
		s = 1.0;

	/* Width of the content area, i.e. without the window borders. */
	win_w = MAX(1, c->geom.width - 2 * (int)c->bw);
	title_h = c->title_bar_height;

	bg_color = c->isurgent ? urgent_inner_border_color :
		(c == focustop(m)) ? focused_inner_border_color :
		unfocused_inner_border_color;
	wlr_scene_rect_set_color(c->title_bar_bg, bg_color);

	title = client_get_title(c);
	if (!title)
		title = "";

	/* Re-render when the title changes *or* the window is resized.  The
	 * old code only watched the title, so a resized window kept its
	 * truncated, wrongly-sized text. */
	if (strcmp(title, c->last_title) == 0 && win_w == c->title_bar_w)
		return;

	snprintf(c->last_title, sizeof(c->last_title), "%s", title);
	c->title_bar_w = win_w;
	text_w = 0;
	text_img = *title ? titlebar_render_text(title, win_w, title_h,
			TITLEBAR_FGCOLOR, &text_w) : NULL;

	if (text_img && text_w > 0) {
		text_buf = bar_newbuf(text_w, title_h, 0);
		if (!text_buf) {
			pixman_image_unref(text_img);
			return;
		}
		pixman_image_composite32(PIXMAN_OP_SRC, text_img, NULL,
				text_buf->image, 0, 0, 0, 0, 0, 0, text_w, title_h);
		pixman_image_unref(text_img);
		c->title_bar_text_w = text_w;
		wlr_scene_buffer_set_buffer(c->title_bar_text, &text_buf->base);
		wlr_buffer_drop(&text_buf->base);
	} else {
		/* An empty title must clear the old text instead of leaving
		 * it on screen forever. */
		c->title_bar_text_w = 0;
		wlr_scene_buffer_set_buffer(c->title_bar_text, NULL);
	}

	if (c->title_bar_text_w > 0)
		wlr_scene_buffer_set_dest_size(c->title_bar_text,
				MAX(1, (int)llround((double)c->title_bar_text_w * s)),
				MAX(1, (int)llround((double)title_h * s)));
}

static void
titlebar_destroy(Client *c)
{
	if (c->title_bar_bg) {
		wlr_scene_node_destroy(&c->title_bar_bg->node);
		c->title_bar_bg = NULL;
	}
	if (c->title_bar_text) {
		wlr_scene_node_destroy(&c->title_bar_text->node);
		c->title_bar_text = NULL;
	}
	c->title_bar_text_w = 0;
	c->title_bar_w = 0;
}

#endif
