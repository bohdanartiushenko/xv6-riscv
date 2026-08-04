#![allow(dead_code)]

use core::panic::PanicInfo;

#[repr(C)]
pub struct Stat {
    pub dev: i32,
    pub ino: u32,
    pub typ: i16,
    pub nlink: i16,
    pub size: u64,
}

pub const T_DIR: i16 = 1;
pub const T_FILE: i16 = 2;
pub const T_DEVICE: i16 = 3;

pub const O_RDONLY: i32 = 0;
pub const O_WRONLY: i32 = 1;
pub const O_RDWR: i32 = 2;
pub const O_CREATE: i32 = 0x200;

mod ffi {
    use super::Stat;
    extern "C" {
        pub fn printf(fmt: *const u8, ...) -> i32;
        pub fn fprintf(fd: i32, fmt: *const u8, ...) -> i32;
        pub fn exit(code: i32) -> !;
        pub fn fork() -> i32;
        pub fn wait(status: *mut i32) -> i32;
        pub fn pipe(fds: *mut i32) -> i32;
        pub fn read(fd: i32, buf: *mut u8, n: i32) -> i32;
        pub fn write(fd: i32, buf: *const u8, n: i32) -> i32;
        pub fn close(fd: i32) -> i32;
        pub fn kill(pid: i32) -> i32;
        pub fn exec(path: *const u8, argv: *const *const u8) -> i32;
        pub fn open(path: *const u8, omode: i32) -> i32;
        pub fn mknod(path: *const u8, major: i16, minor: i16) -> i32;
        pub fn unlink(path: *const u8) -> i32;
        pub fn fstat(fd: i32, st: *mut Stat) -> i32;
        pub fn link(old: *const u8, new: *const u8) -> i32;
        pub fn mkdir(path: *const u8) -> i32;
        pub fn chdir(path: *const u8) -> i32;
        pub fn dup(fd: i32) -> i32;
        pub fn getpid() -> i32;
        pub fn sbrk(n: i32) -> *mut u8;
        pub fn pause(ticks: i32) -> i32;
        pub fn uptime() -> i32;
        pub fn sync() -> i32;
        pub fn stat(path: *const u8, st: *mut Stat) -> i32;
        pub fn gets(buf: *mut u8, max: i32) -> *mut u8;
        pub fn strcmp(s1: *const u8, s2: *const u8) -> i32;
        pub fn strlen(s: *const u8) -> u32;
        pub fn memset(dst: *mut u8, c: i32, n: u32) -> *mut u8;
        pub fn memcpy(dst: *mut u8, src: *const u8, n: u32) -> *mut u8;
        pub fn memmove(dst: *mut u8, src: *const u8, n: i32) -> *mut u8;
        pub fn memcmp(s1: *const u8, s2: *const u8, n: u32) -> i32;
        pub fn atoi(s: *const u8) -> i32;
        pub fn malloc(n: u32) -> *mut u8;
        pub fn free(p: *mut u8);
    }
}

// System calls

pub fn printf(fmt: &[u8]) -> i32 {
    unsafe { ffi::printf(fmt.as_ptr()) }
}

pub fn fprintf(fd: i32, fmt: &[u8]) -> i32 {
    unsafe { ffi::fprintf(fd, fmt.as_ptr()) }
}

pub fn exit(code: i32) -> ! {
    unsafe { ffi::exit(code) }
}

pub fn fork() -> i32 {
    unsafe { ffi::fork() }
}

pub fn wait() -> i32 {
    unsafe { ffi::wait(core::ptr::null_mut()) }
}

pub fn wait_status(status: &mut i32) -> i32 {
    unsafe { ffi::wait(status as *mut i32) }
}

pub fn pipe() -> (i32, [i32; 2]) {
    let mut fds = [0i32; 2];
    let ret = unsafe { ffi::pipe(fds.as_mut_ptr()) };
    (ret, fds)
}

pub fn read(fd: i32, buf: &mut [u8]) -> i32 {
    unsafe { ffi::read(fd, buf.as_mut_ptr(), buf.len() as i32) }
}

pub fn write(fd: i32, buf: &[u8]) -> i32 {
    unsafe { ffi::write(fd, buf.as_ptr(), buf.len() as i32) }
}

pub fn close(fd: i32) -> i32 {
    unsafe { ffi::close(fd) }
}

pub fn kill(pid: i32) -> i32 {
    unsafe { ffi::kill(pid) }
}

pub fn exec(path: &[u8], argv: &[*const u8]) -> i32 {
    unsafe { ffi::exec(path.as_ptr(), argv.as_ptr()) }
}

pub fn open(path: &[u8], omode: i32) -> i32 {
    unsafe { ffi::open(path.as_ptr(), omode) }
}

pub fn mknod(path: &[u8], major: i16, minor: i16) -> i32 {
    unsafe { ffi::mknod(path.as_ptr(), major, minor) }
}

pub fn unlink(path: &[u8]) -> i32 {
    unsafe { ffi::unlink(path.as_ptr()) }
}

pub fn fstat(fd: i32, st: &mut Stat) -> i32 {
    unsafe { ffi::fstat(fd, st as *mut Stat) }
}

pub fn stat(path: &[u8], st: &mut Stat) -> i32 {
    unsafe { ffi::stat(path.as_ptr(), st as *mut Stat) }
}

pub fn link(old: &[u8], new: &[u8]) -> i32 {
    unsafe { ffi::link(old.as_ptr(), new.as_ptr()) }
}

pub fn mkdir(path: &[u8]) -> i32 {
    unsafe { ffi::mkdir(path.as_ptr()) }
}

pub fn chdir(path: &[u8]) -> i32 {
    unsafe { ffi::chdir(path.as_ptr()) }
}

pub fn dup(fd: i32) -> i32 {
    unsafe { ffi::dup(fd) }
}

pub fn getpid() -> i32 {
    unsafe { ffi::getpid() }
}

pub fn sbrk(n: i32) -> *mut u8 {
    unsafe { ffi::sbrk(n) }
}

pub fn pause(ticks: i32) -> i32 {
    unsafe { ffi::pause(ticks) }
}

pub fn uptime() -> i32 {
    unsafe { ffi::uptime() }
}

pub fn sync() -> i32 {
    unsafe { ffi::sync() }
}

// Library functions

pub fn gets(buf: &mut [u8]) -> *mut u8 {
    unsafe { ffi::gets(buf.as_mut_ptr(), buf.len() as i32) }
}

pub fn strcmp(s1: &[u8], s2: &[u8]) -> i32 {
    unsafe { ffi::strcmp(s1.as_ptr(), s2.as_ptr()) }
}

pub fn strlen(s: &[u8]) -> u32 {
    unsafe { ffi::strlen(s.as_ptr()) }
}

pub fn memset(dst: &mut [u8], c: i32) {
    unsafe { ffi::memset(dst.as_mut_ptr(), c, dst.len() as u32); }
}

pub fn memcpy(dst: &mut [u8], src: &[u8]) {
    let n = if dst.len() < src.len() { dst.len() } else { src.len() };
    unsafe { ffi::memcpy(dst.as_mut_ptr(), src.as_ptr(), n as u32); }
}

pub fn memmove(dst: &mut [u8], src: &[u8]) {
    let n = if dst.len() < src.len() { dst.len() } else { src.len() };
    unsafe { ffi::memmove(dst.as_mut_ptr(), src.as_ptr(), n as i32); }
}

pub fn memcmp(s1: &[u8], s2: &[u8]) -> i32 {
    let n = if s1.len() < s2.len() { s1.len() } else { s2.len() };
    unsafe { ffi::memcmp(s1.as_ptr(), s2.as_ptr(), n as u32) }
}

pub fn atoi(s: &[u8]) -> i32 {
    unsafe { ffi::atoi(s.as_ptr()) }
}

pub fn malloc(n: u32) -> *mut u8 {
    unsafe { ffi::malloc(n) }
}

pub fn free(p: *mut u8) {
    unsafe { ffi::free(p) }
}

#[panic_handler]
fn panic(_: &PanicInfo) -> ! {
    exit(1)
}
