# FrostFace, precompiled: the imported target FrostFace::frostface_lib, for the platform the project
# builds for.
#
#   find_package(FrostFace CONFIG REQUIRED)    # this folder on CMAKE_PREFIX_PATH, or FrostFace_DIR set to it
#   add_subdirectory(<this folder> frostface)  # the same, through CMakeLists.txt
#
#   target_link_libraries(app PRIVATE FrostFace::frostface_lib)
#
# The target is the one a build from source gives, so a project links it the same way either way.
# It is a static library: nothing to copy beside the program.
#
# The platform is the one the project's compiler targets: Windows, Linux or macOS, on x86_64 or arm64,
# or WebAssembly (WASI, through wasi-sdk's toolchain file, or Emscripten, through emsdk's), each with
# its folder in lib/. -DFROSTFACE_PLATFORM=<folder> picks one by hand.
#
# On Windows a project whose CMAKE_MSVC_RUNTIME_LIBRARY, set before this, links the C runtime in
# (/MT) outside Debug gets the library built for that.
#
# Sets FrostFace_PLATFORM (the folder), FrostFace_LIBRARY (the library in it: frostface.lib,
# frostface-mt.lib or libfrostface.a), FrostFace_LIBRARY_DEBUG (Windows: frostfaced.lib, which Debug
# links) and FrostFace_INCLUDE_DIR. README.md beside this file says what a project needs to link it.

cmake_policy(PUSH)
cmake_policy(VERSION 3.16...3.31)

get_filename_component(_frostface_root "${CMAKE_CURRENT_LIST_DIR}" ABSOLUTE)
set(_frostface_error "")

get_property(_frostface_languages GLOBAL PROPERTY ENABLED_LANGUAGES)
if(NOT "CXX" IN_LIST _frostface_languages)
    string(CONCAT _frostface_error "FrostFace is a C++ library, and the project does not enable CXX: "
                                 "name it in project(... LANGUAGES CXX), before find_package(FrostFace)")
endif()

# ---- The platform ----------------------------------------------------------------------------------
if(FROSTFACE_PLATFORM)
    set(FrostFace_PLATFORM "${FROSTFACE_PLATFORM}")
elseif(NOT _frostface_error)
    set(_frostface_os "")
    if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
        set(_frostface_os windows)
    elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        set(_frostface_os linux)
    elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
        set(_frostface_os macos)
    elseif(CMAKE_SYSTEM_NAME STREQUAL "WASI")
        set(_frostface_os wasi)
    elseif(CMAKE_SYSTEM_NAME STREQUAL "Emscripten")
        set(_frostface_os emscripten)
    elseif(CMAKE_SYSTEM_NAME STREQUAL "")
        set(_frostface_error "the platform is not known yet: call find_package(FrostFace) after project()")
    else()
        set(_frostface_error "there is no build of the library for ${CMAKE_SYSTEM_NAME}")
    endif()

    # The architecture: on macOS the one CMAKE_OSX_ARCHITECTURES asks for; then the compiler's
    # (MSVC's x64 or ARM64, which a Visual Studio -A or a cross-compiling prompt chooses, whatever
    # the machine is); then the processor the toolchain names.
    set(_frostface_arch "")
    if(_frostface_os STREQUAL "emscripten")
        # Emscripten's toolchain file names an x86 processor. What it builds for is wasm32, or
        # wasm64 under -sMEMORY64, which the pointer's size tells.
        if(CMAKE_SIZEOF_VOID_P EQUAL 8)
            set(_frostface_error "the project builds for wasm64 (-sMEMORY64), and the Emscripten library is wasm32")
        endif()
        set(_frostface_arch wasm32)
    endif()
    if(_frostface_os STREQUAL "macos" AND CMAKE_OSX_ARCHITECTURES)
        list(LENGTH CMAKE_OSX_ARCHITECTURES _frostface_count)
        if(_frostface_count GREATER 1)
            string(CONCAT _frostface_error
                "CMAKE_OSX_ARCHITECTURES is ${CMAKE_OSX_ARCHITECTURES}, and the library is one build per "
                "architecture (lib/macos-arm64, lib/macos-x86_64): build one architecture at a time")
        endif()
        set(_frostface_arch "${CMAKE_OSX_ARCHITECTURES}")
    endif()
    if(NOT _frostface_arch)
        set(_frostface_arch "${CMAKE_CXX_COMPILER_ARCHITECTURE_ID}")
    endif()
    if(NOT _frostface_arch)
        set(_frostface_arch "${CMAKE_GENERATOR_PLATFORM}")
    endif()
    if(NOT _frostface_arch)
        set(_frostface_arch "${CMAKE_SYSTEM_PROCESSOR}")
    endif()
    string(TOLOWER "${_frostface_arch}" _frostface_arch)
    if(_frostface_arch MATCHES "^(x86_64|amd64|x64)$")
        set(_frostface_arch x86_64)
    elseif(_frostface_arch MATCHES "^(aarch64|arm64)$")
        set(_frostface_arch arm64)
    elseif(_frostface_arch STREQUAL "wasm32" AND _frostface_os MATCHES "^(wasi|emscripten)$")
        # WebAssembly is 32-bit: one build runs in every WASI runtime, and one in Emscripten's.
    elseif(NOT _frostface_error)
        set(_frostface_error "there is no build of the library for the architecture '${_frostface_arch}' (x86_64 and arm64, and wasm32 on WASI and Emscripten)")
    endif()
    if(NOT _frostface_error AND NOT _frostface_os MATCHES "^(wasi|emscripten)$" AND CMAKE_SIZEOF_VOID_P
       AND NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
        set(_frostface_error "the project builds for a 32-bit target, and the library is 64-bit only")
    endif()
    set(FrostFace_PLATFORM "${_frostface_os}-${_frostface_arch}")
    unset(_frostface_os)
    unset(_frostface_arch)
    unset(_frostface_count)
endif()

set(FrostFace_INCLUDE_DIR "${_frostface_root}/include")
set(_frostface_libdir "${_frostface_root}/lib/${FrostFace_PLATFORM}")
if(FrostFace_PLATFORM MATCHES "^windows-")
    set(FrostFace_LIBRARY "${_frostface_libdir}/frostface.lib")
    set(FrostFace_LIBRARY_DEBUG "${_frostface_libdir}/frostfaced.lib")
    # Without its $<$<CONFIG:Debug>:...>, the variable names the runtime of every configuration but
    # Debug: MultiThreaded, or MultiThreadedDLL.
    string(GENEX_STRIP "${CMAKE_MSVC_RUNTIME_LIBRARY}" _frostface_runtime)
    if(_frostface_runtime STREQUAL "MultiThreaded")
        set(FrostFace_LIBRARY "${_frostface_libdir}/frostface-mt.lib")
        if(NOT _frostface_error AND EXISTS "${_frostface_libdir}/frostface.lib" AND NOT EXISTS "${FrostFace_LIBRARY}")
            string(CONCAT _frostface_error "the project links the C runtime in (CMAKE_MSVC_RUNTIME_LIBRARY is "
                                         "MultiThreaded), and lib/${FrostFace_PLATFORM} has no frostface-mt.lib")
        endif()
    endif()
    unset(_frostface_runtime)
else()
    set(FrostFace_LIBRARY "${_frostface_libdir}/libfrostface.a")
    set(FrostFace_LIBRARY_DEBUG "${FrostFace_LIBRARY}")
endif()
if(NOT _frostface_error AND NOT EXISTS "${FrostFace_LIBRARY}")
    file(GLOB _frostface_have RELATIVE "${_frostface_root}/lib" "${_frostface_root}/lib/*")
    string(REPLACE ";" ", " _frostface_have "${_frostface_have}")
    set(_frostface_error "this package has no build for ${FrostFace_PLATFORM} (lib/ holds ${_frostface_have})")
    unset(_frostface_have)
endif()

# ---- The compiler ----------------------------------------------------------------------------------
# A C++ static library links only with a compiler whose ABI and standard library are the build's.
# Refused here, with the reason, rather than by the linker, with a list of missing symbols.
if(NOT _frostface_error)
    include("${_frostface_libdir}/FrostFaceBuild.cmake")
    if(FrostFace_PLATFORM MATCHES "^windows-")
        # MSVC links what an older MSVC built, never what a newer one did. clang-cl links with
        # MSVC's linker and standard library, of the version it simulates.
        if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
            set(_frostface_msvc "${CMAKE_CXX_COMPILER_VERSION}")
        elseif(CMAKE_CXX_SIMULATE_ID STREQUAL "MSVC")
            set(_frostface_msvc "${CMAKE_CXX_SIMULATE_VERSION}")
        else()
            set(_frostface_msvc "")
        endif()
        string(REGEX MATCH "^[0-9]+\\.[0-9]+" _frostface_built "${FrostFace_BUILD_COMPILER_VERSION}")
        string(REGEX MATCH "^[0-9]+\\.[0-9]+" _frostface_have "${_frostface_msvc}")
        if(NOT _frostface_msvc)
            string(CONCAT _frostface_error "the Windows libraries are built with MSVC ${FrostFace_BUILD_COMPILER_VERSION}, "
                                         "and link only with MSVC or clang-cl, not ${CMAKE_CXX_COMPILER_ID}")
        elseif(_frostface_have VERSION_LESS _frostface_built)
            string(CONCAT _frostface_error "lib/${FrostFace_PLATFORM} is built with MSVC ${FrostFace_BUILD_COMPILER_VERSION}, "
                                         "and the project's is ${_frostface_msvc}: MSVC links only what the same or an "
                                         "older version built. Update Visual Studio")
        endif()
        unset(_frostface_msvc)
        unset(_frostface_built)
        unset(_frostface_have)
    elseif(FrostFace_PLATFORM MATCHES "^linux-")
        # libstdc++ has std::to_chars of floating point from GCC 11 on.
        if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 11)
            string(CONCAT _frostface_error "the Linux libraries need GCC 11 or later (its libstdc++), and the project's is "
                                         "GCC ${CMAKE_CXX_COMPILER_VERSION}")
        endif()
    elseif(FrostFace_PLATFORM MATCHES "^emscripten-")
        # Emscripten's toolchain file names its version. Its linker, and the C++ library it links,
        # take what the same or an older Emscripten built, not what a newer one did.
        if(NOT EMSCRIPTEN_VERSION)
            string(CONCAT _frostface_error "lib/${FrostFace_PLATFORM} links only with Emscripten, through its toolchain "
                                         "file (emcmake, or -DCMAKE_TOOLCHAIN_FILE=<emsdk>/upstream/emscripten/cmake/"
                                         "Modules/Platform/Emscripten.cmake)")
        elseif(EMSCRIPTEN_VERSION VERSION_LESS FrostFace_BUILD_EMSCRIPTEN_VERSION)
            string(CONCAT _frostface_error "lib/${FrostFace_PLATFORM} is built with Emscripten "
                                         "${FrostFace_BUILD_EMSCRIPTEN_VERSION}, and the project's is ${EMSCRIPTEN_VERSION}: "
                                         "Emscripten links what the same or an older version built. Update emsdk")
        endif()
    elseif(FrostFace_PLATFORM MATCHES "^macos-")
        # libc++ has std::to_chars of floating point from macOS 13.3 on: a program for an older
        # macOS links, and then does not start there.
        if(CMAKE_OSX_DEPLOYMENT_TARGET AND FrostFace_BUILD_OSX_DEPLOYMENT_TARGET
           AND CMAKE_OSX_DEPLOYMENT_TARGET VERSION_LESS FrostFace_BUILD_OSX_DEPLOYMENT_TARGET)
            string(CONCAT _frostface_error "the macOS libraries need macOS ${FrostFace_BUILD_OSX_DEPLOYMENT_TARGET} or later, "
                                         "and CMAKE_OSX_DEPLOYMENT_TARGET is ${CMAKE_OSX_DEPLOYMENT_TARGET}")
        endif()
    endif()
endif()

if(_frostface_error)
    set(FrostFace_FOUND FALSE)
    set(FrostFace_NOT_FOUND_MESSAGE "FrostFace: ${_frostface_error}.")
    unset(_frostface_root)
    unset(_frostface_error)
    unset(_frostface_libdir)
    unset(_frostface_languages)
    cmake_policy(POP)
    return()
endif()

# ---- The imported target ---------------------------------------------------------------------------
# GLOBAL, so the target is seen from the whole project whichever directory found it, and
# add_subdirectory's parent sees it too.
if(NOT TARGET FrostFace::frostface_lib)
    add_library(FrostFace::frostface_lib STATIC IMPORTED GLOBAL)
    set_target_properties(FrostFace::frostface_lib PROPERTIES
        IMPORTED_LOCATION "${FrostFace_LIBRARY}"
        IMPORTED_LINK_INTERFACE_LANGUAGES CXX
        INTERFACE_INCLUDE_DIRECTORIES "${FrostFace_INCLUDE_DIR}"
        # The headers are C++20.
        INTERFACE_COMPILE_FEATURES cxx_std_20)
    if(FrostFace_PLATFORM MATCHES "^windows-")
        # MSVC links a Debug program (/MDd, _ITERATOR_DEBUG_LEVEL 2) only with a Debug library.
        # Every other configuration takes the Release one, built /MD, or /MT for a project that is.
        set_target_properties(FrostFace::frostface_lib PROPERTIES
            IMPORTED_LOCATION_DEBUG "${FrostFace_LIBRARY_DEBUG}")
    elseif(FrostFace_PLATFORM MATCHES "^wasi-")
        # A WebAssembly program's stack is the size its link gives it, 64 KiB by default, after its
        # data, where running out writes over the data unnoticed. The program a project links the
        # library into gets FROSTFACE_WASI_STACK_SIZE bytes, 1 MiB, at the start of its memory, where
        # running out traps.
        set(FROSTFACE_WASI_STACK_SIZE 1048576 CACHE STRING
            "The stack, in bytes, of a WebAssembly program that links the FrostFace library")
        set_target_properties(FrostFace::frostface_lib PROPERTIES
            INTERFACE_LINK_OPTIONS "-Wl,--stack-first;-Wl,-z,stack-size=${FROSTFACE_WASI_STACK_SIZE}")
    endif()
endif()

unset(_frostface_root)
unset(_frostface_error)
unset(_frostface_libdir)
unset(_frostface_languages)
cmake_policy(POP)
