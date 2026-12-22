/*
 * PS5 syscall entry points for win32u functions with 8-bit or 16-bit arguments
 *
 * A PE caller only writes the low 8 or 16 bits of such an argument: the rest of
 * the register or stack slot is undefined in the Windows ABI, and the syscall
 * dispatcher forwards the whole slot. Clang's SysV code instead relies on the
 * caller having extended the value to 32 bits, so stale upper bits could turn
 * FALSE into TRUE. Take the full slot here and truncate it explicitly.
 *
 * Include this right before the syscall table. Every syscall with an argument
 * narrower than 32 bits needs an entry.
 */

#ifndef __WINE_WIN32U_PS5_SYSCALL_ARGS_H
#define __WINE_WIN32U_PS5_SYSCALL_ARGS_H

static ULONG WINAPI ps5_syscall_NtUserGetAtomName( ULONG_PTR atom, UNICODE_STRING *name )
{
    return NtUserGetAtomName( (ATOM)atom, name );
}

static WORD WINAPI ps5_syscall_NtUserSetClassWord( HWND hwnd, INT offset, ULONG_PTR newval )
{
    return NtUserSetClassWord( hwnd, offset, (WORD)newval );
}

static WORD WINAPI ps5_syscall_NtUserVkKeyScanEx( ULONG_PTR chr, HKL layout )
{
    return NtUserVkKeyScanEx( (WCHAR)chr, layout );
}

static HPALETTE WINAPI ps5_syscall_NtUserSelectPalette( HDC hdc, HPALETTE hpal, ULONG_PTR bkg )
{
    return NtUserSelectPalette( hdc, hpal, (WORD)bkg );
}

static LONG WINAPI ps5_syscall_NtGdiDoPalette( HGDIOBJ handle, ULONG_PTR start, ULONG_PTR count,
                                               void *entries, DWORD func, BOOL inbound )
{
    return NtGdiDoPalette( handle, (WORD)start, (WORD)count, entries, func, inbound );
}

static WORD WINAPI ps5_syscall_NtUserSetWindowWord( HWND hwnd, INT offset, ULONG_PTR newval )
{
    return NtUserSetWindowWord( hwnd, offset, (WORD)newval );
}

static BOOL WINAPI ps5_syscall_NtUserSetLayeredWindowAttributes( HWND hwnd, COLORREF key,
                                                                 ULONG_PTR alpha, DWORD flags )
{
    return NtUserSetLayeredWindowAttributes( hwnd, key, (BYTE)alpha, flags );
}

/* redirect the table entries; direct calls through the wrappers are equivalent */
#define NtUserGetAtomName ps5_syscall_NtUserGetAtomName
#define NtUserSetClassWord ps5_syscall_NtUserSetClassWord
#define NtUserVkKeyScanEx ps5_syscall_NtUserVkKeyScanEx
#define NtUserSelectPalette ps5_syscall_NtUserSelectPalette
#define NtGdiDoPalette ps5_syscall_NtGdiDoPalette
#define NtUserSetWindowWord ps5_syscall_NtUserSetWindowWord
#define NtUserSetLayeredWindowAttributes ps5_syscall_NtUserSetLayeredWindowAttributes

#endif  /* __WINE_WIN32U_PS5_SYSCALL_ARGS_H */
