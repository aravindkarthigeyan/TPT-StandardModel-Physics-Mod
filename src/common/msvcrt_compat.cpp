#include <cstdarg>
#include <cstdio>

// Some third-party static libs in this tree reference __ms_vsscanf.
// Newer mingw toolchains may not provide it, so provide a compatible shim.
extern "C" int __ms_vsscanf_shim(const char *buffer, const char *format, va_list args) __asm__("__ms_vsscanf");
extern "C" int __ms_vsscanf_shim(const char *buffer, const char *format, va_list args)
{
	return vsscanf(buffer, format, args);
}
