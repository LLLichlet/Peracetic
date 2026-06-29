//! first try

use std::ffi::c_void;
use std::ptr;

#[link(name = "kernel32")]
unsafe extern "system" {
    fn GetStdHandle(nStdHandle: u32) -> *mut c_void;
    fn WriteFile(
        hFile: *mut c_void,
        lpBuffer: *const u8,
        nNumberOfBytesToWrite: u32,
        lpNumberOfBytesWritten: *mut u32,
        lpOverlapped: *mut c_void,
    ) -> i32;
}
const WINMAGICFORCONSOLEFD: u32 = 10;

pub const STDINFD: u32 = 0;
pub const STDOUTFD: u32 = 1;
pub const ERRORFD: u32 = 2;

#[repr(C)]
pub struct Str {
    ptr: *const u8,
    len: usize,
}

#[unsafe(no_mangle)]
pub extern "C" fn str_from_slice(ptr: *const u8, len: usize) -> Str {
    Str { ptr, len }
}

#[unsafe(no_mangle)]
pub extern "C" fn char_ptr_len(ptr: *const u8) -> usize {
    unsafe {
        if ptr == ptr::null_mut() {
            return usize::MAX;
        }

        let mut len: usize = 0;
        while *(ptr.add(len)) != 0 {
            len += 1;
        }

        len
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn str_from_cstr(ptr: *const u8) -> Str {
    str_from_slice(ptr, char_ptr_len(ptr))
}

#[unsafe(no_mangle)]
pub extern "C" fn str_raw(str: Str) -> *const u8 {
    str.ptr
}


#[unsafe(no_mangle)]
pub extern "C" fn str_len(str: Str) -> usize {
    str.len
}

#[unsafe(no_mangle)]
pub extern "C" fn print(fd: u32, s: Str) -> i32 {
    unsafe {
        let handle = GetStdHandle(0u32.wrapping_sub(WINMAGICFORCONSOLEFD + fd));
        if handle == ptr::null_mut() {
            return -1;
        }

        let mut written: u32 = 0;
        let ret = WriteFile(handle, s.ptr, s.len as u32, &mut written, ptr::null_mut());
        if ret == 0 {
            return -1;
        }
        written as i32
    }
}
