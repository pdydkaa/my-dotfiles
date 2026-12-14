#define _POSIX_C_SOURCE 200809L
#include "config.h"
#include "xdg-shell-client-protocol.h"
#include <fcntl.h>
#include <math.h>
#include <poll.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/timerfd.h>
#include <time.h>
#include <unistd.h>
#include <wayland-client.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#ifndef M_PI_2
#define M_PI_2 1.57079632679489661923
#endif

static volatile sig_atomic_t running = 1;
static void on_sig(int s) {
  (void)s;
  running = 0;
}

struct app {
  struct wl_display *d;
  struct wl_registry *reg;
  struct wl_compositor *comp;
  struct wl_shm *shm;
  struct xdg_wm_base *wm;
  struct wl_surface *ws;
  struct xdg_surface *xs;
  struct xdg_toplevel *xt;
  void *pixels;
  struct wl_buffer *buf;
  int w, h;
  int bw, bh;
  bool configured;
  bool redraw;
};

static void wm_ping(void *data, struct xdg_wm_base *wm, uint32_t serial) {
  (void)data;
  xdg_wm_base_pong(wm, serial);
}

static int create_shm(size_t size) {
  char t[] = "/tmp/wlclock-XXXXXX";
  int fd = mkstemp(t);
  if (fd < 0)
    exit(1);
  unlink(t);
  if (ftruncate(fd, size) < 0)
    exit(1);
  return fd;
}

static void destroy_buf(struct app *a) {
  if (!a->buf)
    return;
  size_t size = (size_t)a->bw * a->bh * 4;
  wl_buffer_destroy(a->buf);
  munmap(a->pixels, size);
  a->buf = NULL;
  a->pixels = NULL;
}

static void alloc_buf(struct app *a) {
  destroy_buf(a);
  size_t size = (size_t)a->w * a->h * 4;
  int fd = create_shm(size);
  a->pixels = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
  if (a->pixels == MAP_FAILED)
    exit(1);
  struct wl_shm_pool *pool = wl_shm_create_pool(a->shm, fd, size);
  a->buf = wl_shm_pool_create_buffer(pool, 0, a->w, a->h, a->w * 4,
                                     WL_SHM_FORMAT_ARGB8888);
  wl_shm_pool_destroy(pool);
  close(fd);
  a->bw = a->w;
  a->bh = a->h;
}

static void circle(uint32_t *px, int w, int h, int cx, int cy, int r,
                   uint32_t c) {
  int x = 0, y = r, d = 3 - 2 * r;
  while (y >= x) {
    int p[8][2] = {{cx + x, cy + y}, {cx - x, cy + y}, {cx + x, cy - y},
                   {cx - x, cy - y}, {cx + y, cy + x}, {cx - y, cy + x},
                   {cx + y, cy - x}, {cx - y, cy - x}};
    for (int i = 0; i < 8; i++)
      if (p[i][0] >= 0 && p[i][0] < w && p[i][1] >= 0 && p[i][1] < h)
        px[p[i][1] * w + p[i][0]] = c;
    if (d > 0) {
      d += 4 * (x - y) + 10;
      y--;
    } else
      d += 4 * x + 6;
    x++;
  }
}

static void fill_tri(uint32_t *px, int w, int h, int x0, int y0, int x1, int y1,
                     int x2, int y2, uint32_t c) {
  int min_y = y0 < y1 ? (y0 < y2 ? y0 : y2) : (y1 < y2 ? y1 : y2);
  int max_y = y0 > y1 ? (y0 > y2 ? y0 : y2) : (y1 > y2 ? y1 : y2);
  if (min_y < 0)
    min_y = 0;
  if (max_y >= h)
    max_y = h - 1;
  for (int y = min_y; y <= max_y; y++) {
    int x_start = w, x_end = 0;
    int xs[3] = {x0, x1, x2}, ys[3] = {y0, y1, y2};
    bool hit = false;
    for (int i = 0; i < 3; i++) {
      int j = (i + 1) % 3;
      if ((ys[i] <= y && ys[j] > y) || (ys[j] <= y && ys[i] > y)) {
        int x = xs[i] + (y - ys[i]) * (xs[j] - xs[i]) / (ys[j] - ys[i]);
        if (x < x_start)
          x_start = x;
        if (x > x_end)
          x_end = x;
        hit = true;
      }
    }
    if (hit) {
      if (x_start < 0)
        x_start = 0;
      if (x_end >= w)
        x_end = w - 1;
      for (int x = x_start; x <= x_end; x++)
        px[y * w + x] = c;
    }
  }
}

static void render(struct app *a) {
  if (!a->configured || a->w <= 0 || a->h <= 0)
    return;
  if (!a->buf)
    alloc_buf(a);
  uint32_t *px = a->pixels;
  for (int i = 0; i < a->w * a->h; i++)
    px[i] = COLOR_BG;
  time_t tt = time(NULL);
  struct tm tmv;
  localtime_r(&tt, &tmv);
  int cx = a->w / 2, cy = a->h / 2;
  int r = (a->w < a->h ? a->w : a->h) / 2 - 10;
  if (r < 5)
    r = 5;
  for (int i = 0; i < 60; i++) {
    double ang = i / 60.0 * 2 * M_PI - M_PI_2;
    int len = (i % 5 == 0) ? r * 0.12 : r * 0.04;
    double t_ang = (i % 5 == 0) ? 0.012 : 0.005;
    fill_tri(px, a->w, a->h, cx + cos(ang - t_ang) * r,
             cy + sin(ang - t_ang) * r, cx + cos(ang + t_ang) * r,
             cy + sin(ang + t_ang) * r, cx + cos(ang) * (r - len),
             cy + sin(ang) * (r - len), COLOR_DIAL);
  }
  double sa = tmv.tm_sec / 60.0 * 2 * M_PI - M_PI_2;
  double ma = (tmv.tm_min + tmv.tm_sec / 60.0) / 60.0 * 2 * M_PI - M_PI_2;
  double ha =
      ((tmv.tm_hour % 12) + (tmv.tm_min / 60.0)) / 12.0 * 2 * M_PI - M_PI_2;
  fill_tri(px, a->w, a->h, cx + cos(ha - 0.12) * r * HAND_THICK_H,
           cy + sin(ha - 0.12) * r * HAND_THICK_H,
           cx + cos(ha + 0.12) * r * HAND_THICK_H,
           cy + sin(ha + 0.12) * r * HAND_THICK_H,
           cx + cos(ha) * r * HAND_LEN_H, cy + sin(ha) * r * HAND_LEN_H,
           COLOR_HOUR);
  fill_tri(px, a->w, a->h, cx + cos(ma - 0.08) * r * HAND_THICK_M,
           cy + sin(ma - 0.08) * r * HAND_THICK_M,
           cx + cos(ma + 0.08) * r * HAND_THICK_M,
           cy + sin(ma + 0.08) * r * HAND_THICK_M,
           cx + cos(ma) * r * HAND_LEN_M, cy + sin(ma) * r * HAND_LEN_M,
           COLOR_MIN);
  fill_tri(px, a->w, a->h, cx + cos(sa - 0.05) * r * HAND_THICK_S,
           cy + sin(sa - 0.05) * r * HAND_THICK_S,
           cx + cos(sa + 0.05) * r * HAND_THICK_S,
           cy + sin(sa + 0.05) * r * HAND_THICK_S,
           cx + cos(sa) * r * HAND_LEN_S, cy + sin(sa) * r * HAND_LEN_S,
           COLOR_SEC);
  int hub_r = r * 0.04;
  if (hub_r < 4)
    hub_r = 4;
  for (int ir = 0; ir < hub_r - 2; ir++)
    circle(px, a->w, a->h, cx, cy, ir, COLOR_BG);
  circle(px, a->w, a->h, cx, cy, hub_r, COLOR_HUB);
  wl_surface_attach(a->ws, a->buf, 0, 0);
  wl_surface_damage_buffer(a->ws, 0, 0, a->w, a->h);
  wl_surface_commit(a->ws);
  a->redraw = false;
}

static void xt_close(void *d, struct xdg_toplevel *xt) {
  (void)d;
  (void)xt;
  running = 0;
}

static void xt_cfg(void *d, struct xdg_toplevel *xt, int32_t w, int32_t h,
                   struct wl_array *s) {
  struct app *a = (struct app *)d;
  (void)xt;
  (void)s;
  if (w > 0 && h > 0 && (w != a->w || h != a->h)) {
    a->w = w;
    a->h = h;
    destroy_buf(a);
    a->redraw = true;
  }
}

static void xs_cfg(void *d, struct xdg_surface *xs, uint32_t serial) {
  struct app *a = (struct app *)d;
  xdg_surface_ack_configure(xs, serial);
  a->configured = true;
  a->redraw = true;
}

static void reg_global(void *d, struct wl_registry *r, uint32_t id,
                       const char *i, uint32_t v) {
  struct app *a = (struct app *)d;
  (void)v;
  if (!strcmp(i, "wl_compositor"))
    a->comp = wl_registry_bind(r, id, &wl_compositor_interface, 4);
  else if (!strcmp(i, "wl_shm"))
    a->shm = wl_registry_bind(r, id, &wl_shm_interface, 1);
  else if (!strcmp(i, "xdg_wm_base")) {
    a->wm = wl_registry_bind(r, id, &xdg_wm_base_interface, 1);
    static const struct xdg_wm_base_listener l = {.ping = wm_ping};
    xdg_wm_base_add_listener(a->wm, &l, a);
  }
}

int main(void) {
  struct app a = {0};
  a.w = 400;
  a.h = 400;
  signal(SIGINT, on_sig);
  a.d = wl_display_connect(NULL);
  if (!a.d)
    return 1;
  a.reg = wl_display_get_registry(a.d);
  static const struct wl_registry_listener rl = {.global = reg_global};
  wl_registry_add_listener(a.reg, &rl, &a);
  wl_display_roundtrip(a.d);
  if (!a.comp || !a.shm || !a.wm)
    return 1;
  a.ws = wl_compositor_create_surface(a.comp);
  a.xs = xdg_wm_base_get_xdg_surface(a.wm, a.ws);
  static const struct xdg_surface_listener xsl = {.configure = xs_cfg};
  xdg_surface_add_listener(a.xs, &xsl, &a);
  a.xt = xdg_surface_get_toplevel(a.xs);
  static const struct xdg_toplevel_listener xtl = {.configure = xt_cfg,
                                                   .close = xt_close};
  xdg_toplevel_add_listener(a.xt, &xtl, &a);
  xdg_toplevel_set_title(a.xt, "wlclock");
  wl_surface_commit(a.ws);
  while (!a.configured)
    wl_display_dispatch(a.d);
  puts("wayland surface successfully configured");
  render(&a);
  int tfd = timerfd_create(CLOCK_MONOTONIC, TFD_CLOEXEC);
  timerfd_settime(tfd, 0, &(struct itimerspec){{1, 0}, {1, 0}}, NULL);
  char buffer[100];
  while (running) {
    while (wl_display_prepare_read(a.d) != 0)
      wl_display_dispatch_pending(a.d);
    wl_display_flush(a.d);
    struct pollfd fds[2] = {
        {.fd = wl_display_get_fd(a.d), .events = POLLIN, .revents = 0},
        {.fd = tfd, .events = POLLIN, .revents = 0}};
    if (poll(fds, 2, -1) < 0) {
      wl_display_cancel_read(a.d);
      continue;
    }
    if (fds[0].revents & POLLIN)
      wl_display_read_events(a.d);
    else
      wl_display_cancel_read(a.d);
    wl_display_dispatch_pending(a.d);
    if (fds[1].revents & POLLIN) {
      uint64_t t_exp;
      if (read(tfd, &t_exp, sizeof(t_exp)) > 0) {
        time_t cli = time(NULL);
        struct tm *t_struct = localtime(&cli);
        strftime(buffer, sizeof(buffer), "%d-%m-%Y %I:%M:%S %p", t_struct);
        printf("\rTime is %s", buffer);
        fflush(stdout);
        a.redraw = true;
      }
    }
    if (a.redraw)
      render(&a);
  }
  printf("\n");
  close(tfd);
  destroy_buf(&a);
  wl_display_disconnect(a.d);
  return 0;
}
