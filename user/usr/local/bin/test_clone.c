#include "kernel/types.h"
#include "user/user.h"

volatile int shared = 0;

void
child_fn(void *arg)
{
  shared = 42;
  printf("clone child: set shared=%d\n", shared);
  exit(0);
}

char stack[4096];

int
main(int argc, char *argv[])
{
  printf("clonetest: testing raw clone()\n");
  int pid = clone(child_fn, stack + sizeof(stack), 0);
  if (pid < 0) {
    printf("clone failed\n");
    exit(1);
  }
  wait(0);
  printf("clonetest: parent sees shared=%d\n", shared);
  if (shared == 42)
    printf("clonetest: PASSED\n");
  else
    printf("clonetest: FAILED\n");
  exit(0);
}
