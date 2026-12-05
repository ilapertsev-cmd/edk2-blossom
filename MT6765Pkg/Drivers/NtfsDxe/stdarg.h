#ifndef NTFS_UEFI_STDARG_H
#define NTFS_UEFI_STDARG_H

#if defined(__GNUC__) || defined(__clang__)
typedef __builtin_va_list va_list;
#define va_start(ap, last_arg) __builtin_va_start(ap, last_arg)
#define va_arg(ap, type) __builtin_va_arg(ap, type)
#define va_copy(dst, src) __builtin_va_copy(dst, src)
#define va_end(ap) __builtin_va_end(ap)
#else
typedef char *va_list;
void _va_start(va_list ap, void *last_arg);
void *_va_arg(va_list ap, void *unused, int size);
#define va_start(ap, last_arg) _va_start(ap, (void *) (last_arg))
#define va_arg(ap, type) (type) _va_arg(ap, 0, sizeof(type))
#define va_copy(dst, src) ((dst) = (src))
void va_end(va_list ap);
#endif

#endif
