// gcc 14 and later calls __cxa_call_terminate where an exception would leave a function that must not throw, and takes it
// from libstdc++ as CXXABI_1.3.15. A Haiku with gcc_syslibs 13.3.0 (what Haiku and RenkuOS images come with) has no such
// version, so a library built with a newer gcc does not load there. This is our own copy, kept inside what it is linked
// into. An older gcc never calls it, and gets nothing from this file.
#if __GNUC__ >= 14

#include <cxxabi.h>
#include <exception>

// (the compiler knows this function already and ignores a visibility attribute on it)
__asm__(".hidden __cxa_call_terminate");

extern "C" __attribute__((noreturn)) void
__cxa_call_terminate(void* exception) noexcept
{
	__cxxabiv1::__cxa_begin_catch(exception);
	std::terminate();
}

#endif
