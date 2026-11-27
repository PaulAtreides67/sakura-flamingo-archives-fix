# sfa_fix

**Sakura Flamingo Archives** (Xbox 360, title `4E5107D2`) is known to crash on modded Xbox 360s,
so i'm releasing this small repair tool for it.
It fixes two issues in a **RAW-FILES** copy of the game on your PC. No game files are included.

## What it fixes

1. **Chaos Field crash after character select** - In some copies of the game, one texture
   (`chaosfield\Stage1\1_1boss_B_enjin.pvr`) has its 32-byte PVR header overwritten with pixel data.
   The crash was found with a debugger. Retail discs have an intact file. `sfa_fix` restores the
   correct header.
2. **FATX filename limit** - Copying the raw files to a console FATX drive fails because 34 Radirgy
   Noa motion files have names longer than FATX allows (42 characters). `sfa_fix` renames them to
   shorter names.

## Requirements

- The game extracted as **RAW FILES** on a PC (the folder that contains `default.xex`).
  For example, extract a GOD or ISO with your usual tools first.
- `sfa_fix` does **not** edit GOD containers or ISO images directly.

## Usage

- **Double-click** `sfa_fix.exe` from inside the game folder, or
- **Drag and drop** the game folder onto `sfa_fix.exe`, or
- Command line:

  ```text
  sfa_fix.exe [--check] [game folder]
  ```

`--check` reports what would be done and changes nothing.

## What it changes

- **Texture fix:** writes only the 32-byte header of `chaosfield\Stage1\1_1boss_B_enjin.pvr`.
  Before changing it, the original file is copied to `1_1boss_B_enjin.pvr.bak` (if the backup does
  not already exist). The tool verifies the repaired file before finishing.
- **Renames:** renames the 34 long Radirgy Noa motion files in place, in the same folders.

The tool prints one line per action and a summary. Exit code is `0` when everything is fine, `1`
otherwise.

## Verify

Run with `--check` after fixing:

```text
sfa_fix.exe --check "C:\path\to\game"
```

It should report the texture as already repaired/intact and the 34 files as already renamed.

After that, copy the RAW FILES to your console as usual.

## Building from source

The Windows `.exe` is built with MinGW-w64 in Docker (maintainer build; see `tools/build.sh`):

```sh
MSYS_NO_PATHCONV=1 docker run --rm --label watchdog.max=300 --memory=1g \
  -v "<repo>:/p" ps2x-mingw:1 sh /p/tools/build.sh
```

`ps2x-mingw:1` comes from [ibara360](https://github.com/PaulAtreides67/ibara360) `tools/ps2extract`.

## Credits

Fix by PaulAtreides67.
