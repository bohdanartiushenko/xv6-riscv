#![no_std]
#![no_main]

#[path = "xv6.rs"]
mod xv6;
use xv6::ffi::*;

#[repr(C)]
struct Stat {
    dev: i32,
    ino: u32,
    typ: i16,
    nlink: i16,
    size: u64,
}

#[no_mangle]
pub unsafe extern "C" fn main(argc: i32, argv: *const *const u8) -> i32 {
    if argc < 2 {
        printf(b"usage: stat <file>...\n\0".as_ptr());
        exit(1);
    }
    let mut i = 1;
    while i < argc {
        let path = *argv.offset(i as isize);
        let mut st: Stat = core::mem::zeroed();
        if stat(path, &mut st as *mut Stat as *mut u8) < 0 {
            printf(b"stat: cannot stat '%s'\n\0".as_ptr(), path);
            i += 1;
            continue;
        }
        let typ = match st.typ {
            1 => b"directory\0".as_ptr(),
            2 => b"regular file\0".as_ptr(),
            3 => b"device\0".as_ptr(),
            4 => b"fifo\0".as_ptr(),
            _ => b"unknown\0".as_ptr(),
        };
        printf(b"  File: %s\n\0".as_ptr(), path);
        printf(b"  Size: %d    %s\n\0".as_ptr(), st.size as i32, typ);
        printf(b"Device: %d    Inode: %d    Links: %d\n\0".as_ptr(),
               st.dev, st.ino as i32, st.nlink as i32);
        i += 1;
    }
    exit(0)
}
