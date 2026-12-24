#include "kernel/types.h"
#include "user/user.h"

#define SEM_NAME "semtest"

int main(void) {
    int s = sem_open(SEM_NAME, 1);
    if (s < 0) {
        fprintf(2, "sem_open failed\n");
        exit(1);
    }

    for (int i = 0; i < 5; i++) {
        if (fork() == 0) {
            sem_wait(s);
            printf("child %d: in critical section\n", getpid());
            sem_post(s);
            exit(0);
        }
    }

    for (int i = 0; i < 5; i++)
        wait(0);

    exit(0);
}
