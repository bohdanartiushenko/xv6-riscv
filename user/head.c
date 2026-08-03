#include "kernel/types.h"
#include "user/user.h"
#include "kernel/fcntl.h"

int
main(int argc, char *argv[])
{
  int n = 10;
  int fd = 0;
  char buf[512];

  if (argc > 1 && argv[1][0] == '-') {
    n = atoi(argv[1] + 1);
    argc--;
    argv++;
  }

  if (argc > 1) {
    fd = open(argv[1], O_RDONLY);
    if (fd < 0) {
      fprintf(2, "head: cannot open %s\n", argv[1]);
      exit(1);
    }
  }

  while (n > 0) {
    int toread = n < (int)sizeof(buf) ? n : (int)sizeof(buf);
    int r = read(fd, buf, toread);
    if (r <= 0)
      break;
    write(1, buf, r);
    n -= r;
  }

  if (fd > 0)
    close(fd);
  exit(0);
}
