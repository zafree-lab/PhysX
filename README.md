# PhysX

PhysX 5.1 as static libraries for Android and Windows. Games use the PhysX C++ API.

    python waf configure --arch=x64 build
    python waf configure --arch=x86 build
    python waf configure --android=arm64-v8a build

waf calls the CMake of the SDK. Needs CMake 3.21 and Ninja (Android SDK has both),
Visual Studio 2022 for Windows and the NDK for Android.

Libraries go to `build/<platform>/out`. Include `include/`, define `PX_PHYSX_STATIC_LIB`.
Windows libraries use the static CRT (/MT). Android uses c++_static.

Each build also makes `smoke`, a program that simulates a few things and prints PASS.

`tests/` is ours, the rest is the PhysX SDK (README_physx.md) with small fixes for
Android and Windows x86.
