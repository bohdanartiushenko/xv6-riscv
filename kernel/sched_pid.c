// Deterministic scheduler policy: always run the RUNNABLE process with the
// highest pid first.  Built with -DPID_RUNNER (make qemu PID_RUNNER=1).
// Comparable to a strict static-priority policy (SCHED_FIFO, see
// sched(7): https://man7.org/linux/man-pages/man7/sched.7.html) where the
// priority is the pid, so the choice depends on no timing or randomness.
#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "spinlock.h"
#include "proc.h"
#include "defs.h"

#ifdef PID_RUNNER

extern struct proc proc[NPROC];

// Return the RUNNABLE process with the largest pid, with its lock held,
// or 0 if none.
struct proc *
sched_pick(void)
{
  struct proc *best = 0;

  for (struct proc *p = proc; p < &proc[NPROC]; p++) {
    acquire(&p->lock);
    if (p->state == RUNNABLE && (best == 0 || p->pid > best->pid)) {
      if (best)
        release(&best->lock);
      best = p;               // keep its lock held
      continue;
    }
    release(&p->lock);
  }
  return best;
}

#endif
