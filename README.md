# DDR5SPDEditor
DDR5 SPD + XMP 3.0 + EXPO Editor in QT

Only for regular, non buffered/non ECC DDR5 UDIMMS/SODIMMS.

# Screenshots
![SPD Editor](Images/jedec.png)
![XMP 3.0 Editor](Images/xmp.png)
![EXPO Editor](Images/expo.png)

# Usage
1. Dump the SPD using [SPD-Reader-Writer](https://github.com/1a2m3/SPD-Reader-Writer).
2. Open SPD dump and change settings to whatever you want.
3. Save your modified SPD.
4. Write the modified SPD using SPD-Reader-Writer if it reports a valid checksum (AT YOUR OWN RISK).

# Building
Needs CMake 3.16+, a C++20 compiler and Qt 6 (Core and Widgets). The unit tests also need GoogleTest (e.g. `libgtest-dev` on Debian/Ubuntu); without it they're skipped.

```
cmake -B build
cmake --build build
ctest --test-dir build
```

The editor is built as `build/DDR5SPDEditor`.

## Layout
- `spd/` DDR5 SPD library: the SPD byte layout (`ddr5spd_structs.h`), the `DDR5SPD`, XMP 3.0 and EXPO classes that read and edit it, and timing, CRC and voltage conversions. No GUI code; only needs QtCore.
- `gui/` The Qt Widgets editor.
- `tests/` Unit tests for the library.

# Features
XMP 3.0
- Disable/Enable XMP header
- Wipe individual profiles/complete XMP block
- Import/Export XMP 3.0 profiles

EXPO support
- Disable/Enable EXPO header
- Create EXPO profile frome existent XMP profile
- Import/Export EXPO profiles

# TODO
- Finish Misc Tab
- Add default JEDEC profiles
- Figure out some bits that are still missing (like DIMMs per channel)
- CUDIMM support, or at least testing to make sure it doesn't corrupt the SPD.

# Acknowledgements
- N-Storm (https://github.com/N-Storm) for the Github actions
- Tony/tonylu00 (https://github.com/tonylu00) for fixing the windows Github action
