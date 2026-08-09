#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#include "user/user.h"

int
main(int argc, char *argv[], char *envp[])
{
  if (argc != 3) {
    printf("usage: mv src dst\n");
    exit(1);
  }

  if (link(argv[1], argv[2]) < 0) {
    printf("mv: cannot move %s to %s\n", argv[1], argv[2]);
    exit(1);
  }
  unlink(argv[1]);
  exit(0);
}
