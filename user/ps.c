#include "kernel/types.h"
#include "kernel/pstat.h"
#include "user/user.h"

static const char *
statename(int state)
{
  static const char *const names[] = {
    "???", "used", "sleep", "ready", "run", "zombie",
  };

  if (state < 1 || state >= (int)(sizeof(names) / sizeof(names[0])))
    return names[0];
  return names[state];
}

int
main(int argc, char *argv[])
{
  struct pstat procs[NPROC_MAX];
  int n = getprocs(procs, NPROC_MAX);
  if (n < 0) {
    printf("getprocs failed\n");
    exit(1);
  }

  printf("PID\tPPID\tSTATE\tSIZE\tNAME\n");
  for (int i = 0; i < n; i++) {
    printf("%d\t%d\t%s\t%d\t%s\n",
           procs[i].pid, procs[i].ppid,
           statename(procs[i].state),
           (int)procs[i].sz, procs[i].name);
  }
  exit(0);
}
