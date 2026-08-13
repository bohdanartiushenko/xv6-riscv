// init: The initial user-level program

#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/spinlock.h"
#include "kernel/sleeplock.h"
#include "kernel/fs.h"
#include "kernel/file.h"
#include "user/user.h"
#include "kernel/fcntl.h"

char *argv[] = {"sh", 0};

int
main(void)
{
  int pid, wpid;

  if (open("console", O_RDWR) < 0) {
    mknod("console", CONSOLE, 0);
    open("console", O_RDWR);
  }
  dup(0); // stdout
  dup(0); // stderr

  printf("init /proc\n");

  mkdir("proc");
  mknod("proc/interrupts", PROCFS, 0);
  mknod("proc/meminfo", PROCFS, 1);
  mknod("proc/stat", PROCFS, 2);
  mknod("proc/cpuinfo", PROCFS, 3);
  mknod("proc/vmstat", PROCFS, 4);
  mkdir("proc/sys");
  mkdir("proc/sys/kernel");
  mknod("proc/sys/kernel/pid_max", PROCFS, 5);

  printf("init devices\n");
  mkdir("dev");
  mknod("dev/random", RANDOM, 0);
  mknod("dev/null", DEVNULL, 0);
  mknod("dev/ram0", RAMDISK, 0);

  mkdir("etc");
  int fd = open("etc/os-release", O_RDWR | O_CREATE | O_TRUNC);
  if (fd >= 0) {
    write(fd, "NAME=xv6\n", 9);
    write(fd, "ID=xv6\n", 7);
    write(fd, "VERSION_ID=1\n", 13);
    write(fd, "PRETTY_NAME=\"xv6 (RISC-V)\"\n", 27);
    close(fd);
  }

  for (;;) {
    printf("init: starting sh\n");
    pid = fork();
    if (pid < 0) {
      printf("init: fork failed\n");
      exit(1);
    }
    if (pid == 0) {
      exec("sh", argv, 0);
      printf("init: exec sh failed\n");
      exit(1);
    }

    for (;;) {
      // this call to wait() returns if the shell exits,
      // or if a parentless process exits.
      wpid = wait((int *)0);
      if (wpid == pid) {
        // the shell exited; restart it.
        break;
      } else if (wpid < 0) {
        printf("init: wait returned an error\n");
        exit(1);
      } else {
        // it was a parentless process; do nothing.
      }
    }
  }
}
