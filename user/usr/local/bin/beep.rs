#![no_std]
#![no_main]

#[path = "xv6.rs"]
mod xv6;
use xv6::*;

#[no_mangle]
pub extern "C" fn main() -> i32 {
    let pid = fork();
    if pid == 0 {
        unsafe { ffi::beep(); }
        exit(0);
    }
    pause(100);
    unsafe { ffi::kill(pid); }
    wait();
    printf(b"beep!\n\0");
    exit(0);
}
