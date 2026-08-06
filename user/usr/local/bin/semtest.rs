#![no_std]
#![no_main]

#[path = "xv6.rs"]
mod xv6;
use xv6::*;

#[no_mangle]
pub extern "C" fn main() -> i32 {
    let sem = sem_open(b"test\0", 0);
    printf(b"semtest: created semaphore\n\0");

    let pid = fork();
    if pid == 0 {
        pause(10);
        printf(b"child: posting\n\0");
        sem_post(sem);
        exit(0);
    }

    printf(b"parent: waiting...\n\0");
    sem_wait(sem);
    printf(b"parent: got it!\n\0");
    wait();
    exit(0);
}
