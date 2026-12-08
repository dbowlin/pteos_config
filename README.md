# P:TEOS Config

A standalone Windows desktop editor for **Planets: The Exploration of Space (TEOS)** version 2.0+ game data files. Build `pteos_config.exe` from source or download a release — no extra runtime or libraries are required beyond standard Windows.

![Planets editor — worlds, trade, and TEOS color codes](plan1.png)

---

## Does it replace PLANCFG.EXE?

It is not a full replacement for the original DOS tool, but it covers most of its functionality and adds a few conveniences. The interface is easier to use on modern 64-bit (and 32-bit) Windows hardware while still writing the same binary `.dat` formats the game expects.

---

## What It Does

The editor lets you view and customize your TEOS universe without risking corrupted save or game files:

- **Planets (`planets.dat`)**: Edit planet names, descriptions, trading center names, trader names/looks, flags (Bank, Alliance HQ, Maraken HQ, Dreamor Temple, Gossip Wall, Eden Warp, Utopia Defense, Deleted), ownership, population, army, and commodity trade rates. Includes a one-click button to set all non-headquarters planets to **Independent / Unowned**.
- **Ships (`ship.dat`)**: Edit ship names, symbols, pricing, odds, reactors, fighters, shields, torpedoes, jumps per day, cargo capacity, and faction availability. Includes one-click buttons to make all ships available to **All Factions**, **Alliance Only**, or **Maraken Only**.
- **NPCs (`enemies.dat`)**: Edit computer-controlled opponents, their ships, stats, and all five dialogue lines.
- **Players (`trader.dat`)**: Edit player handles, real names, factions, money, bank balance, kills, ship stats, and cargo holds.
- **Items (`game.dat`)**: Edit the 40 commodity slots plus the **Game Config** header from `plancfg.exe` (TEOS CONFIGURE ints, score paths, BBS/sysop names). Runtime bytes in the middle of the record are preserved.
- **Time (`time.dat`)**: View and update the current game day.
- **Color Editor**: On Planets, Ships, and Enemies, use the **DOS TEOS colors** bar (foreground + background swatches) on each text-editing tab, or open **Color Picker…** for the full palette, CP437 symbols, strip-codes, and live DOS preview.
- **DOS Fix / Patch**: Scans all `.exe` and `.dat` files in your game folder for common modern-hardware DOS issues (such as fast-CPU startup crashes and read-only file locks) and lets you choose whether to apply fixes.

### Screenshots

**Ships** — pricing, stats, faction availability, and DOS-style preview:

![Ship editor](plan2.png)

**Players** — profiles, money, kills, and ship/cargo tabs:

![Player editor](plan3.png)

**Enemies** — NPC stats, dialogue, and organizations:

![Enemy editor](plan4.png)

---

## Quick Start

1. Make sure `planets.exe` and `plancfg.exe` are closed.
2. Double-click `pteos_config.exe` (after building — see below).
3. If your game files are in a different folder, click **Open Folder...** and select it.
4. Make your edits on any tab, click **Apply Changes**, and then click **Save Tab** or **Save All**.

### Automatic Backups

Every time you save a file or apply a DOS patch, the editor automatically saves a timestamped copy of the original file inside a `backups\` subfolder before writing any changes. To undo a change, copy the `.bak` file back over the original file.

---

## Build from Source

Source lives in `teos_editor.c` with headers `teos_data.h` and `teos_theme.h`. The app icon is built from `planets_teos.rc` and `planets_teos.ico`.

Open **x64 Native Tools Command Prompt for VS** (`vcvars64.bat`), then:

```bat
rc /nologo planets_teos.rc
cl /nologo /O2 /W4 /WX /MT /DUNICODE /D_UNICODE teos_editor.c planets_teos.res ^
   /link user32.lib gdi32.lib comctl32.lib shell32.lib ole32.lib ^
       dwmapi.lib uxtheme.lib ^
   /utf-8 /SUBSYSTEM:WINDOWS /OUT:pteos_config.exe
```

### Self-test

Point at a folder containing TEOS `.dat` files:

```bat
pteos_config.exe --selftest E:\path\to\plandata
```

Exit code `0` means all format checks passed.

For binary layout, reverse-engineering notes, and GUI internals, see [ARCHITECTURE.md](ARCHITECTURE.md).

---

## Acknowledgments

Planets:TEOS is a classic BBS door game. This tool is an independent utility for sysops maintaining P:TEOS v2.0x+  installations; it is not affiliated with the original authors or publishers.

--- 

## License

Released under the [MIT License](LICENSE).