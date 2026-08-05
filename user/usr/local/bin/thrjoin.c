#include "kernel/types.h"
#include "user/user.h"

volatile int counter = 0;

void
worker(void *arg)
{
  int id = (int)(uint64)arg;
  for (int i = 0; i < 100; i++)
    counter++;
  printf("thread %d done, counter=%d\n", id, counter);
}

int
main(int argc, char *argv[])
{
  printf("threadtest: starting 3 threads\n");

  int t1 = thread_create(worker, (void *)1);
  int t2 = thread_create(worker, (void *)2);
  int t3 = thread_create(worker, (void *)3);

  thread_join(t1);
  thread_join(t2);
  thread_join(t3);

  printf("threadtest: all done, counter=%d\n", counter);
  exit(0);
}
