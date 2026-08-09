#![allow(dead_code)]

use core::panic::PanicInfo;

pub mod ffi {
    extern "C" {
        pub fn printf(fmt: *const u8, ...) -> i32;
        pub fn exit(code: i32) -> !;
        pub fn fork() -> i32;
        pub fn wait(status: *mut i32) -> i32;
        pub fn pipe(fds: *mut i32) -> i32;
        pub fn read(fd: i32, buf: *mut u8, n: i32) -> i32;
        pub fn write(fd: i32, buf: *const u8, n: i32) -> i32;
        pub fn close(fd: i32) -> i32;
        pub fn kill(pid: i32) -> i32;
        pub fn exec(path: *const u8, argv: *const *const u8, envp: *const *const u8) -> i32;
        pub fn open(path: *const u8, omode: i32) -> i32;
        pub fn mknod(path: *const u8, major: i16, minor: i16) -> i32;
        pub fn unlink(path: *const u8) -> i32;
        pub fn link(old: *const u8, new: *const u8) -> i32;
        pub fn mkdir(path: *const u8) -> i32;
        pub fn chdir(path: *const u8) -> i32;
        pub fn dup(fd: i32) -> i32;
        pub fn getpid() -> i32;
        pub fn pause(ticks: i32) -> i32;
        pub fn uptime() -> i32;
        pub fn sync() -> i32;
        pub fn sem_open(name: *const u8, value: i32) -> i32;
        pub fn sem_wait(id: i32) -> i32;
        pub fn sem_post(id: i32) -> i32;
        pub fn mkfifo(path: *const u8) -> i32;
        pub fn socket() -> i32;
        pub fn bind(id: i32, name: *const u8) -> i32;
        pub fn sendto(id: i32, buf: *const u8, len: i32, dest: *const u8) -> i32;
        pub fn recvfrom(id: i32, buf: *mut u8, maxlen: i32) -> i32;
        pub fn clone(fn_ptr: unsafe extern "C" fn(*mut u8), stack: *mut u8, arg: *mut u8) -> i32;
        pub fn thread_create(fn_ptr: unsafe extern "C" fn(*mut u8), arg: *mut u8) -> i32;
        pub fn thread_join(tid: i32) -> i32;
        pub fn time() -> i32;
        pub fn beep() -> i32;
        pub fn lseek(fd: i32, offset: i32, whence: i32) -> i32;
        pub fn stat(path: *const u8, st: *mut u8) -> i32;
        pub fn atoi(s: *const u8) -> i32;
        pub fn getenv(name: *const u8) -> *mut u8;
        pub fn setenv(name: *const u8, value: *const u8) -> i32;
    }
}

pub const O_RDONLY: i32 = 0;
pub const O_WRONLY: i32 = 1;
pub const O_RDWR: i32 = 2;
pub const O_CREATE: i32 = 0x200;
pub const O_TRUNC: i32 = 0x400;

pub const SEEK_SET: i32 = 0;
pub const SEEK_CUR: i32 = 1;
pub const SEEK_END: i32 = 2;

pub fn printf(fmt: &[u8]) -> i32 { unsafe { ffi::printf(fmt.as_ptr()) } }
pub fn exit(code: i32) -> ! { unsafe { ffi::exit(code) } }
pub fn fork() -> i32 { unsafe { ffi::fork() } }
pub fn wait() -> i32 { unsafe { ffi::wait(core::ptr::null_mut()) } }
pub fn read(fd: i32, buf: &mut [u8]) -> i32 { unsafe { ffi::read(fd, buf.as_mut_ptr(), buf.len() as i32) } }
pub fn write(fd: i32, buf: &[u8]) -> i32 { unsafe { ffi::write(fd, buf.as_ptr(), buf.len() as i32) } }
pub fn open(path: &[u8], omode: i32) -> i32 { unsafe { ffi::open(path.as_ptr(), omode) } }
pub fn close(fd: i32) -> i32 { unsafe { ffi::close(fd) } }
pub fn pause(ticks: i32) -> i32 { unsafe { ffi::pause(ticks) } }
pub fn mkfifo(path: &[u8]) -> i32 { unsafe { ffi::mkfifo(path.as_ptr()) } }
pub fn socket() -> i32 { unsafe { ffi::socket() } }
pub fn bind(id: i32, name: &[u8]) -> i32 { unsafe { ffi::bind(id, name.as_ptr()) } }
pub fn sendto(id: i32, buf: &[u8], dest: &[u8]) -> i32 { unsafe { ffi::sendto(id, buf.as_ptr(), buf.len() as i32, dest.as_ptr()) } }
pub fn recvfrom(id: i32, buf: &mut [u8]) -> i32 { unsafe { ffi::recvfrom(id, buf.as_mut_ptr(), buf.len() as i32) } }
pub fn sem_open(name: &[u8], value: i32) -> i32 { unsafe { ffi::sem_open(name.as_ptr(), value) } }
pub fn sem_wait(id: i32) -> i32 { unsafe { ffi::sem_wait(id) } }
pub fn sem_post(id: i32) -> i32 { unsafe { ffi::sem_post(id) } }
pub fn thread_create(f: unsafe extern "C" fn(*mut u8), arg: *mut u8) -> i32 { unsafe { ffi::thread_create(f, arg) } }
pub fn thread_join(tid: i32) -> i32 { unsafe { ffi::thread_join(tid) } }
pub fn time() -> i32 { unsafe { ffi::time() } }
pub fn beep() -> i32 { unsafe { ffi::beep() } }
pub fn lseek(fd: i32, offset: i32, whence: i32) -> i32 { unsafe { ffi::lseek(fd, offset, whence) } }
pub fn unlink(path: &[u8]) -> i32 { unsafe { ffi::unlink(path.as_ptr()) } }
pub fn getenv(name: &[u8]) -> *mut u8 { unsafe { ffi::getenv(name.as_ptr()) } }
pub fn setenv(name: &[u8], value: &[u8]) -> i32 { unsafe { ffi::setenv(name.as_ptr(), value.as_ptr()) } }

#[panic_handler]
fn panic(_: &PanicInfo) -> ! {
    exit(1)
}
