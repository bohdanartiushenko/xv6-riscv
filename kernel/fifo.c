#include "types.h"
#include "param.h"
#include "riscv.h"
#include "defs.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "fs.h"
#include "stat.h"
#include "file.h"
#include "pipe.h"
#include "proc.h"
#include "fcntl.h"

extern struct inode *create(char *, short, short, short);

uint64
sys_mkfifo(void)
{
  char path[MAXPATH];
  struct inode *ip;

  begin_op();
  if (argstr(0, path, MAXPATH) < 0) {
    end_op();
    return -1;
  }
  ip = create(path, T_FIFO, 0, 0);
  if (ip == 0) {
    end_op();
    return -1;
  }
  iunlockput(ip);
  end_op();
  return 0;
}

struct pipe *
fifo_get_pipe(struct inode *ip)
{
  struct pipe *pi = (struct pipe *)(uint64)ip->addrs[0];
  if (pi == 0) {
    pi = (struct pipe *)kalloc();
    if (pi == 0)
      return 0;
    memset(pi, 0, sizeof(*pi));
    initlock(&pi->lock, "fifo");
    pi->readopen = 1;
    pi->writeopen = 1;
    ip->addrs[0] = (uint)(uint64)pi;
  }
  return pi;
}
