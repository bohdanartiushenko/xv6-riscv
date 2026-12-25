// printftest: exercise every conversion vprintf() understands.
#include "kernel/types.h"
#include "user/user.h"

int
main(void)
{
  printf("d   %d %d %d\n", 0, -42, 2147483647);
  printf("ld  %ld %ld\n", 1234567890123L, -1234567890123L);
  printf("lld %lld\n", -1234567890123LL);
  printf("u   %u\n", 4294967295u);
  printf("lu  %lu\n", 18446744073709551615UL);
  printf("llu %llu\n", 18446744073709551615ULL);
  printf("x   %x %x\n", 0, 0xdeadbeef);
  printf("lx  %lx\n", 0xcafebabedeadbeefUL);
  printf("llx %llx\n", 0xcafebabedeadbeefULL);
  printf("p   %p\n", (void *)0x80001000UL);
  printf("c   %c%c\n", 'o', 'k');
  char *nul = getenv("NO_SUCH_VAR_XYZ");   // 0 at runtime, opaque to -Wformat
  printf("s   %s %s\n", "str", nul);
  printf("pct %% end\n");
  char *bad = "bad %z end\n";
  printf("%s", bad);
  printf("no-args\n");
  exit(0);
}
