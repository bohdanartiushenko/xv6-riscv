#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fcntl.h"

int
main(int argc, char *argv[])
{
  mkfifo("testfifo");
  printf("fifotest: created FIFO\n");

  int pid = fork();
  if (pid == 0) {
    int fd = open("testfifo", O_WRONLY);
    write(fd, "hello from fifo!", 16);
    close(fd);
    exit(0);
  }

  int fd = open("testfifo", O_RDONLY);
  char buf[64];
  int n = read(fd, buf, sizeof(buf));
  close(fd);
  wait(0);

  printf("fifotest: read ");
  write(1, buf, n);
  printf("\n");
  exit(0);
}
