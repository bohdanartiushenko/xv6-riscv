#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/signal.h"
#include "user/user.h"

volatile int got_signal = 0;

void handler(int sig)
{
  got_signal = sig;
}

int main(void)
{
  printf("signal test\n");

  // Register handler for SIGUSR1
  signal(SIGUSR1, handler);

  // Fork child that sends SIGUSR1 to parent
  int ppid = getpid();
  int pid = fork();
  if (pid == 0) {
    // child sends signal to parent
    pause(5);
    kill(ppid, SIGUSR1);
    exit(0);
  }

  // Parent waits for signal
  while (got_signal == 0)
    pause(1);

  if (got_signal == SIGUSR1)
    printf("PASS: received SIGUSR1\n");
  else
    printf("FAIL: got signal %d\n", got_signal);

  wait(0);
  exit(0);
}
