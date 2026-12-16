# Sakura Flamingo Archives (Xbox 360) – crash fix

**Sakura Flamingo Archives** is known to crash on modded Xbox 360s, so I'm releasing this small repair tool for it. It fixes two problems in a copy of the game kept as loose files on your PC. No game files are included.

## What it fixes

1. **Chaos Field crashes after you pick your character.** In some copies of the game, one picture file (`chaosfield\Stage1\1_1boss_B_enjin.pvr`) is damaged. Original discs have an undamaged copy. The tool repairs it.
2. **Copying the game to the console fails.** 34 Radirgy Noa files have names that are too long for the Xbox 360's hard drive. The tool gives them shorter names.

Tested on a real console (RGH): Chaos Field stages 1 and 2, including the boss.

## What you need

- A Windows PC.
- The game as **loose files** (the folder that contains `default.xex`). If your copy is a GOD or an ISO, extract it with your usual tools first. The tool can't open GOD or ISO files directly.

## How to use it

1. Download `sfa_fix-1.0.zip` from the [Releases](../../releases) page and unzip it.
2. Drag the game folder onto **`sfa_fix.exe`**. (Or copy `sfa_fix.exe` into the game folder and double-click it.)
3. Copy the game folder to your console as usual.

Running it again is safe: it tells you everything is already fixed.

**To undo the repair:** the original picture file is kept next to it as `1_1boss_B_enjin.pvr.bak`.

## Credits

Fix by PaulAtreides67. Sakura Flamingo Archives is not my game; this is an unofficial fan fix.

How the tool works and how to build it, for developers: see [TECHNICAL.md](TECHNICAL.md).
