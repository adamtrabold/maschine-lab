# CMake toolchain file: cross build for Maschine+ (x86-64 Linux, glibc <= 2.35, no AVX) with zig.
# Used because NI's Maschine+ SDK installer could not be downloaded in this environment; see archive/plugins/NOTES.md.
# zig c++ links LLVM libc++ and libunwind statically, so the plug-ins need only glibc from the device.
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
get_filename_component(_zig_dir "${CMAKE_CURRENT_LIST_FILE}" DIRECTORY)
set(CMAKE_C_COMPILER "${_zig_dir}/zig-cc")
set(CMAKE_CXX_COMPILER "${_zig_dir}/zig-c++")
set(CMAKE_AR "${_zig_dir}/zig-ar" CACHE FILEPATH "" FORCE)
set(CMAKE_RANLIB "${_zig_dir}/zig-ranlib" CACHE FILEPATH "" FORCE)
# The build machine is x86-64 Linux with a newer glibc, so it runs what this toolchain builds
# (validator, moduleinfotool, tests) directly. No emulator is needed.
set(CMAKE_CROSSCOMPILING_EMULATOR "" CACHE STRING "" FORCE)
# zig turns __DATE__/__TIME__ into an error (reproducible builds); the VST3 SDK's validator uses __DATE__.
set(CMAKE_C_FLAGS_INIT "-Wno-error=date-time")
set(CMAKE_CXX_FLAGS_INIT "-Wno-error=date-time")
# The VST3 SDK links -lstdc++fs (std::filesystem of old libstdc++). libc++ has it built in;
# an empty archive satisfies the flag.
set(CMAKE_EXE_LINKER_FLAGS_INIT "-L${_zig_dir}/stubs")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "-L${_zig_dir}/stubs")
set(CMAKE_MODULE_LINKER_FLAGS_INIT "-L${_zig_dir}/stubs")
