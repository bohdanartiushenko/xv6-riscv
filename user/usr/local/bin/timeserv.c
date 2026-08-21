#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fcntl.h"

static constexpr char FIFO_PATH[] = "/time_fifo";

int
main(int argc, char *argv[])
{
  char buf[64];
  int fd, n;

  mkfifo(FIFO_PATH);

  for(;;) {
    fd = open(FIFO_PATH, O_RDONLY);
    n = read(fd, buf, sizeof(buf));
    close(fd);

    if(n <= 0)
      continue;

    int pid = fork();
    if(pid == 0) {
      fd = open(FIFO_PATH, O_WRONLY);
      close(1);
      dup(fd);
      close(fd);
      char *args[] = { "date", 0 };
      char *env[] = { 0 };
      exec("/usr/local/bin/date", args, env);
      exit(1);
    }
    wait(0);
  }
}
