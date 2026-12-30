// Exercises all 23 XSlate extension syscalls (160..184).
// Exit code 0 on pass; non-zero identifies the first failing check.
#include "dessen.h"

static int streq(const char *a, const char *b) {
  while (*a && *a == *b) { a++; b++; }
  return *a == *b;
}

static int cstrlen(const char *s) {
  int n = 0;
  while (s[n]) n++;
  return n;
}

int main(void) {
  // 160 xs_refresh modes
  dsn_xs_refresh(DSN_REFRESH_FAST);
  dsn_xs_refresh(DSN_REFRESH_HALF);
  dsn_xs_refresh(DSN_REFRESH_FULL);

  // 161 xs_header_band & 162 xs_draw_text
  if (dsn_xs_header_band("XSEXT", 5) != 0) return 1;
  if (dsn_xs_draw_text(DSN_XS_FONT_UI, 10, 100, 42, "Hi", 2, 1) != 0) return 2;

  // 163 xs_measure_text & 164 xs_ui_metric
  if (dsn_xs_measure_text(DSN_XS_FONT_TILE, "ABCD", 4) <= 0) return 3;
  if (dsn_xs_ui_metric(DSN_XS_FONT_TILE, DSN_XS_METRIC_LINE_HEIGHT) != 21) return 4;
  if (dsn_xs_ui_metric(DSN_XS_FONT_UI, DSN_XS_METRIC_CHROME_HEIGHT) != 83) return 5;
  if (dsn_xs_ui_metric(DSN_XS_FONT_UI, DSN_XS_METRIC_BODY_TOP) != 119) return 6;
  if (dsn_xs_ui_metric(DSN_XS_FONT_UI, DSN_XS_METRIC_MARGIN) != 16) return 7;
  if (dsn_xs_ui_metric(DSN_XS_FONT_UI, DSN_XS_METRIC_GUTTER) != 12) return 8;

  // 165 xs_wait_event_timeout (0 = yield immediately, >0 = wait until tick/event/touch)
  if (dsn_xs_wait_event_timeout(0) != 0) return 9;
  unsigned t0 = dsn_xs_millis();
  unsigned ev = dsn_xs_wait_event_timeout(200);
  if (ev != 0) return 10;
  unsigned t1 = dsn_xs_millis();
  if (t1 < t0) return 11;

  // 167 xs_touch_pop (expect at least one sample queued by host test)
  dsn_touch_sample_t s = {0, 0, 0};
  int got = dsn_xs_touch_pop(&s, sizeof(s));
  if (got != 1 || s.x != 12 || s.y != 34 || s.flags != DSN_XS_TOUCH_DOWN) return 12;
  if (dsn_xs_touch_pop(&s, sizeof(s)) != 0) return 13;

  // 168 xs_prevent_sleep, 169 xs_log, 170 xs_has_plugin
  if (dsn_xs_prevent_sleep(1) != 0) return 14;
  dsn_xs_log("xs-ok", 5);
  if (dsn_xs_has_plugin("daybook-web", 11) != 1) return 15;
  if (dsn_xs_has_plugin("missing-plug", 12) != 0) return 16;

  // 171 xs_set_sleep_agenda (>200 bytes to confirm buf path isn't truncated at kStrMax)
  char agenda[260];
  for (int i = 0; i < 250; i++) agenda[i] = (char)('A' + (i % 26));
  agenda[250] = '\0';
  if (dsn_xs_set_sleep_agenda(agenda, 250) != 1) return 17;

  // 172 xs_fs_size (write via upstream fs_write, verify size)
  const char *path = "/app/sz.dat";
  const char *payload = "0123456789";
  if (dsn_fs_write(path, cstrlen(path), payload, 10) != 0) return 18;
  if (dsn_xs_fs_size(path, cstrlen(path)) != 10) return 19;

  // 173 xs_text_input (async park/resume tested in test_host.cpp)
  char kb_out[64] = {0};
  int kb_len = dsn_xs_text_input("Title", 5, "Init", 4, kb_out, sizeof(kb_out), DSN_XS_KB_URL);
  if (kb_len != 5 || !streq(kb_out, "Hello")) return 20;

  // 174 xs_wifi_release
  if (dsn_xs_wifi_release() != 0) return 30;

  // 176..184 xs_link_*
  if (dsn_xs_link_start(0x0A02) != 1) return 21;
  if (dsn_xs_link_update() != 1) return 22;
  if (dsn_xs_link_is_first() != 1) return 23;
  char peer[32] = {0};
  if (dsn_xs_link_peer_name(peer, sizeof(peer)) != 4 || !streq(peer, "Peer")) return 24;
  const char *pkt = "MOVE";
  if (dsn_xs_link_send(pkt, 4) != 1) return 25;
  char rbuf[32] = {0};
  if (dsn_xs_link_recv(rbuf, sizeof(rbuf)) != 2 || rbuf[0] != 'O' || rbuf[1] != 'K') return 26;
  if (dsn_xs_link_say(7) != 1) return 27;
  if (dsn_xs_link_take_say() != 9) return 28;
  dsn_xs_link_stop();
  if (dsn_xs_link_update() != 0) return 29;

  return 0;
}
