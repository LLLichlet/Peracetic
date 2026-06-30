//! The format engine.

use std::ptr;
use winapi::um::processenv::GetStdHandle;
use winapi::um::fileapi::WriteFile;
use winapi::shared::minwindef::LPCVOID;

use crate::str::String_View;

const WINMAGICFORCONSOLEFD: u32 = 10;

pub const STDINFD: u32 = 0;
pub const STDOUTFD: u32 = 1;
pub const ERRORFD: u32 = 2;

#[unsafe(no_mangle)]
pub extern "C" fn print(fd: u32, s: String_View) -> i32 {
    unsafe {
        let handle = GetStdHandle(0u32.wrapping_sub(WINMAGICFORCONSOLEFD + fd));
        if handle.is_null() {
            return -1;
        }

        let mut written: u32 = 0;
        let ret = WriteFile(
            handle,
            s.ptr as LPCVOID,
            s.len as u32,
            &mut written,
            ptr::null_mut(),
        );
        if ret == 0 {
            return -1;
        }
        written as i32
    }
}
