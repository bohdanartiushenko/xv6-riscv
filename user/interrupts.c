#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fcntl.h"

int
main(int argc, char *argv[])
{
  int fd = open("proc/interrupts", O_RDONLY);
  if (fd < 0) {
    fd = open("/proc/interrupts", O_RDONLY);
  }
  if (fd < 0) {
    fprintf(2, "interrupts: cannot open /proc/interrupts\n");
    exit(1);
  }

  char buf[2048];
  int n;
  while ((n = read(fd, buf, sizeof(buf))) > 0)
    write(1, buf, n);

  close(fd);
  exit(0);
}
