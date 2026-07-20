//! The definition of fat pointer String_View and methods on it.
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
pub extern "C" fn sv_is_null(sv: String_View) -> bool {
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

#[unsafe(no_mangle)]
pub extern "C" fn sv_find(sv: String_View, pat: String_View) -> usize {
    unsafe {
        if pat.len == 0 {
            return 0;
        }

        if pat.len > sv.len {
            return usize::MAX;
        }

        let mut shift: [usize; 256] = [pat.len; 256];

        for i in 0..(pat.len - 1) {
            let byte = *(pat.ptr.add(i));
            *shift.get_unchecked_mut(byte as usize) = pat.len - i - 1;
        }

        let mut pos: usize = 0;
        while pos <= sv.len - pat.len {
            let mut j = pat.len - 1;
            while j > 0 && *(pat.ptr.add(j)) == *(sv.ptr.add(pos + j)) {
                j -= 1;
            }

            if j == 0 && *pat.ptr == *(sv.ptr.add(pos)) {
                return pos;
            }

            let last_byte = *(sv.ptr.add(pos + pat.len - 1));
            pos += *shift.get_unchecked(last_byte as usize);
        }
    }

    usize::MAX
}

#[unsafe(no_mangle)]
pub extern "C" fn sv_contains(sv: String_View, pat: String_View) -> bool {
    sv_find(sv, pat) != usize::MAX
}
