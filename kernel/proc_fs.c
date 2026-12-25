#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "fs.h"
#include "file.h"
#include "proc.h"
#include "defs.h"

#define PROC_INTERRUPTS 0
#define PROC_MEMINFO    1
#define PROC_STAT       2
#define PROC_CPUINFO    3
#define PROC_VMSTAT     4
#define PROC_PID_MAX    5
#define BUFSIZE         2048

extern struct proc proc[NPROC];
extern uint ticks;

static int
bputc(char *buf, int pos, int max, char c)
{
  if (pos < max)
    buf[pos] = c;
  return pos + 1;
}

static int
bputs(char *buf, int pos, int max, char *s)
{
  while (*s)
    pos = bputc(buf, pos, max, *s++);
  return pos;
}

static int
bputu64(char *buf, int pos, int max, uint64 x, int width)
{
  char tmp[20];
  int i = 0;
  if (x == 0)
    tmp[i++] = '0';
  else
    while (x) {
      tmp[i++] = '0' + (x % 10);
      x /= 10;
    }
  int pad = width - i;
  while (pad-- > 0)
    pos = bputc(buf, pos, max, ' ');
  while (--i >= 0)
    pos = bputc(buf, pos, max, tmp[i]);
  return pos;
}

static int
bputd(char *buf, int pos, int max, int x, int width)
{
  char tmp[12];
  int i = 0;
  int neg = 0;
  if (x < 0) {
    neg = 1;
    x = -x;
  }
  if (x == 0)
    tmp[i++] = '0';
  else
    while (x) {
      tmp[i++] = '0' + (x % 10);
      x /= 10;
    }
  if (neg)
    tmp[i++] = '-';
  int pad = width - i;
  while (pad-- > 0)
    pos = bputc(buf, pos, max, ' ');
  while (--i >= 0)
    pos = bputc(buf, pos, max, tmp[i]);
  return pos;
}

static int
gen_interrupts(char *buf, int max)
{
  int pos = 0;

  // Header
  pos = bputs(buf, pos, max, "           ");
  for (int i = 0; i < NCPU; i++) {
    pos = bputs(buf, pos, max, "CPU");
    pos = bputd(buf, pos, max, i, 0);
    pos = bputs(buf, pos, max, "       ");
  }
  pos = bputc(buf, pos, max, '\n');

  // Per-IRQ lines
  for (int irq = 0; irq < NIRQ; irq++) {
    uint64 total = 0;
    for (int c = 0; c < NCPU; c++)
      total += irqcounts[irq].count[c];
    if (total == 0)
      continue;

    char *name;
    switch (irq) {
    case VIRTIO0_IRQ:
      name = "virtio-blk";
      break;
    case UART0_IRQ:
      name = "serial";
      break;
    default:
      name = "???";
      break;
    }

    pos = bputd(buf, pos, max, irq, 3);
    pos = bputs(buf, pos, max, ":  ");
    for (int c = 0; c < NCPU; c++)
      pos = bputu64(buf, pos, max, irqcounts[irq].count[c], 10);
    pos = bputs(buf, pos, max, "  PLIC  ");
    pos = bputs(buf, pos, max, name);
    pos = bputc(buf, pos, max, '\n');
  }

  // Timer line
  pos = bputs(buf, pos, max, "LOC:  ");
  for (int c = 0; c < NCPU; c++)
    pos = bputu64(buf, pos, max, timer_ticks[c], 10);
  pos = bputs(buf, pos, max, "  Local timer\n");

  return pos < max ? pos : max;
}

static int
gen_meminfo(char *buf, int max)
{
  int pos = 0;
  uint64 total = (uint64)(PHYSTOP - KERNBASE);
  uint64 free = kfreemem();
  uint64 used = total - free;

  // Output in kB like Linux
  pos = bputs(buf, pos, max, "MemTotal:       ");
  pos = bputu64(buf, pos, max, total / 1024, 0);
  pos = bputs(buf, pos, max, " kB\n");

  pos = bputs(buf, pos, max, "MemFree:        ");
  pos = bputu64(buf, pos, max, free / 1024, 0);
  pos = bputs(buf, pos, max, " kB\n");

  pos = bputs(buf, pos, max, "MemUsed:        ");
  pos = bputu64(buf, pos, max, used / 1024, 0);
  pos = bputs(buf, pos, max, " kB\n");

  return pos < max ? pos : max;
}

static int
gen_vmstat(char *buf, int max)
{
  int pos = 0;

  pos = bputs(buf, pos, max, "pgfault ");
  pos = bputu64(buf, pos, max, vmstat.pgfault, 0);
  pos = bputc(buf, pos, max, '\n');

  pos = bputs(buf, pos, max, "pgalloc ");
  pos = bputu64(buf, pos, max, vmstat.pgalloc, 0);
  pos = bputc(buf, pos, max, '\n');

  pos = bputs(buf, pos, max, "pgfree ");
  pos = bputu64(buf, pos, max, vmstat.pgfree, 0);
  pos = bputc(buf, pos, max, '\n');

  uint64 free_pages = kfreemem() / PGSIZE;
  pos = bputs(buf, pos, max, "nr_free_pages ");
  pos = bputu64(buf, pos, max, free_pages, 0);
  pos = bputc(buf, pos, max, '\n');

  return pos < max ? pos : max;
}

static int
gen_cpuinfo(char *buf, int max)
{
  int pos = 0;

  for (int i = 0; i < NCPU; i++) {
    pos = bputs(buf, pos, max, "processor\t: ");
    pos = bputd(buf, pos, max, i, 0);
    pos = bputc(buf, pos, max, '\n');

    pos = bputs(buf, pos, max, "hart\t\t: ");
    pos = bputd(buf, pos, max, i, 0);
    pos = bputc(buf, pos, max, '\n');

    pos = bputs(buf, pos, max, "isa\t\t: rv64gc\n");
    pos = bputs(buf, pos, max, "mmu\t\t: sv39\n");
    pos = bputs(buf, pos, max, "model name\t: QEMU RISC-V virt\n");
    pos = bputs(buf, pos, max, "clock\t\t: 10000000\n");
    pos = bputc(buf, pos, max, '\n');
  }

  return pos < max ? pos : max;
}

static int
gen_stat(char *buf, int max)
{
  int pos = 0;

  // Aggregate CPU line (sum of all CPUs)
  uint64 total_ticks = 0;
  for (int c = 0; c < NCPU; c++)
    total_ticks += timer_ticks[c];
  // Linux format: cpu user nice system idle iowait irq softirq
  // xv6 doesn't track these separately, report all as "system"
  pos = bputs(buf, pos, max, "cpu  0 0 ");
  pos = bputu64(buf, pos, max, total_ticks, 0);
  pos = bputs(buf, pos, max, " 0 0 0 0 0 0 0\n");

  // Per-CPU lines
  for (int c = 0; c < NCPU; c++) {
    pos = bputs(buf, pos, max, "cpu");
    pos = bputd(buf, pos, max, c, 0);
    pos = bputs(buf, pos, max, " 0 0 ");
    pos = bputu64(buf, pos, max, timer_ticks[c], 0);
    pos = bputs(buf, pos, max, " 0 0 0 0 0 0 0\n");
  }

  // Total interrupts
  uint64 total_intr = total_ticks;
  for (int irq = 0; irq < NIRQ; irq++)
    for (int c = 0; c < NCPU; c++)
      total_intr += irqcounts[irq].count[c];
  pos = bputs(buf, pos, max, "intr ");
  pos = bputu64(buf, pos, max, total_intr, 0);
  pos = bputc(buf, pos, max, '\n');

  // Context switches - not tracked, report 0
  pos = bputs(buf, pos, max, "ctxt 0\n");

  // Boot time (not tracked, report 0)
  pos = bputs(buf, pos, max, "btime 0\n");

  // Process counts
  int running = 0, total_procs = 0, blocked = 0;
  for (int i = 0; i < NPROC; i++) {
    if (proc[i].state != UNUSED) {
      total_procs++;
      if (proc[i].state == RUNNING || proc[i].state == RUNNABLE)
        running++;
      if (proc[i].state == SLEEPING)
        blocked++;
    }
  }
  pos = bputs(buf, pos, max, "processes ");
  pos = bputd(buf, pos, max, total_procs, 0);
  pos = bputc(buf, pos, max, '\n');

  pos = bputs(buf, pos, max, "procs_running ");
  pos = bputd(buf, pos, max, running, 0);
  pos = bputc(buf, pos, max, '\n');

  pos = bputs(buf, pos, max, "procs_blocked ");
  pos = bputd(buf, pos, max, blocked, 0);
  pos = bputc(buf, pos, max, '\n');

  return pos < max ? pos : max;
}

static int
gen_pid_max(char *buf, int max)
{
  int pos = 0;
  pos = bputd(buf, pos, max, NPROC, 0);
  pos = bputc(buf, pos, max, '\n');
  return pos < max ? pos : max;
}

static int
procfsread(int user_dst, uint64 dst, int n)
{
  char buf[BUFSIZE];

  struct proc *p = myproc();
  struct file *f = 0;

  for (int fd = 0; fd < NOFILE; fd++) {
    if (p->ofile[fd] && p->ofile[fd]->major == PROCFS) {
      f = p->ofile[fd];
      break;
    }
  }
  if (f == 0)
    return -1;

  int off = f->off;
  int minor_num = f->ip->minor;
  int len = 0;

  switch (minor_num) {
  case PROC_INTERRUPTS:
    len = gen_interrupts(buf, BUFSIZE);
    break;
  case PROC_MEMINFO:
    len = gen_meminfo(buf, BUFSIZE);
    break;
  case PROC_STAT:
    len = gen_stat(buf, BUFSIZE);
    break;
  case PROC_CPUINFO:
    len = gen_cpuinfo(buf, BUFSIZE);
    break;
  case PROC_VMSTAT:
    len = gen_vmstat(buf, BUFSIZE);
    break;
  case PROC_PID_MAX:
    len = gen_pid_max(buf, BUFSIZE);
    break;
  default:
    return -1;
  }

  if (off >= len)
    return 0;
  int count = len - off;
  if (count > n)
    count = n;
  if (either_copyout(user_dst, dst, buf + off, count) == -1)
    return -1;
  f->off += count;
  return count;
}

static int
procfswrite(int user_dst, uint64 dst, int n)
{
  return -1;
}

void
procfsinit(void)
{
  devsw[PROCFS].read = procfsread;
  devsw[PROCFS].write = procfswrite;
}
