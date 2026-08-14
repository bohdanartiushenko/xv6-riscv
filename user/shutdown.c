#include "kernel/types.h"
#include "kernel/signal.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  int pid = getpid();

  printf("The system is going down NOW!\n");

  // Kill all processes except init (pid 1) and ourselves
  for (int i = 2; i < 64; i++) {
    if (i != pid)
      kill(i, SIGKILL);
  }

  // Wait for children to exit
  while (wait(0) >= 0)
    ;

  sync();
  reboot(0);
  exit(0);
}
