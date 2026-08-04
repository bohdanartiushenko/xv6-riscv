#include "types.h"
#include "param.h"
#include "riscv.h"
#include "defs.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "fs.h"
#include "file.h"

#define RAMDISK_SIZE (64 * 1024)

static char ram[RAMDISK_SIZE];
static struct spinlock ramlock;

static int
ramdiskread(int user_dst, uint64 dst, int n)
{
  acquire(&ramlock);
  if (n > RAMDISK_SIZE)
    n = RAMDISK_SIZE;
  if (either_copyout(user_dst, dst, ram, n) == -1) {
    release(&ramlock);
    return -1;
  }
  release(&ramlock);
  return n;
}

static int
ramdiskwrite(int user_src, uint64 src, int n)
{
  acquire(&ramlock);
  if (n > RAMDISK_SIZE)
    n = RAMDISK_SIZE;
  if (either_copyin(ram, user_src, src, n) == -1) {
    release(&ramlock);
    return -1;
  }
  release(&ramlock);
  return n;
}

void
ramdiskinit(void)
{
  initlock(&ramlock, "ramdisk");
  memset(ram, 0, RAMDISK_SIZE);
  devsw[RAMDISK].read = ramdiskread;
  devsw[RAMDISK].write = ramdiskwrite;
}
