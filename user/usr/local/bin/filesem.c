#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "user/user.h"

    #define LOCKFILE "/tmp/filesem.lock"

    static void lock(void) {
        char buf;
        int fd;
        while (1) {
            fd = open(LOCKFILE, O_RDONLY);
            if (fd >= 0) {
                if (read(fd, &buf, 1) == 1) {
                    close(fd);
                    fd = open(LOCKFILE, O_WRONLY | O_TRUNC);
                    if (fd >= 0) {
                        close(fd);
                        return;
                    }
                }
                close(fd);
            }
            sleep(1);
        }
    }

    static void unlock(void) {
        int fd = open(LOCKFILE, O_WRONLY | O_TRUNC);
        if (fd >= 0) {
            write(fd, "1", 1);
            close(fd);
        }
    }

int main(void) {
    int fd = open(LOCKFILE, O_CREATE | O_WRONLY | O_TRUNC);
    if (fd < 0) {
        fprintf(2, "open failed\n");
        exit(1);
    }
    write(fd, "1", 1);
    close(fd);

    for (int i = 0; i < 5; i++) {
        if (fork() == 0) {
            lock();
            printf("child %d: locked\n", getpid());
            unlock();
            exit(0);
        }
    }

    for (int i = 0; i < 5; i++)
        wait(0);

    unlink(LOCKFILE);
    exit(0);
}
