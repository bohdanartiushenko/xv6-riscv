#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  sync();
  reboot(1);
  exit(0);
}
