#![no_std]
#![no_main]

#[path = "xv6.rs"]
mod xv6;
use xv6::*;

#[no_mangle]
pub extern "C" fn main() -> i32 {
    printf(b"hello from rust\n\0");
    exit(0)
}
