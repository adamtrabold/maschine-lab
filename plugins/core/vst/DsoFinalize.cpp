// SPDX-License-Identifier: MIT
//
// Runs the destructors of the plug-in's static objects when the host unloads it (dlclose).
//
// A C++ static object registers its destructor with __cxa_atexit(fn, obj, &__dso_handle). glibc
// keeps the entry until someone calls __cxa_finalize(&__dso_handle). With GCC that call comes from
// crtbeginS.o, which is linked into every shared object. zig/lld link no crtbegin, so without this
// file the entries outlive the plug-in: the host crashes at exit, jumping into the unmapped code
// of the unloaded plug-in. (Seen with the SDK's moduleinfotool on 2026-12-18, see archive/plugins/NOTES.md.)
//
// __cxa_finalize runs and removes only the entries of this shared object. A second call (at
// process exit, after dlclose already ran it) finds nothing left to do.

extern "C" {
extern void *__dso_handle;
void __cxa_finalize(void *);

__attribute__((destructor)) static void labFinalizeStaticObjects()
{
    __cxa_finalize(&__dso_handle);
}
}
