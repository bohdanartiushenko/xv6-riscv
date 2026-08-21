// schedorder: demonstrate the random scheduler (kernel/sched_random.c).
//
// Forks N children that all block on a "gate" pipe, then releases them at
// once.  The order in which they report back is the order the scheduler
// picked them.  Round-robin yields (nearly) the same order every round;
// the random scheduler shuffles it.
#include "kernel/types.h"
#include "user/user.h"

constexpr int NKIDS = 8;

int
main(int argc, char *argv[])
{
  int rounds = (argc > 1) ? atoi(argv[1]) : 5;

  for (int r = 0; r < rounds; r++) {
    int gate[2], report[2];

    if (pipe(gate) < 0 || pipe(report) < 0) {
      fprintf(2, "schedorder: pipe failed\n");
      exit(1);
    }

    for (int i = 0; i < NKIDS; i++) {
      if (fork() == 0) {
        char c;
        close(gate[1]);
        close(report[0]);
        read(gate[0], &c, 1);       // block until the parent opens the gate
        char id = '0' + i;
        write(report[1], &id, 1);
        exit(0);
      }
    }
    close(gate[0]);
    close(report[1]);

    // Release all children at once.
    char buf[NKIDS];
    memset(buf, 'g', NKIDS);
    write(gate[1], buf, NKIDS);
    close(gate[1]);

    printf("round %d order:", r);
    for (int i = 0; i < NKIDS; i++) {
      char id;
      if (read(report[0], &id, 1) != 1)
        break;
      printf(" %c", id);
    }
    printf("\n");
    close(report[0]);

    for (int i = 0; i < NKIDS; i++)
      wait(0);
  }
  exit(0);
}
