#include "kernel/types.h"
#include "kernel/pstat.h"
#include "user/user.h"

static char *
statename(int state)
{
  switch (state) {
  case 1: return "used";
  case 2: return "sleep";
  case 3: return "ready";
  case 4: return "run";
  case 5: return "zombie";
  default: return "???";
  }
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
