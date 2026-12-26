# FrostFace, precompiled

FrostFace converts the face animation of Warcraft III Reforged and StarCraft II to and from WFD, the
Whiteout Face Descriptor, and reads, writes and validates WFD documents. This package is the library
built for every platform it supports, with its C++20 headers. The interface is documented in
`include/frostface/wfd/wfd.h` and the headers it includes.

## What is in the package

```text
include/frostface/            the C++ headers: #include <frostface/wfd/wfd.h>
lib/windows-x86_64/           frostface.lib (Release, /MD), frostface-mt.lib (Release, /MT) and
                              frostfaced.lib (Debug, /MDd)
lib/windows-arm64/            the same
lib/linux-x86_64/             libfrostface.a
lib/linux-arm64/              the same
lib/macos-x86_64/             libfrostface.a
lib/macos-arm64/              the same
lib/wasi-wasm32/              libfrostface.a, for WebAssembly (WASI)
lib/emscripten-wasm32/        libfrostface.a, for WebAssembly (Emscripten)
FrostFaceConfig.cmake         CMake: find_package(FrostFace)
FrostFaceConfigVersion.cmake  CMake: the package's version, for find_package(FrostFace <version>)
CMakeLists.txt                CMake: add_subdirectory()
LICENSE                       the BSD 3-Clause licence
wfd.schema.json               JSON Schema of the JSON encoding (.wfd.json), for editors
```

Each library is a static library: it is linked into the program, and nothing goes beside the
program at run time. Every `lib/` folder also holds `FrostFaceBuild.cmake`, which names the compiler
the library was built with. A package built by hand (`package/build.sh` in FrostFace's repository)
holds only the platforms it was built for.

## With CMake

Either put this folder on `CMAKE_PREFIX_PATH` (or set `FrostFace_DIR` to it) and find the package:

```cmake
find_package(FrostFace 0.1 CONFIG REQUIRED)
```

A version request is met by that version or a later one of the same major and minor version.

or add it to the build as a subdirectory:

```cmake
add_subdirectory(path/to/frostface frostface)
```

Then link the imported target, the same one a build of FrostFace from source gives:

```cmake
add_executable(app main.cpp)
target_link_libraries(app PRIVATE FrostFace::frostface_lib)
```

The target asks for C++20 (`cxx_std_20`), and on Windows links `frostfaced.lib` into the Debug
configuration and `frostface.lib` into every other, or `frostface-mt.lib` when the project links the
C runtime in (see [What a project needs](#what-a-project-needs)).

The package picks the `lib/` folder for the platform your compiler targets: the operating system,
and x86_64 or arm64 (on macOS the one `CMAKE_OSX_ARCHITECTURES` names; on Windows the one Visual
Studio's `-A` or the compiler chooses). `-DFROSTFACE_PLATFORM=linux-arm64` (any `lib/` folder)
picks one by hand. A 32-bit build, or one for both macOS architectures at once, is refused: there
is one 64-bit build per architecture, and WebAssembly's two, wasm32. So is a compiler that cannot
link the library (see [What a project needs](#what-a-project-needs)), with the reason, rather than
leaving the linker to fail with a list of missing symbols.

Emscripten's toolchain file lets `find_package` look only inside Emscripten's own sysroot, so with
it `CMAKE_PREFIX_PATH` alone does not find the package. Set `FrostFace_DIR` to this folder, or
`CMAKE_FIND_ROOT_PATH_MODE_PACKAGE` to `BOTH` beside `CMAKE_PREFIX_PATH`, or use
`add_subdirectory`.

`find_package` sets `FrostFace_VERSION`, `FrostFace_PLATFORM`, `FrostFace_LIBRARY`,
`FrostFace_LIBRARY_DEBUG` and `FrostFace_INCLUDE_DIR`; `add_subdirectory` sets the same in the
calling directory.

## Without CMake

Compile as C++20 against `include/` and link the library of your platform:

```text
cl /std:c++20 /EHsc /MD /I include main.cpp lib\windows-x86_64\frostface.lib           (Windows, Release)
cl /std:c++20 /EHsc /MDd /I include main.cpp lib\windows-x86_64\frostfaced.lib        (Windows, Debug)
g++ -std=c++20 -I include main.cpp lib/linux-x86_64/libfrostface.a                     (Linux)
clang++ -std=c++20 -mmacosx-version-min=13.3 -I include main.cpp lib/macos-arm64/libfrostface.a
<wasi-sdk>/bin/clang++ --target=wasm32-wasip1 -std=c++20 -fno-exceptions -I include main.cpp \
    lib/wasi-wasm32/libfrostface.a -Wl,--stack-first -Wl,-z,stack-size=1048576 -o main.wasm  (WASI)
em++ -std=c++20 -I include main.cpp lib/emscripten-wasm32/libfrostface.a -o main.js   (Emscripten)
```

## What a project needs

A C++ library is linked with the compiler's own standard library, so the project's compiler has to
be one whose standard library and ABI are the library's:

- **Windows**: MSVC (Visual Studio) or clang-cl, of the same version as the library's or a later
  one; `lib/windows-*/FrostFaceBuild.cmake` names it. MSVC links what an older version built, never
  what a newer one did. The libraries are built with MSVC 14.44 (cl 19.44), Visual Studio 2022
  17.14's, so Visual Studio 2022 17.14 and every Visual Studio 2026 link them. The C runtime is the
  DLL one, `/MD` (`/MDd` in Debug), CMake's default. A project built with the static one (`/MT`)
  links `frostface-mt.lib`, which the CMake package picks when `CMAKE_MSVC_RUNTIME_LIBRARY` is set
  before the package is found. There is no `/MTd` library: such a project keeps `/MDd` in Debug,
  with `CMAKE_MSVC_RUNTIME_LIBRARY` as `MultiThreaded$<$<CONFIG:Debug>:DebugDLL>`. MinGW cannot link
  any of them.
- **Linux**: GCC 11 or later, or Clang with the libstdc++ of GCC 11 or later (the default compiler
  of Ubuntu 22.04, Debian 12, RHEL 9, Fedora 34 and their later releases; gcc-toolset-11 or later on
  RHEL 8), on glibc 2.28 or later (RHEL 8, Debian 10, Ubuntu 18.10 and later). The library is built with GCC's C++11 string ABI, the default since
  GCC 5; a project built with `_GLIBCXX_USE_CXX11_ABI=0` cannot link it, and neither can one built
  against libc++ (`-stdlib=libc++`), or on musl, such as Alpine. Built with GCC 11 in the
  manylinux_2_28 image, it links in a project built there for older distributions, such as a
  Python extension or an AppImage.
- **macOS**: Xcode's Clang, for macOS 13.3 or later (`CMAKE_OSX_DEPLOYMENT_TARGET`,
  `-mmacosx-version-min`). A program for an older macOS links, and then does not start there.
- **WebAssembly**: [wasi-sdk](https://github.com/WebAssembly/wasi-sdk), for WASI preview 1
  (`wasm32-wasip1`), through its toolchain file
  (`-DCMAKE_TOOLCHAIN_FILE=<wasi-sdk>/share/cmake/wasi-sdk-p1.cmake`). Or
  [Emscripten](https://emscripten.org) of the version `lib/emscripten-wasm32/FrostFaceBuild.cmake`
  names or a later one, through its toolchain file (`emcmake`, or
  `-DCMAKE_TOOLCHAIN_FILE=<emsdk>/upstream/emscripten/cmake/Modules/Platform/Emscripten.cmake`),
  for wasm32 without threads. Emscripten links what the same or an older version built; the package
  refuses an older one, and wasm64 (`-sMEMORY64`). See below.

The library is built without exceptions and reports every failure in its results; a project may
use exceptions or not.

## WebAssembly

There are two builds for WebAssembly, since a module links one C library: WASI's, for a program
that runs in a WASI runtime, and Emscripten's, for a program built with Emscripten for the web or
Node. Both are wasm32.

### WASI

`lib/wasi-wasm32/libfrostface.a` is the library built for WebAssembly, for WASI preview 1, with
wasi-sdk's libc++. It is linked into the program's own module, which runs in any WASI runtime:
wasmtime, Wasmer, Node's `node:wasi`, or a WASI implementation in the browser. Paths are the WASI
runtime's: the calls that take a file name read and write only the folders the runtime grants the
module (`wasmtime run --dir .`, `node:wasi`'s `preopens`). The calls on memory need no folder at
all.

wasi-sdk compiles C++ with exceptions on, but links the C++ runtime without them unless told
otherwise, so a program of its own has to pick one: `-fno-exceptions`, or `-fwasm-exceptions` with
`-lunwind` at the link, for a runtime that has WebAssembly's exception handling. With neither, the
link fails on `__cxa_throw`. The library links into both.

A program's stack is what its link gives it: 64 KiB by default, placed after the program's data,
so that running out of it writes over that data unnoticed. Link it with the stack first in memory,
where running out traps, and with room to spare: `-Wl,--stack-first -Wl,-z,stack-size=1048576`
gives it 1 MiB, and the CMake package does it. `-DFROSTFACE_WASI_STACK_SIZE=<bytes>` gives it
another size.

### Emscripten

`lib/emscripten-wasm32/libfrostface.a` is the library built with Emscripten, at `-Os`, without
exceptions and without threads. It links into a program built with or without exceptions. A program
built with `-pthread` (shared memory) cannot link it: wasm-ld refuses, as the library was not
compiled with atomics.

- **Files.** The calls that take a file name use Emscripten's file system: by default a file system
  in memory, or the machine's under Node with `-sNODERAWFS=1`. The calls on memory
  (`Parser::parse(bytes, encoding)`, `importGameFile(bytes, kind)`, `Writer::write(document)`) need
  none, and suit a page that fetched its files.
- **Memory.** Emscripten gives a program 16 MiB that does not grow, unless it is linked with
  `-sALLOW_MEMORY_GROWTH=1`. Converting the largest shipped StarCraft II faces and writing them as
  JSON takes more than that, so a program that reads such files links with growth on.
- **Stack.** Emscripten's default, 64 KiB, holds what the library takes: about 6 KiB to convert,
  write and read back the largest shipped faces and play their lines, and about 14 KiB to refuse a
  JSON document nested past the reader's limit of 64 levels (a WFD document nests 9). A program
  whose own frames are deep when it calls the library gives itself more with `-sSTACK_SIZE`.
- **Compiling in the browser.** The library's largest function is about 60 KB of WebAssembly. With
  V8's defaults, which compile each function when it is first called and optimise only the hot ones
  on a background thread, a program that links the whole library compiles in a few milliseconds;
  optimising one function takes at most about 40 ms. `FacePlayer::tick` is about 5 KB, and ticks a
  StarCraft II face of 46 controls and 13 bones in about 2 µs under Node.
