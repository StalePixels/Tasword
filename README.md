# Tasword for the ZX Spectrum Next

Tasword +3 is the word processor that Tasman Software made for the ZX Spectrum +3 in 1987. Tas-Spell +3 is its spelling checker. This is both of them, upgraded for the ZX Spectrum Next and run as one dot command: `.TASWORD`.

It keeps the commands, keys, menus and files of the originals. Text files move between a +3 and a Next in both directions, with no change. If you used Tasword on a +3, you already know how to use this one.

## What the Next adds

- 80 and 40 columns, where the +3 has 64 and 32.
- 21 rows of text, or 28 with the help off, where the +3 has 15 or 22. The menus and prompts use the whole 80 by 30 screen.
- The text can be as large as the free RAM, and a user dictionary can hold as many words as the free RAM holds.
- File names are NextZXOS paths. The NextZXOS Browser picks files, folders and drives, and erases and renames files.
- Tas-Spell is part of the dot command. It keeps its dictionary in RAM and asks for no discs.
- Printing goes through the NextZXOS "P" driver, with an 8K spooler.
- Main menu T saves the settings to `C:/SYS/TASWORD.CFG`.

Some parts of the original are left out: customise C, the RAM disc and suppress catalogue settings of customise P, the Tasprint printer driver and the T2T3 tape converter. Main menu B ends the dot command, and the text is not kept.

## Using it

Copy `TASWORD` into `/dot` on the SD card. Make a folder for your work, go to it with `CD`, and type `.TASWORD`. To open a file at start, type its name after the command: `.TASWORD letter.txt`.

The full guide is [doc/TASWORD.TXT](doc/TASWORD.TXT). It is a Tasword file, so you can also read it in Tasword.

## Building

You need make, Python 3, unzip and Docker. The compiler is zsdcc from z88dk, run in the `z88dk/z88dk:latest` Docker image.

```sh
git clone --recurse-submodules git@github.com:StalePixels/Tasword.git
cd Tasword
make            # build/debug/TASWORD
make release    # build/release/TASWORD
```

The port takes its fonts, help, texts, printer table and dictionary from the original program. The first build runs the disassembly build below to get them, which installs SkoolKit from PyPI into `build/dsk/venv`.

## The original program

`disks/` holds the original Tasword +3 and Tas-Spell +3 disk images. `tools/dsk/` turns them into a disassembly with [SkoolKit](https://skoolkit.ca/):

```sh
make -C tools/dsk        # disasm/
make -C tools/dsk html   # build/dsk/html/, browsable
```

`disasm/` has the result: `tasword.skool` and `tasspell.skool`, their control files, and the BASIC programs from the disks as text. The port's source is named after the labels in these files, and its comments give the original addresses, so you can read one against the other.

## Layout

| Folder | What is in it |
| --- | --- |
| `src/` | The port, in C. Each 16K bank has its own folder and file list. |
| `lib/gitinit2gameshit/` | The framework the port is built on, as a submodule. |
| `disks/` | The original disk images. |
| `tools/dsk/` | The disassembly build. |
| `disasm/` | The disassembly and BASIC listings it makes. |
| `tools/` | The data and font generators. |
| `font/` | The CP437 font, as text. |
| `doc/` | The user guide. |
| `test/` | Tests that run the port in MAME, and simulators that run the original's routines in SkoolKit to compare with it. Each script's header gives its usage. |

## Licence

There is none. This repo holds the original program, and its rights stay with their owners, so the repo cannot be given an open licence.
