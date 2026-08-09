#![no_std]
#![no_main]

#[path = "xv6.rs"]
mod xv6;
use xv6::ffi;
use xv6::ffi::*;
use xv6::{O_CREATE, O_RDONLY, O_TRUNC, O_WRONLY, SEEK_SET};

#[no_mangle]
pub unsafe extern "C" fn main(argc: i32, argv: *const *const u8) -> i32 {
    let mut inf: *const u8 = core::ptr::null();
    let mut outf: *const u8 = core::ptr::null();
    let mut bs: i32 = 512;
    let mut skip: i32 = 0;
    let mut count: i32 = -1;

    let mut i = 1;
    while i < argc {
        let arg = *argv.offset(i as isize);
        if starts_with(arg, b"if=") {
            inf = arg.offset(3);
        } else if starts_with(arg, b"of=") {
            outf = arg.offset(3);
        } else if starts_with(arg, b"bs=") {
            bs = ffi::atoi(arg.offset(3));
        } else if starts_with(arg, b"skip=") {
            skip = ffi::atoi(arg.offset(5));
        } else if starts_with(arg, b"count=") {
            count = ffi::atoi(arg.offset(6));
        }
        i += 1;
    }

    let ifd = if inf.is_null() { 0 } else { open(inf, O_RDONLY) };
    let ofd = if outf.is_null() { 1 } else { open(outf, O_CREATE | O_WRONLY | O_TRUNC) };

    if ifd < 0 || ofd < 0 {
        printf(b"dd: cannot open file\n\0".as_ptr());
        exit(1);
    }

    if skip > 0 {
        lseek(ifd, skip * bs, SEEK_SET);
    }

    let mut buf = [0u8; 512];
    let mut blocks = 0;
    loop {
        if count >= 0 && blocks >= count {
            break;
        }
        let toread = if bs > 512 { 512 } else { bs };
        let n = read(ifd, buf.as_mut_ptr(), toread);
        if n <= 0 {
            break;
        }
        write(ofd, buf.as_ptr(), n);
        blocks += 1;
    }

    if !inf.is_null() { close(ifd); }
    if !outf.is_null() { close(ofd); }

    printf(b"%d+0 records in\n%d+0 records out\n\0".as_ptr(), blocks, blocks);
    exit(0)
}

unsafe fn starts_with(s: *const u8, prefix: &[u8]) -> bool {
    let mut i = 0;
    while i < prefix.len() {
        if *s.offset(i as isize) != prefix[i] {
            return false;
        }
        i += 1;
    }
    true
}
