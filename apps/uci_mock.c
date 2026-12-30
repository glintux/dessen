// Minimal freestanding headless UCI mock worker for testing xs_worker_* (185-188).
// Uses the 5-call worker ECALL ABI directly:
//   0 = worker_exit(code)
//   1 = worker_read(buf, cap) -> i32
//   2 = worker_write(buf, len) -> i32
//   3 = worker_millis() -> u32
//   4 = worker_yield()
#include <stdint.h>

static inline long w_call0(long n) {
  register long r7 __asm__("a7") = n;
  register long r0 __asm__("a0");
  __asm__ volatile("ecall" : "=r"(r0) : "r"(r7) : "memory");
  return r0;
}

static inline long w_call1(long n, long a0) {
  register long r7 __asm__("a7") = n;
  register long r0 __asm__("a0") = a0;
  __asm__ volatile("ecall" : "+r"(r0) : "r"(r7) : "memory");
  return r0;
}

static inline long w_call2(long n, long a0, long a1) {
  register long r7 __asm__("a7") = n;
  register long r0 __asm__("a0") = a0;
  register long r1 __asm__("a1") = a1;
  __asm__ volatile("ecall" : "+r"(r0) : "r"(r7), "r"(r1) : "memory");
  return r0;
}

static int streq(const char *a, const char *b) {
  while (*a && *a == *b) {
    a++;
    b++;
  }
  return *a == *b;
}

static int cstrlen(const char *s) {
  int n = 0;
  while (s[n]) n++;
  return n;
}

static void write_all(const char *s, int len) {
  int off = 0;
  while (off < len) {
    long n = w_call2(2, (long)(s + off), len - off);
    if (n < 0) return;
    if (n == 0) {
      w_call0(4);
      continue;
    }
    off += (int)n;
  }
}

static void write_str(const char *s) { write_all(s, cstrlen(s)); }

int main(void) {
  char line[128];
  int pos = 0;
  for (;;) {
    char ch = 0;
    long n = w_call2(1, (long)&ch, 1);
    if (n <= 0) {
      w_call0(4);
      continue;
    }
    if (ch == '\r') continue;
    if (ch != '\n') {
      if (pos < (int)sizeof(line) - 1) line[pos++] = ch;
      continue;
    }
    line[pos] = '\0';
    pos = 0;
    if (streq(line, "uci")) {
      write_str("id name MockUCI\nuciok\n");
    } else if (streq(line, "isready")) {
      write_str("readyok\n");
    } else if (streq(line, "go")) {
      (void)w_call0(3);
      write_str("bestmove e2e4\n");
    } else if (streq(line, "oobptr")) {
      long rc = w_call2(2, (long)0xF0000000u, 8);
      if (rc == -1) write_str("ptrerr\n");
    } else if (streq(line, "flood")) {
      char chunk[256];
      for (int i = 0; i < 256; i++) chunk[i] = 'X';
      for (int k = 0; k < 40; k++) write_all(chunk, 256);
      write_str("\ndone\n");
    } else if (streq(line, "fault")) {
      volatile uint32_t *bad = (volatile uint32_t *)0xF0000000u;
      *bad = 1;
    } else if (streq(line, "quit")) {
      w_call1(0, 0);
    }
  }
  return 0;
}
