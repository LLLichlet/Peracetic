//! The defination of fat pointer Str and methods on it.

use std::ptr;

#[repr(C)]
pub struct Str {
    pub ptr: *const u8,
    pub len: usize,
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
