# sfa_fix

**Sakura Flamingo Archives** (Xbox 360, title `4E5107D2`) is known to crash on modded Xbox 360s,
so i'm releasing this small repair tool for it.
It fixes two issues in a **RAW-FILES** copy of the game on your PC. No game files are included.

## What it fixes

1. **Chaos Field crash after character select** - In some copies of the game, one texture
   (`chaosfield\Stage1\1_1boss_B_enjin.pvr`) is damaged. Retail discs have an intact file.
   `sfa_fix` repairs it.
2. **Copying to the console fails** - 34 Radirgy Noa files have names that are too long for the
   console's hard drive. `sfa_fix` gives them shorter names.

## Installation

### What you need

- A Windows PC.
- The game extracted as **raw files** (the folder that contains `default.xex`). If you have a GOD
  or ISO, extract it with your usual tools first. `sfa_fix` doesn't work on GOD or ISO files directly.

### Steps

1. Download `sfa_fix-1.0.zip` from the [Releases](../../releases) page and unzip it.
2. Drag the game folder onto **`sfa_fix.exe`**. (Or copy `sfa_fix.exe` into the game folder and
   double-click it.)
3. Copy the game folder to your console as usual.

Running it again is safe: it reports that everything is already fixed.

**To undo the texture repair:** the original texture is saved next to it as `1_1boss_B_enjin.pvr.bak`.

## Technical details

### What it changes

- **Texture fix:** the file's 32-byte PVR header was overwritten with pixel data (found with a
  debugger). The tool rewrites only that header, after copying the original file to
  `1_1boss_B_enjin.pvr.bak` (if the backup does not already exist), and verifies the repaired file
  before finishing.
- **Renames:** the 34 Radirgy Noa motion files have names longer than FATX allows (42 characters).
  They are renamed in place, in the same folders.

The tool prints one line per action and a summary. Exit code is `0` when everything is fine, `1`
otherwise.

### Command line

```text
sfa_fix.exe [--check] [game folder]
```

`--check` reports what would be done and changes nothing. After fixing, it should report the
texture as already repaired/intact and the 34 files as already renamed.

### Building from source

The Windows `.exe` is built with MinGW-w64 in Docker (maintainer build; see `tools/build.sh`):

```sh
MSYS_NO_PATHCONV=1 docker run --rm --label watchdog.max=300 --memory=1g \
  -v "<repo>:/p" ps2x-mingw:1 sh /p/tools/build.sh
```

`ps2x-mingw:1` comes from [ibara360](https://github.com/PaulAtreides67/ibara360) `tools/ps2extract`.

## Credits

Fix by PaulAtreides67.
