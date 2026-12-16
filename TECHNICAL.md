# Technical notes

For players, everything you need is in the [README](README.md). Title ID: `4E5107D2`.

## What it changes

- **Texture fix:** the file's 32-byte PVR header was overwritten with pixel data (found with a
  debugger). The tool only touches the known damaged file (checked by CRC), rewrites only that header, after copying
  the original file to `1_1boss_B_enjin.pvr.bak` (if the backup does not already exist), and verifies the repaired
  file before finishing.
- **Renames:** the 34 Radirgy Noa motion files have names longer than FATX allows (42 characters).
  They are renamed in place, in the same folders.

The tool prints one line per action and a summary. Exit code is `0` when everything is fine, `1`
otherwise.

## Command line

```text
sfa_fix.exe [--check] [game folder]
```

`--check` reports what would be done and changes nothing. After fixing, it should report the
texture as already repaired/intact and the 34 files as already renamed.

## Building from source

The Windows `.exe` is built with MinGW-w64 in Docker (maintainer build; see `tools/build.sh`):

```sh
MSYS_NO_PATHCONV=1 docker run --rm --label watchdog.max=300 --memory=1g \
  -v "<repo>:/p" ps2x-mingw:1 sh /p/tools/build.sh
```

`ps2x-mingw:1` comes from [ibara360](https://github.com/PaulAtreides67/ibara360) `tools/ps2extract`.

Tested on hardware: RGH, kernel 17559.
