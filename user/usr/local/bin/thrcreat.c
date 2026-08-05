#include "kernel/types.h"
#include "user/user.h"

volatile int done = 0;

void
worker(void *arg)
{
  int id = (int)(uint64)arg;
  printf("thread_create test: thread %d running\n", id);
  done = 1;
}

int
main(int argc, char *argv[])
{
  printf("createtest: testing thread_create()\n");
  thread_create(worker, (void *)7);
  wait(0);
  if (done)
    printf("createtest: PASSED\n");
  else
    printf("createtest: FAILED\n");
  exit(0);
}
