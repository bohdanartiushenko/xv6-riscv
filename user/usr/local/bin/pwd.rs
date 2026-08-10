#![no_std]
#![no_main]

#[path = "xv6.rs"]
mod xv6;
use xv6::ffi::*;

const DIRSIZ: usize = 14;

#[repr(C)]
struct Dirent {
    inum: u16,
    name: [u8; DIRSIZ],
}

#[repr(C)]
struct Stat {
    dev: i32,
    ino: u32,
    typ: i16,
    nlink: i16,
    size: u64,
}

unsafe fn get_ino(path: *const u8) -> u32 {
    let mut st: Stat = core::mem::zeroed();
    stat(path, &mut st as *mut Stat as *mut u8);
    st.ino
}

#[no_mangle]
pub unsafe extern "C" fn main(_argc: i32, _argv: *const *const u8) -> i32 {
    let mut path: [u8; 512] = [0; 512];
    let mut depth: usize = 0;
    let mut components: [[u8; DIRSIZ]; 32] = [[0; DIRSIZ]; 32];

    loop {
        let cur_ino = get_ino(b".\0".as_ptr());
        let parent_ino = get_ino(b"..\0".as_ptr());

        if cur_ino == parent_ino {
            break;
        }

        chdir(b"..\0".as_ptr());

        let fd = open(b".\0".as_ptr(), 0);
        if fd < 0 {
            printf(b"pwd: cannot open parent\n\0".as_ptr());
            exit(1);
        }

        let de_size = core::mem::size_of::<Dirent>() as i32;
        let mut de: Dirent = core::mem::zeroed();
        while read(fd, &mut de as *mut Dirent as *mut u8, de_size) == de_size {
            if de.inum as u32 == cur_ino {
                let mut i = 0;
                while i < DIRSIZ && de.name[i] != 0 {
                    components[depth][i] = de.name[i];
                    i += 1;
                }
                break;
            }
        }
        close(fd);
        depth += 1;
    }

    if depth == 0 {
        printf(b"/\n\0".as_ptr());
        exit(0);
    }

    let mut pos: usize = 0;
    let mut d = depth;
    while d > 0 {
        d -= 1;
        path[pos] = b'/';
        pos += 1;
        let mut i = 0;
        while i < DIRSIZ && components[d][i] != 0 {
            path[pos] = components[d][i];
            pos += 1;
            i += 1;
        }
    }
    path[pos] = b'\n';
    path[pos + 1] = 0;
    printf(b"%s\0".as_ptr(), path.as_ptr());
    exit(0)
}
