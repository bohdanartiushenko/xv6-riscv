#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  int t = time();
  printf("seconds since epoch: %d\n", t);
  exit(0);
}
