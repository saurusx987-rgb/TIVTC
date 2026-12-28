# TIVTC and TDeInt

## This fork: telecine pattern preference for TFM

TFM normally picks a field match one frame at a time. In low-motion scenes,
gate weave can make a wrong match score slightly better than the right one.
With `pattern=true`, TFM looks for a 3:2 cycle in the surrounding frames and
prefers the match that cycle predicts. It is off by default.

    TFM(pattern=true, patradius=20)

| Parameter | Default | Range | Meaning |
|---|---|---|---|
| pattern | false | true/false | Enables the pattern preference |
| patradius | 15 | 5 to 100 | Frames examined on each side |
| patagree | 0.7 | 0.5 to 1.0 | Share of clear frames that must fit the cycle |
| pattol | 30 | 0 or more | Extra mic allowed for the pattern's match |

### How it works
- A neighbor counts as clear evidence when its c mic and alternate (p or n)
  mic differ by 15 or more.
- The window stops at scene changes (`scthresh`).
- If the scene has fewer than 6 clear frames, evidence is borrowed from up to
  60 frames away, across scene changes. The two sides must not disagree.
- The pattern's match must be no higher than `MI` and within `pattol`.

### Output file
Changed frames are followed by a comment line, so `input=` still works:

    # pattern: frame N changed from X (mic a) to Y (mic b)

`# pattern (borrowed):` means the evidence came from across scenes.
These are worth checking by eye.

### Limitations
- Detects only c,c,c,p,p or c,c,c,n,n cycles (depending on field and order),
  not patterns such as nnncc or pppnn, and never predicts b or u.
- Not applied in mode 7, or to frames whose match is set by `ovr`, `input`
  or D2V flags.

Current versions:

- TIVTC: v1.0.32 (20260816)
- TDeint: v1.12 (20260816)

This is a modernization effort on tritical's TIVTC (v1.0.5) and TDeInt (v1.1.1) plugin for Avisynth 
by Ferenc Pintér (pinterf, (https://github.com/pinterf/).

All credit goes to tritical, thanks for his work.

Since December 27th 2020 project can be built under Linux and macOS (x86/x64 only) as well. For build instructions see end of this readme.

## Links

- General filter info: http://avisynth.nl/index.php/TIVTC
- This mod is based on the original code http://web.archive.org/web/20140420181748/http://bengal.missouri.edu/~kes25c/TIVTCv105.zip
- Project source: https://github.com/pinterf/TIVTC
- Doom9 topic: https://forum.doom9.org/showthread.php?t=82264

## Build Instructions

Note: ENABLE_INTEL_SIMD does nothing, this plugin cannot be built on non-x86 architectures

### Windows Visual Studio MSVC

* build from IDE

### Windows GCC

(mingw installed by msys2)
Note: project root is TIVTC/src

From the 'build' folder under project root:

    del ..\CMakeCache.txt
    cmake .. -G "MinGW Makefiles" -DENABLE_INTEL_SIMD:bool=on
    @rem test: cmake .. -G "MinGW Makefiles" -DENABLE_INTEL_SIMD:bool=off
    cmake --build . --config Release

### Linux build instructions

* Clone repo

      git clone https://github.com/pinterf/TIVTC
      cd TIVTC/src
      cmake -DCMAKE_EXPORT_COMPILE_COMMANDS=1 -B build -S .
      cmake --build build

  Useful hints:

  build after clean:

      cmake --build build --clean-first

  delete CMake cache

      rm build/CMakeCache.txt

* Find binaries at

      build/TIVTC/libtivtc.so
      build/TDeint/libtdeint.so

* Install binaries

      cd build
      sudo make install
