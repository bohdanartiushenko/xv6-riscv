#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  int pid = fork();
  if (pid == 0) {
    int s = socket();
    bind(s, "server");
    printf("server: waiting for message...\n");
    char buf[64];
    int n = recvfrom(s, buf, sizeof(buf));
    printf("server: got ");
    write(1, buf, n);
    printf("\n");
    exit(0);
  }

  pause(5);
  int s = socket();
  bind(s, "client");
  sendto(s, "hello from socket!", 18, "server");
  printf("client: sent message\n");
  wait(0);
  exit(0);
}
