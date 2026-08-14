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

// Send signal to a process (called from kill syscall)
void
sigdeliver(struct proc *p, int signum)
{
  if (signum < 1 || signum >= NSIG)
    return;
  p->sig_pending |= (1 << signum);
}

// Check and deliver pending signals before returning to userspace.
// Called from usertrap after handling the trap, before returning.
// Returns 1 if a signal was delivered (epc was modified), 0 otherwise.
int
sig_check(struct proc *p)
{
  if (p->sig_pending == 0)
    return 0;

  for (int sig = 1; sig < NSIG; sig++) {
    if (!(p->sig_pending & (1 << sig)))
      continue;

    p->sig_pending &= ~(1 << sig);

    // SIGKILL is always fatal
    if (sig == SIGKILL) {
      setkilled(p);
      return 0;
    }

    uint64 handler = p->sig_handler[sig];

    // SIG_IGN: discard
    if (handler == SIG_IGN)
      continue;

    // SIG_DFL: terminate
    if (handler == SIG_DFL) {
      setkilled(p);
      return 0;
    }

    // User handler: save trapframe and divert to handler.
    // Build a frame on the user stack:
    //   [saved trapframe (288 bytes)]
    //   [signum (8 bytes, aligned)]
    //   [return address = sigreturn trampoline]
    //
    // We place a sigreturn ecall sequence on the stack itself
    // (li a7, SYS_sigreturn; ecall) so no separate trampoline page needed.

    // Save current trapframe
    if (p->sig_saved == 0) {
      p->sig_saved = (struct trapframe *)kalloc();
      if (p->sig_saved == 0) {
        setkilled(p);
        return 0;
      }
    }
    memmove(p->sig_saved, p->trapframe, sizeof(struct trapframe));

    // Build sigreturn code on user stack
    // Instructions: li a7, SYS_sigreturn (lui+addi or just addi since < 2048)
    //               ecall
    // RISC-V encoding:
    //   addi a7, x0, 105  -> 0x06900893
    //   ecall              -> 0x00000073
    uint64 sp = p->trapframe->sp;
    sp -= 16; // space for sigreturn code (16-byte aligned)
    uint32 code[2];
    code[0] = 0x06900893; // li a7, 105 (SYS_sigreturn)
    code[1] = 0x00000073; // ecall
    uint64 retaddr = sp;
    if (copyout(p->pagetable, sp, (char *)code, sizeof(code)) < 0) {
      setkilled(p);
      return 0;
    }

    // Set up registers for signal handler call
    p->trapframe->epc = handler;
    p->trapframe->a0 = sig;       // first argument: signal number
    p->trapframe->ra = retaddr;   // return to sigreturn code
    p->trapframe->sp = sp;

    return 1;
  }
  return 0;
}

// sigreturn syscall: restore saved trapframe
uint64
sys_signal(void)
{
  int signum;
  uint64 handler;
  struct proc *p = myproc();

  argint(0, &signum);
  argaddr(1, &handler);

  if (signum < 1 || signum >= NSIG || signum == SIGKILL)
    return (uint64)-1;

  uint64 old = p->sig_handler[signum];
  p->sig_handler[signum] = handler;
  return old;
}

uint64
sys_sigreturn(void)
{
  struct proc *p = myproc();

  if (p->sig_saved == 0)
    return (uint64)-1;

  memmove(p->trapframe, p->sig_saved, sizeof(struct trapframe));
  kfree((void *)p->sig_saved);
  p->sig_saved = 0;

  return p->trapframe->a0;
}
