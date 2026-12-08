# Planets: TEOS Data Editor — Technical Architecture & Format Reference

This document explains how `teos_editor.exe` works internally, how the binary `.dat` formats were reverse-engineered from hex dumps and `plancfg.exe` / `planets.exe`, and how to maintain or extend the C codebase.

---

## 1. Project Files & Build

- **`teos_data.h`** — Binary format constants, little-endian/CP437 helpers, record validators, file I/O, atomic save & backup routines, and `--selftest` suite.
- **`teos_editor.c`** — Pure C Win32 GUI (`Common Controls v6`), 6-tab interface, owner-drawn TEOS Color & Symbol Editor dialog, and DOS EXE scanner/patcher.
- **`teos_editor.exe`** — Single standalone x64 Windows executable (statically linked `/MT`, zero external DLLs beyond standard Windows system libraries).

### Compile Command (Visual Studio Community x64 Native Tools / `vcvars64.bat`)

```bat
cl /nologo /O2 /W4 /WX /MT /DUNICODE /D_UNICODE teos_editor.c ^
   /link user32.lib gdi32.lib comctl32.lib shell32.lib ole32.lib ^
   /SUBSYSTEM:WINDOWS /OUT:teos_editor.exe
```

### Automated Self-Test

```bat
teos_editor.exe --selftest e:\plandata
```

Returns exit code `0` on success. Verifies record sizes and Pascal string integrity across `planets.dat`, `ship.dat`, `enemies.dat`, `trader.dat`, `game.dat`, and `time.dat`, plus patch-isolation (known fields only), atomic round-trip saves for `enemies.dat`/`game.dat`, and strict CP437 rejection on `ship.dat`/`enemies.dat`.

---

## 2. How the Hex Dumps & `plancfg.exe` Analysis Work

Original Turbo Pascal 7.0 DOS executables store data as raw `file of record` arrays with **no file header**. To map every field without guessing:

1. **Record Sizes from `Reset()` Calls:**
   In `plancfg.exe`, Turbo Pascal's `Reset(f, recSize)` pushes `recSize` via `MOV AX, imm16; PUSH AX; CALL FAR ...` (`B8 XX XX 50 9A A6 0A 2A 15`). Scanning for that sequence gave the exact record sizes:
   - `planets.dat`: `2269` (`0x08DD`)
   - `ship.dat`: `146` (`0x0092`)
   - `enemies.dat`: `1309` (`0x051D`)
   - `trader.dat`: `689` (`0x02B1`)
   - `game.dat`: `2020` (`0x07E4`)

2. **Field Offsets via Record Pointer (`LES DI, [DS:XXXX]`):**
   `plancfg.exe` loads the active record pointer with `C4 3E <lo> <hi>` (`LES DI, [DS:addr]`):
   - Planet record pointer: `DS:4FA0` (`c4 3e a0 4f`)
   - Ship record pointer: `DS:4FA4` (`c4 3e a4 4f`)
   - Player (`trader.dat`) pointer: `DS:433E` (`c4 3e 3e 43`)
   - NPC (`enemies.dat`) pointer: `DS:4346` (`c4 3e 46 43`)

   Inspecting `26 8B 85 <off>` (`int16`), `26 FF B5 <off>` (`int32`), `26 8A 85 <off>` (`uint8`/`bool`), and `81 C7 <off>` (`String[N]`) around each editor's UI strings revealed exact field offsets and types.

3. **Hex Dump Verification (`planets_dump.txt`, `ship_dump.txt`):**
   - Cross-checked all offsets against the actual `.dat` files.
   - Confirmed that unused/reserved gaps (e.g., `ship.dat` `0x7E..0x8D` and `planets.dat` `0x04BF..0x074E`) contain leftover DOS stack/heap bytes from original file creation.

---

## 3. Binary Data Formats

All multi-byte integers are **little-endian signed**. All strings are **Turbo Pascal `ShortString` (`String[N]`)**: 1 length byte followed by `N` data bytes (`N + 1` total bytes) encoded in **DOS CP437**.

### 3.1 `planets.dat` (`2,269` bytes / `0x08DD` per record)

| Offset | Size | Type | Field | Notes |
|---|---|---|---|---|
| `0x0000` | 51 | `String[50]` | Planet Name | CP437 + TEOS color codes |
| `0x0033` | 655 | `5 × String[130]` | Planet Description | Stride `131` (`0x83`) |
| `0x02C2` | 41 | `String[40]` | Trading Center Name | |
| `0x02EB` | 121 | `String[120]` | Trader's Looks | |
| `0x0364` | 41 | `String[40]` | Trader's Name | |
| `0x038D` | 202 | `2 × String[100]` | Trade Center Desc | Stride `101` (`0x65`) |
| `0x0457` | 80 | `40 × int16` | Trade Rates (%) | `0` = not traded, `100` = base |
| `0x04A7` | 1 | `bool` | Intergalactic Bank | |
| `0x04A8` | 1 | `bool` | Alliance Base (HQ) | |
| `0x04A9` | 1 | `bool` | Maraken Base (HQ) | |
| `0x04AA` | 1 | `bool` | Dreamor Temple | |
| `0x04AB` | 1 | `bool` | Gossip Wall Enabled | |
| `0x04BB` | 2 | `int16` | Utopian Power Units | |
| `0x04BD` | 2 | `int16` | Level of Utopian Fire | Clamped `0..100` |
| `0x074F` | 1 | `bool` | Trader Gender | `0` = Male, `1` = Female |
| `0x0750` | 1 | `bool` | Forbid Eden Warp | |
| `0x0751` | 1 | `bool` | Utopia Defense | |
| `0x0752` | 1 | `bool` | Is Deleted | Soft-delete flag |
| `0x0777` | 2 | `int16` | Owner | `0` = Alliance, `-1` = Maraken, `-2` = Independent, `>0` = Player # |
| `0x0779` | 4 | `int32` | Population | |
| `0x077D` | 4 | `int32` | Army | |
| `0x0781` | 4 | `int32` | `PLGRAPH.DAT` Graphic # | |
| `0x0789` | 4 | `int32` | Gross Income Today | |
| `0x078D` | 4 | `int32` | Trades Today | |
| `0x0791` | 1+ | `byte` | Owner Name Length | Cleared to `0` when `Owner <= 0` |

### 3.2 `ship.dat` (`146` bytes / `0x0092` per record)

| Offset | Size | Type | Field | Notes |
|---|---|---|---|---|
| `0x00` | 2 | `int16` | Ship Odds | |
| `0x0B` | 2 | `int16` | Ship Availability | `0` = All, `1` = Alliance, `2` = Maraken |
| `0x1D` | 31 | `String[30]` | Ship Model | |
| `0x3C` | 9 | `String[8]` | Ship Looks Like | |
| `0x51` | 4 | `int32` | Price | |
| `0x55` | 9 | `String[8]` | ANSI File Name | In `SHIPTEXT.DAT` |
| `0x5E` | 4 | `int32` | Max Reactors | |
| `0x62` | 4 | `int32` | Max Fighters | |
| `0x66` | 4 | `int32` | Max Cargo Spaces | |
| `0x6A` | 4 | `int32` | Max Shields | |
| `0x6E` | 4 | `int32` | Max Torpedoes | |
| `0x72` | 4 | `int32` | Startout Fighters | |
| `0x76` | 4 | `int32` | Startout Shields | |
| `0x7A` | 4 | `int32` | Jumps Per Day | |
| `0x8E` | 4 | `int32` | Cargo Bought With | |

### 3.3 `enemies.dat` (`1,309` bytes / `0x051D` per record)

| Offset | Size | Type | Field | Notes |
|---|---|---|---|---|
| `0x0000` | 31 | `String[30]` | NPC Name | |
| `0x001F` | 31 | `String[30]` | Ship Name | |
| `0x003E` | 161 | `String[160]` | Boast Text | |
| `0x00DF` | 161 | `String[160]` | Friend Text | |
| `0x01D0` | 161 | `String[160]` | Under Fire Text | |
| `0x0271` | 161 | `String[160]` | Run Text | |
| `0x0312` | 161 | `String[160]` | Running Text | |
| `0x03B3` | 4 | `int32` | Experience | |
| `0x03B7` | 4 | `int32` | Current Fighters | |
| `0x03BF` | 4 | `int32` | Space Bucks | |
| `0x03C3` | 1 | `uint8` | Organization | `0` = None, `1` = Alliance, `2` = Maraken |
| `0x03C4` | 4 | `int32` | Current Shields | |
| `0x0498` | 4 | `int32` | Attitude | `50` = average |
| `0x049C` | 4 | `int32` | Intelligence | |
| `0x04B4` | 1 | `bool` | Gender | `0` = Male, `1` = Female |
| `0x04B5` | 1 | `bool` | Blown Up | |
| `0x04BD` | 2 | `int16` | Gift Preference | Item # `0..40` |
| `0x04CF` | 2 | `int16` | Ship Odds | |
| `0x04D1` | 31 | `String[30]` | Ship Model | |
| `0x0505` | 4 | `int32` | Max Reactors | |
| `0x0509` | 4 | `int32` | Max Fighters | |
| `0x050D` | 4 | `int32` | Max Holds | |
| `0x0511` | 4 | `int32` | Max Shields | |
| `0x0515` | 4 | `int32` | Max Torpedoes | |
| `0x0519` | 4 | `int32` | Jumps Per Day | |

### 3.4 `trader.dat` (`689` bytes / `0x02B1` per record)

| Offset | Size | Type | Field | Notes |
|---|---|---|---|---|
| `0x0000` | 26 | `String[25]` | Player Handle | |
| `0x001A` | 26 | `String[25]` | Real Name | |
| `0x0034` | 26 | `String[25]` | Ship Name | |
| `0x0186` | 4 | `int32` | Current Shields | |
| `0x018A` | 4 | `int32` | Current Planet # | |
| `0x018E` | 4 | `int32` | Current Fighters | |
| `0x019A` | 4 | `int32` | Hyper Power | |
| `0x01A6` | 1 | `bool` | Cloaked | |
| `0x01A7` | 1 | `bool` | Gender | `0` = Male, `1` = Female |
| `0x01A8` | 4 | `int32` | Space Bucks | |
| `0x01AC` | 4 | `int32` | Bank Bucks | |
| `0x01B0` | 4 | `int32` | Experience | |
| `0x01CE` | 2 | `int16` | Ship Odds | |
| `0x01D0` | 31 | `String[30]` | Ship Model | |
| `0x01EF` | 4 | `int32` | Max Fighters | |
| `0x01F3` | 4 | `int32` | Max Holds | |
| `0x01F7` | 80 | `40 × int16` | Cargo Quantities | Items 1–40 |
| `0x0274` | 4 | `int32` | Jumps Per Day | |
| `0x0278` | 4 | `int32` | Max Shields | |
| `0x027C` | 9 | `String[8]` | Ship Symbol | |
| `0x0285` | 4 | `int32` | Alliance Kills | |
| `0x0289` | 4 | `int32` | Maraken Kills | |
| `0x028D` | 4 | `int32` | Neutral Kills | |
| `0x0291` | 4 | `int32` | Max Reactors | |
| `0x0295` | 4 | `int32` | Max Torpedoes | |
| `0x0299` | 1 | `uint8` | Organization | `0` = None, `1` = Alliance, `2` = Maraken |
| `0x029B` | 1 | `bool` | Blown Up | |
| `0x02A1` | 1 | `bool` | Deleted | |

### 3.5 `game.dat` (`2,020` bytes / `0x07E4`) & `time.dat`

Single fixed record (`GAME_REC_SIZE`). Verified against `game_dump.txt` (byte-identical to a live `game.dat`).

#### Header — TEOS CONFIGURE (`plancfg.exe` / pointer `DS:4F92`)

| Offset | Size | Type | Field (plancfg label) | Example |
|---|---|---|---|---|
| `0x0000` | 4 | `int32` | Max anticloak levels (1–1000) | `10` |
| `0x0004` | 4 | `int32` | Planet fighting odds | `55` |
| `0x0008` | 4 | `int32` | Delete inactive players after (days) | `61` |
| `0x000C` | 4 | `int32` | Max commodity slots (typically `40`) | `40` |
| `0x0010` | 4 | `int32` | Unmapped in plancfg UI | `50` |
| `0x0014` | 4 | `int32` | Max fighter/shield price changes per day | `300` |
| `0x0018` | 4 | `int32` | Max planet graffiti lines | `20` |
| `0x001C` | 4 | `int32` | Reserved | `0` |
| `0x0020` | 4 | `int32` | Last maintenance date (packed) | `7329` (`0x1CA1`) |
| `0x0024` | 4 | `int32` | Unmapped in plancfg UI | `2` |
| `0x0028` | 4 | `int32` | Max fighter & shield price | `2045` (`0x7FD`) |
| `0x002C` | 4 | `int32` | Reserved | `0` |
| `0x0030` | `0xA0` | — | Runtime / zero fill | **do not edit** |
| `0x00D0` | 8 | `int32`×2 | Score-file metadata | preserve |
| `0x00D8` | 64 | `char[]` | ANSI score path (`SCORE.ANS`) | NUL-terminated CP437 |
| `0x0114` | 56 | `String[55]` | ASCII score path (`SCORE.ASC`) | Pascal (`plancfg`: `DI+0x0114`) |
| `0x0151` | 63 | `String[62]` | BBS name | Pascal |
| `0x0193` | 63 | `String[62]` | Sysop real name | Pascal |
| `0x01D2` | `0xC2` | — | Runtime (scores, pointers) | **do not edit** |

#### Item table (`0x0294` …)

40 item definitions, stride `0x22` (34 bytes):

- `+0x00`: `String[25]` (26 bytes) — Item Name
- `+0x1A`: `int32` — Base Price
- `+0x1E`: `int32` — Max Holdable (`0` = unlimited)

Unused slots after item 19 are zero-filled through `0x07E4`.

- **`time.dat`** stores the current game day as ASCII decimal text followed by `\r\n`.

---

## 4. Anti-Corruption & Win32 GUI Design Notes

- **Buffer-Backed Patch-In-Place:** Each record is held in its exact fixed-size raw byte array (`PlanetRec`, `ShipRec`, `EnemyRec`, `TraderRec`, `GameRec`). `write_pstr_w` compares the decoded value first and only touches bytes if changed, preserving all reserved/unknown bytes verbatim.
- **Strict CP437:** Strings are encoded via `WideCharToMultiByte(437, WC_NO_BEST_FIT_CHARS, ...)` so unencodable Unicode characters are rejected before writing.
- **Atomic Save + Backups:** `save_atomic` writes a timestamped backup to `backups\`, writes `<file>.tmp`, calls `FlushFileBuffers`, atomically swaps with `MoveFileExW(..., MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)`, and verifies the resulting file size on disk.
- **Win32 Z-Order & GroupBox Repainting:** `WC_TABCONTROLW` controls are placed at `HWND_BOTTOM`, `BS_GROUPBOX` controls are created *after* their inner controls, `TeosPanel` omits `WS_CLIPCHILDREN` so `BS_GROUPBOX` interiors are erased cleanly, and tab switches call `RedrawWindow(..., RDW_ERASE | RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW)`.
- **DOS Fix / Patch (`action_patch_dos_exes`):** Performs a dry-run scan of all `*.exe` (excluding `teos_editor.exe`) and `*.dat` files first, reports findings, and only patches unpatched TP7 CRT `Delay()` sites (`F7 D2 B9 37 00 F7 F1` → `33 D2 B9 37 00 F7 F1`) or clears `FILE_ATTRIBUTE_READONLY` if the user confirms.
