#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "pstat.h"
#include "vm.h"

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  kexit(n);
  return 0; // not reached
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_fork(void)
{
  return kfork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return kwait(p);
}

uint64
sys_sbrk(void)
{
  uint64 addr;
  int t;
  int n;

  argint(0, &n);
  argint(1, &t);
  addr = myproc()->sz;

  if (t == SBRK_EAGER || n < 0) {
    if (growproc(n) < 0) {
      return -1;
    }
  } else {
    // Lazily allocate memory for this process: increase its memory
    // size but don't allocate memory. If the processes uses the
    // memory, vmfault() will allocate it.
    if (addr + n < addr)
      return -1;
    if (addr + n > TRAPFRAME)
      return -1;
    myproc()->sz += n;
  }
  return addr;
}

uint64
sys_pause(void)
{
  int n;
  uint ticks0;

  argint(0, &n);
  if (n < 0)
    n = 0;
  acquire(&tickslock);
  ticks0 = ticks;
  while (ticks - ticks0 < n) {
    if (killed(myproc())) {
      release(&tickslock);
      return -1;
    }
    sleep(&ticks, &tickslock);
  }
  release(&tickslock);
  return 0;
}

uint64
sys_kill(void)
{
  int pid, sig;

  argint(0, &pid);
  argint(1, &sig);
  if (sig < 1 || sig >= NSIG)
    sig = SIGKILL;
  return kkill(pid, sig);
}

// return how many clock tick interrupts have occurred
// since start.
uint64
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}

uint64
sys_getprocs(void)
{
  uint64 addr;
  int max;
  struct proc *p;
  struct pstat ps;
  int count = 0;

  argaddr(0, &addr);
  argint(1, &max);

  extern struct proc proc[];

  for (p = proc; p < &proc[NPROC] && count < max; p++) {
    acquire(&p->lock);
    if (p->state != UNUSED) {
      ps.pid = p->pid;
      ps.ppid = p->parent ? p->parent->pid : 0;
      ps.state = p->state;
      ps.sz = p->sz;
      safestrcpy(ps.name, p->name, sizeof(ps.name));
      if (copyout(myproc()->pagetable, addr + count * sizeof(ps),
                  (char *)&ps, sizeof(ps)) < 0) {
        release(&p->lock);
        return -1;
      }
      count++;
    }
    release(&p->lock);
  }
  return count;
}

uint64
sys_reboot(void)
{
  int cmd;
  argint(0, &cmd);
  volatile uint32 *test = (volatile uint32 *)VIRT_TEST;
  if (cmd == 0)
    *test = 0x5555; // poweroff
  else
    *test = 0x7777; // reset
  return 0;
}

uint64
sys_interrupts(void)
{
  uint64 addr;
  argaddr(0, &addr);

  struct proc *p = myproc();

  if (copyout(p->pagetable, addr, (char *)irqcounts, sizeof(irqcounts)) < 0)
    return -1;

  if (copyout(p->pagetable, addr + sizeof(irqcounts), (char *)timer_ticks,
              sizeof(timer_ticks)) < 0)
    return -1;

  return 0;
}

uint64
sys_clone(void)
{
  uint64 fn, stack, arg;
  argaddr(0, &fn);
  argaddr(1, &stack);
  argaddr(2, &arg);
  return kclone(fn, stack, arg);
}

uint64
sys_time(void)
{
  return rtc_time();
}

uint64
sys_beep(void)
{
  virtio_snd_beep();
  return 0;
}
