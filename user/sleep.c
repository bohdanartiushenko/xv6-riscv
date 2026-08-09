#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[], char *envp[])
{
  if (argc != 2) {
    printf("usage: sleep <ticks>\n");
    exit(1);
  }
  pause(atoi(argv[1]));
  exit(0);
}
