#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#include "user/user.h"

int
main(int argc, char *argv[], char *envp[])
{
  int src, dst, n;
  char buf[512];

  if (argc != 3) {
    printf("usage: cp src dst\n");
    exit(1);
  }

  src = open(argv[1], O_RDONLY);
  if (src < 0) {
    printf("cp: cannot open %s\n", argv[1]);
    exit(1);
  }

  dst = open(argv[2], O_CREATE | O_WRONLY | O_TRUNC);
  if (dst < 0) {
    printf("cp: cannot create %s\n", argv[2]);
    close(src);
    exit(1);
  }

  while ((n = read(src, buf, sizeof(buf))) > 0)
    write(dst, buf, n);

  close(src);
  close(dst);
  exit(0);
}
