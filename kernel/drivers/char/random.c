#include "types.h"
#include "param.h"
#include "riscv.h"
#include "defs.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "fs.h"
#include "file.h"
#include "proc.h"

static int
randomread(int user_dst, uint64 dst, int n)
{
  char buf[64];
  for (int i = 0; i < n; i += sizeof(buf)) {
    int chunk = n - i < (int)sizeof(buf) ? n - i : (int)sizeof(buf);
    for (int j = 0; j < chunk; j++)
      buf[j] = (char)(r_time() >> j);
    if (either_copyout(user_dst, dst + i, buf, chunk) == -1)
      return -1;
  }
  return n;
}

static int
randomwrite(int user_src, uint64 src, int n)
{
  return n;
}

void
randominit(void)
{
  devsw[RANDOM].read = randomread;
  devsw[RANDOM].write = randomwrite;
}
