/*
 * Wrapper around FileDescriptorTable::Create(const std::vector<int>&,
 * const ErrorCallback&) in libandroid_runtime.
 *
 * proot leaks its own descriptors into the guest's /proc/<pid>/fd listing, so
 * the fd vector handed to the zygote contains numbers that do not exist.  The
 * table then aborts the child ("Unable to stat N").  The C part filters the
 * vector, this file preserves the C++ return-value ABI (hidden sret pointer in
 * x8) and tail-branches into the original implementation.
 */
    .text
    .hidden g_create
    .global _ZN19FileDescriptorTable6CreateERKNSt3__16vectorIiNS0_9allocatorIiEEEERKNS0_8functionIFvNS0_12basic_stringIcNS0_11char_traitsIcEENS0_9allocatorIcEEEEEEE
    .type   _ZN19FileDescriptorTable6CreateERKNSt3__16vectorIiNS0_9allocatorIiEEEERKNS0_8functionIFvNS0_12basic_stringIcNS0_11char_traitsIcEENS0_9allocatorIcEEEEEEE, %function
_ZN19FileDescriptorTable6CreateERKNSt3__16vectorIiNS0_9allocatorIiEEEERKNS0_8functionIFvNS0_12basic_stringIcNS0_11char_traitsIcEENS0_9allocatorIcEEEEEEE:
    stp     x29, x30, [sp, #-48]!
    mov     x29, sp
    stp     x0, x1, [sp, #16]
    str     x8, [sp, #32]
    bl      fd_filter_vec
    ldp     x0, x1, [sp, #16]
    ldr     x8, [sp, #32]
    ldp     x29, x30, [sp], #48
    adrp    x9, g_create
    add     x9, x9, :lo12:g_create
    ldr     x9, [x9]
    br      x9
    .size   _ZN19FileDescriptorTable6CreateERKNSt3__16vectorIiNS0_9allocatorIiEEEERKNS0_8functionIFvNS0_12basic_stringIcNS0_11char_traitsIcEENS0_9allocatorIcEEEEEEE, .-_ZN19FileDescriptorTable6CreateERKNSt3__16vectorIiNS0_9allocatorIiEEEERKNS0_8functionIFvNS0_12basic_stringIcNS0_11char_traitsIcEENS0_9allocatorIcEEEEEEE