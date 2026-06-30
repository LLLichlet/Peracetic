//! The defination of fat pointer String_View and methods on it.

#[repr(C)]
pub struct String_View {
    pub ptr: *const u8,
    pub len: usize,
}

#[unsafe(no_mangle)]
pub extern "C" fn sv_from_slice(ptr: *const u8, len: usize) -> String_View {
    String_View { ptr, len }
}

fn char_ptr_len(ptr: *const u8) -> usize {
    unsafe {
        if ptr.is_null() {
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
pub extern "C" fn sv_from_cstr(ptr: *const u8) -> String_View {
    sv_from_slice(ptr, char_ptr_len(ptr))
}
