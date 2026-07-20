//! The abstract writer with optional buffering.
//!
//! Peracetic is a non-standard C stdlib.
//! Copyright (C) 2026 lllichlet
//!
//! This program is free software: you can redistribute it and/or modify
//! it under the terms of the GNU General Public License as published by
//! the Free Software Foundation, either version 3 of the License, or
//! (at your option) any later version.
//!
//! This program is distributed in the hope that it will be useful,
//! but WITHOUT ANY WARRANTY; without even the implied warranty of
//! MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//! GNU General Public License for more details.
//! You should have received a copy of the GNU General Public License
//! along with this program.  If not, see <https://www.gnu.org/licenses/>.

use std::ffi::c_void;

use crate::str::String_View;

#[repr(C)]
#[derive(Clone, Copy)]
pub struct Io_Writer {
    pub ctx: *mut c_void,
    pub write_fn: unsafe extern "C" fn(*mut c_void, *const u8, usize) -> i32,
}

#[cfg(windows)]
mod platform {
    use std::ffi::c_void;
    use winapi::shared::minwindef::{BOOL, DWORD, LPCVOID, LPDWORD};
    use winapi::um::fileapi::WriteFile;
    use winapi::um::processenv::GetStdHandle;
    use winapi::um::winbase::{STD_ERROR_HANDLE, STD_OUTPUT_HANDLE};
    use winapi::um::winnt::HANDLE;

    pub unsafe fn fd_write(ctx: *mut c_void, data: *const u8, len: usize) -> i32 {
        unsafe {
            if ctx.is_null() {
                return -1;
            }
            let mut written: DWORD = 0;
            let ret: BOOL = WriteFile(
                ctx as HANDLE,
                data as LPCVOID,
                len as DWORD,
                &mut written as LPDWORD,
                std::ptr::null_mut(),
            );
            if ret == 0 {
                return -1;
            }
            written as i32
        }
    }

    pub fn stdout_raw() -> *mut c_void {
        unsafe { GetStdHandle(STD_OUTPUT_HANDLE) as *mut c_void }
    }

    pub fn stderr_raw() -> *mut c_void {
        unsafe { GetStdHandle(STD_ERROR_HANDLE) as *mut c_void }
    }
}

#[cfg(unix)]
mod platform {
    use std::ffi::c_void;

    extern "C" {
        fn write(fd: i32, buf: *const c_void, count: usize) -> isize;
    }

    pub unsafe fn fd_write(ctx: *mut c_void, data: *const u8, len: usize) -> i32 {
        unsafe { write(ctx as i32, data as *const c_void, len) as i32 }
    }

    pub fn stdout_raw() -> *mut c_void {
        1usize as *mut c_void
    }

    pub fn stderr_raw() -> *mut c_void {
        2usize as *mut c_void
    }
}

unsafe extern "C" fn fd_write(ctx: *mut c_void, data: *const u8, len: usize) -> i32 {
    unsafe { platform::fd_write(ctx, data, len) }
}

#[repr(C)]
pub struct Io_BufWriter {
    pub inner: Io_Writer,
    pub buf: *mut u8,
    pub cap: usize,
    pub len: usize,
}

unsafe extern "C" fn buf_write(ctx: *mut c_void, data: *const u8, len: usize) -> i32 {
    unsafe {
        let bw = &mut *(ctx as *mut Io_BufWriter);
        let avail = bw.cap - bw.len;

        if len <= avail {
            std::ptr::copy_nonoverlapping(data, bw.buf.add(bw.len), len);
            bw.len += len;
            return len as i32;
        }

        if bw.len > 0 {
            let ret = (bw.inner.write_fn)(bw.inner.ctx, bw.buf, bw.len);
            if ret < 0 {
                return ret;
            }
            bw.len = 0;
        }

        if len >= bw.cap {
            return (bw.inner.write_fn)(bw.inner.ctx, data, len);
        }

        std::ptr::copy_nonoverlapping(data, bw.buf, len);
        bw.len = len;
        len as i32
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn iow_stdout() -> Io_Writer {
    Io_Writer { ctx: platform::stdout_raw(), write_fn: fd_write }
}

#[unsafe(no_mangle)]
pub extern "C" fn iow_stderr() -> Io_Writer {
    Io_Writer { ctx: platform::stderr_raw(), write_fn: fd_write }
}

#[unsafe(no_mangle)]
pub extern "C" fn iw_write(w: Io_Writer, s: String_View) -> i32 {
    unsafe { (w.write_fn)(w.ctx, s.ptr, s.len) }
}

#[unsafe(no_mangle)]
pub extern "C" fn iobw_init(bw: *mut Io_BufWriter, inner: Io_Writer, buf: *mut u8, cap: usize) {
    unsafe {
        (*bw).inner = inner;
        (*bw).buf = buf;
        (*bw).cap = cap;
        (*bw).len = 0;
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn iobw_writer(bw: *mut Io_BufWriter) -> Io_Writer {
    Io_Writer { ctx: bw as *mut c_void, write_fn: buf_write }
}

#[unsafe(no_mangle)]
pub extern "C" fn iobw_flush(bw: *mut Io_BufWriter) -> i32 {
    unsafe {
        let bw = &mut *bw;
        if bw.len == 0 {
            return 0;
        }
        let ret = (bw.inner.write_fn)(bw.inner.ctx, bw.buf, bw.len);
        if ret >= 0 {
            bw.len = 0;
        }
        ret
    }
}
