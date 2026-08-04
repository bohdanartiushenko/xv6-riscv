#include "types.h"
#include "param.h"
#include "riscv.h"
#include "defs.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "fs.h"
#include "file.h"

static int
nullread(int user_dst, uint64 dst, int n)
{
  return 0;
}

static int
nullwrite(int user_src, uint64 src, int n)
{
  return n;
}

void
nullinit(void)
{
  devsw[DEVNULL].read = nullread;
  devsw[DEVNULL].write = nullwrite;
}
