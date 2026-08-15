// Scheduler policy: pick the next process for a CPU to run.
//
// Default is round-robin: scan the process table in order, resuming where
// this CPU left off (the behaviour of the original xv6 scheduler loop).
// Built with -DRANDOM_RUNNER (make qemu RANDOM_RUNNER=1) it instead picks
// one RUNNABLE process uniformly at random; with -DPID_RUNNER the
// deterministic highest-pid-first policy in sched_pid.c is used instead.
#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "spinlock.h"
#include "proc.h"
#include "defs.h"

extern struct proc proc[NPROC];

#ifdef RANDOM_RUNNER

// Per-CPU xorshift64 state, seeded lazily from the time CSR.
static uint64 seed[NCPU];

static uint64
rand_next(void)
{
  uint64 *s = &seed[cpuid()];

  if (*s == 0)
    *s = r_time() | 1;
  *s ^= *s << 13;
  *s ^= *s >> 7;
  *s ^= *s << 17;
  return *s;
}

// Return a random RUNNABLE process with its lock held, or 0 if none.
struct proc *
sched_pick(void)
{
  struct proc *cand[NPROC];
  int n = 0;

  for (struct proc *p = proc; p < &proc[NPROC]; p++)
    if (p->state == RUNNABLE)
      cand[n++] = p;

  while (n > 0) {
    int i = rand_next() % n;
    struct proc *p = cand[i];

    acquire(&p->lock);
    if (p->state == RUNNABLE)
      return p;
    release(&p->lock);
    cand[i] = cand[--n];
  }
  return 0;
}

#elif !defined(PID_RUNNER) // round-robin

static int next[NCPU];

// Return the next RUNNABLE process in table order with its lock held,
// or 0 if none.
struct proc *
sched_pick(void)
{
  int *cur = &next[cpuid()];

  for (int k = 0; k < NPROC; k++) {
    struct proc *p = &proc[(*cur + k) % NPROC];

    acquire(&p->lock);
    if (p->state == RUNNABLE) {
      *cur = (*cur + k + 1) % NPROC;
      return p;
    }
    release(&p->lock);
  }
  return 0;
}

#endif
