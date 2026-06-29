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

const STD_INPUT_HANDLE: u32 = -10i32 as u32;
const STD_OUTPUT_HANDLE: u32 = -11i32 as u32;
const STD_ERROR_HANDLE: u32 = -12i32 as u32;

#[unsafe(no_mangle)]
pub extern "C" fn print(buf: *const u8, len: usize) -> i32 {
    unsafe {
        let handle = GetStdHandle(STD_OUTPUT_HANDLE);
        if handle == ptr::null_mut() {
            return -1;
        }

        let mut written: u32 = 0;
        let ret = WriteFile(handle, buf, len as u32, &mut written, ptr::null_mut());
        if ret == 0 {
            return -1;
        }
        written as i32
    }
}
