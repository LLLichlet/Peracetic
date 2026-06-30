//! The defination of fat pointer String_View and methods on it.

use std::ptr;

#[repr(C)]
#[derive(Clone, Copy, PartialEq, Eq)]
pub struct String_View {
    pub ptr: *const u8,
    pub len: usize,
}

pub const NULL_SV: String_View = String_View {
    ptr: ptr::null_mut(),
    len: usize::MAX,
};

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
pub extern "C" fn sv_from_slice(ptr: *const u8, len: usize) -> String_View {
    String_View { ptr, len }
}

#[unsafe(no_mangle)]
pub extern "C" fn sv_from_cstr(ptr: *const u8) -> String_View {
    sv_from_slice(ptr, char_ptr_len(ptr))
}

#[unsafe(no_mangle)]
pub extern "C" fn sv_is_nll(sv: String_View) -> bool {
    sv == NULL_SV
}

#[unsafe(no_mangle)]
pub extern "C" fn sv_is_empty(sv: String_View) -> bool {
    sv.len == 0
}

#[unsafe(no_mangle)]
pub extern "C" fn sv_eq(sv1: String_View, sv2: String_View) -> bool {
    sv1 == sv2
}

#[unsafe(no_mangle)]
pub extern "C" fn sv_starts_with(sv: String_View, pre: String_View) -> bool {
    unsafe {
        let mut off: usize = 0;
        while (*(sv.ptr.add(off)) == *(pre.ptr.add(off))) && (off < pre.len) {
            off += 1;
        }

        off == pre.len
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn sv_ends_with(sv: String_View, suf: String_View) -> bool {
    unsafe {
        let mut off: usize = 1;
        while (*(sv.ptr.add(sv.len - off)) == *(suf.ptr.add(suf.len - off))) && (off < suf.len + 1)
        {
            off += 1;
        }

        off == (suf.len + 1)
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn sv_slice(sv: String_View, start: usize, end: usize) -> String_View {
    unsafe {
        String_View {
            ptr: sv.ptr.add(start),
            len: end - start,
        }
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn sv_strip_prefix(sv: String_View, pre: String_View) -> String_View {
    if sv_starts_with(sv, pre) {
        return sv_slice(sv, pre.len, sv.len);
    }

    sv
}

#[unsafe(no_mangle)]
pub extern "C" fn sv_strip_suffix(sv: String_View, suf: String_View) -> String_View {
    if sv_ends_with(sv, suf) {
        return sv_slice(sv, 0, sv.len - suf.len);
    }

    sv
}

#[unsafe(no_mangle)]
pub extern "C" fn sv_trim(sv: String_View) -> String_View {
    let mut start: usize = 0;
    let mut end: usize = sv.len;

    unsafe {
        while start < end && *(sv.ptr.add(start)) < 33u8 {
            start += 1;
        }

        while end > start && *(sv.ptr.add(end - 1)) < 33u8 {
            end -= 1;
        }
    }

    sv_slice(sv, start, end)
}
