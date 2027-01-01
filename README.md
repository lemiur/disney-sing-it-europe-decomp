<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/banner-dark.svg">
  <img src="docs/readme/banner-light.svg" alt="Disney Sing It, Europe, 22 September 2008. Progress on the game's functions and bytes." width="100%">
</picture>

<div align="center">

*A byte-matching decompilation of Disney Sing It for PlayStation 2*<br>
*Europe, SLES-55392, build of 22 September 2008*

</div>

<div align="center">

<sub>[status](docs/status.svg) &middot; [what the code revealed](NOTES.md) &middot; [the source rules](AGENTS.md) &middot; [licences](#licences)</sub>

</div>

<br>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-how-it-works-dark.svg">
  <img src="docs/readme/heading-how-it-works-light.svg" alt="How it works" width="100%">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/how-it-works-dark.svg">
  <img src="docs/readme/how-it-works-light.svg" alt="The source is compiled again with Sony's GCC 3.2 and compared with the original, function by function." width="100%">
</picture>

**All code that was built without optimisation is done but for [11 functions](#open-functions): 7,011 of 7,022 functions, 2,179,856 of 2,182,120 bytes.** Of the game's own code 2,419 of 2,420 functions match (822,860 of 823,384 bytes). The engine's unoptimised code is complete: 492 of 492 functions, 79,696 bytes.

**The program is not finished.** FMOD is under way: 936 of its 3,157 functions match (62,208 of 684,632 bytes), its public interface above all. Bink, most of Sony's code and the optimised part of the engine aren't written. Optimised code that is not matched comes to 4,338 functions, 1,133,316 bytes, of which FMOD has 2,219 (619,416), Bink 213 (86,528), Sony's libraries and shell 363 (85,856) and the engine 809 (103,608): see [what is not done](#not-done).

You need your own copy of the game. Run the commands below from the root of the project.

<a id="setup"></a>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-setup-dark.svg">
  <img src="docs/readme/heading-setup-light.svg" alt="Setup" width="100%">
</picture>

1. Put the game's executable, `SINGITD.ELF`, in `orig/` (37,751,749 bytes). SHA-1: `dc0de7eb59f7011c0157bee19ce129b30d90f503`
2. Put Sony's compiler in `~/wots/compilers/ee-gcc3.2-030926`, or change the folder in `config/toolchain.json`. It is a 32-bit Linux program; on Windows the tools start it in WSL.

   | File in `ee-gcc3.2-030926` | SHA-1 |
   |---|---|
   | `lib/gcc-lib/ee/3.2-ee-030926/cc1plus` | `3b495e163c1fd85a928b50ee6ccfd44d2dcac8c9` |
   | `lib/gcc-lib/ee/3.2-ee-030926/cc1` | `4b70fb60cc3c5d1910c163a900ce5db7dae0ef33` |
   | `lib/gcc-lib/ee/3.2-ee-030926/cpp0` | `d883ef84a5a75b54f0d392c006107f2df5aac074` |
   | `ee/bin/as` | `e75f42aa806670983df3210d3d95c55527158c80` |

3. You need Python 3 with the package `capstone`. Run `python tools/extract.py`: it writes the generated headers and lists, and the class sizes. Then `python tools/build.py --types`: every class must have its original size.
4. `python tools/compare.py` compares the game and the engine. It must end with `2419 of 2420 functions match, 822860 of 823384 bytes; 1 differences` and exit code 1, because one function is open.
5. For the libraries, add the tools below, then run `python tools/named.py` (`3486 of 4111 functions match, 1,204,808 of 1,407,916 bytes`) and `python tools/emitted.py` (`2917 of 2927 functions match, 412,740 of 414,480 bytes`). Both end with exit code 1 while functions are open. `python tools/fmod.py` compares FMOD (`936 of 3157 functions match, 62,208 of 684,632 bytes`).

<details>
<summary><b>Library tools and SHA-1 checksums</b></summary>

Put these in the same compiler folder. The two programs of 2.95.3 are Windows programs.

| File | SHA-1 |
|---|---|
| `ee-gcc3.2-030926/bin/ee-gcc`, the preprocessor | `59b0d86964726d25cf601f33aeb700237bb0d71e` |
| `ee-gcc2.9-991111/bin/ee-gcc`, the preprocessor | `15dac7a2407ee6fe48cfab310dc50eecea765166` |
| `ee-gcc2.9-991111/lib/gcc-lib/ee/2.9-ee-991111/cc1` | `40928e26e4d9764311e8a777d5dda9d3d6265503` |
| `ee-gcc2.9-991111/ee/bin/as` | `97bacf4d891313c7aa696215d1c3cab11ed74c78` |
| `ee-gcc2.9-991111-01-dtls13010/lib/gcc-lib/ee/2.9-ee-991111-01/cc1` | `64175cdd4a108af923854b6be546673bffc11903` |
| `ee-gcc2.9-991111-01-dtls13010/ee/bin/as` | `cda51b7984dc26fadcd8c2f5be363128cb03d559` |
| `ee-gcc2.9-990721/lib/gcc-lib/ee/2.9-ee-990721/cc1` | `3887a4f62fbadca75e002944dc25f574c92ae47e` |
| `ee-gcc2.96/lib/gcc-lib/ee/2.96-ee-001003-1/cc1` | `1b9446aa14d55b70fead3cce70a687aae19d1af5` |
| `ee-gcc2.95.3-114/lib/gcc-lib/ee/2.95.3/cc1.exe` | `0819a37abfb3b5b1b2aa6b9b52bbd1c9f1b1a86d` |
| `ee-gcc2.95.3-114/lib/gcc-lib/ee/2.95.3/ps2eeas.exe` | `74d8d0752c323e6a81217dbfc7f61f226e83d919` |

</details>

<a id="working"></a>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-working-dark.svg">
  <img src="docs/readme/heading-working-light.svg" alt="Commands" width="100%">
</picture>

```
python tools/compare.py               # the gate: build what changed and compare the game and the engine
python tools/match.py NAME            # one function
python tools/show.py NAME             # its instructions with source lines and variables
python tools/rules.py                 # check the source rules
python tools/blocks.py                # the scopes of locals against the debug records (exit code 1: two functions differ)
python tools/status_chart.py          # the progress map, the banner's figures and the line under the map
python tools/progress_report.py build/progress/report.json    # the report for ByteMatch
```

A function counts as matched when it has the same instructions as the original and every address in it means the same function, variable, text or constant. A function goes by its mangled name.

<table>
<tr>
<td>
<details>
<summary><b>The progress map</b></summary>

<img src="docs/status.svg" alt="Listed functions by address and by source folder" width="780">

<!-- status:figures -->Game code: 2,419 of 2,420 functions (99.96%), 822,860 of 823,384 bytes (99.94%). Engine, without optimisation: 492 of 492 functions (100%), 79,696 of 79,696 bytes (100%). From templates and headers: 3,072 of 3,073 functions (99.97%), 433,632 of 434,792 bytes (99.73%). Libraries: 4,424 of 5,059 functions (87.45%), 1,270,024 of 1,474,352 bytes (86.14%). Not written yet: 0 of 3,712 functions (0.00%), 0 of 929,568 bytes (0.00%).

Green means matched and yellow-green means open. The map and `tools/progress_report.py` cover the whole program: the game's code, the engine's unoptimised code, what the compiler made from templates and headers, the libraries that have source here, and **the code that nobody has written yet**, 3,712 functions of 929,568 bytes, nearly all of it optimised. In all, 10,407 of 14,756 functions match (70.53%), 2,606,212 of 3,741,792 bytes (69.65%).

These groups are cut differently from the tools' output. `named.py` counts 4,111 library functions. The 5,059 here have FMOD's 944 written functions besides (`config/fmod.csv`), and 4 more that only `emitted.py` lists: 2 of FMOD, which match, and 2 of the SingStar microphone code, which are open. "From templates and headers" is the 157 functions and the 2,927 of `emitted.py`, without 11 library functions (9 of them open), which count under the libraries.

The report runs without the game and the compilers, from the lists in `config/`. `tools/compare.py`, `named.py`, `fmod.py` and `emitted.py` prove them. No file of `src/` links as a whole into the original's bytes yet (`tools/link.py`), so the report marks none as complete.

</details>
<details>
<summary><b>All code built without optimisation</b></summary>

FFTW and two more sets are built without optimisation, besides the game and the engine. One set is what the compiler wrote into the game's files by itself. The other has no source file of its own: templates of the C++ library, copies of constructors, inline functions of headers, thread functions and a few single library functions ([list](config/emitted.csv)).

| | match | of |
|---|---:|---:|
| The game (`compare.py`) | 2,419 functions, 822,860 bytes | 2,420, 823,384 |
| The engine (`compare.py`) | 492, 79,696 | 492, 79,696 |
| FFTW (`named.py`) | 1,026, 840,660 | 1,026, 840,660 |
| Written by the compiler into the game's files (`emitted.py`) | 157, 23,900 | 157, 23,900 |
| Code emitted with other code (`emitted.py`) | 2,917, 412,740 | 2,927, 414,480 |
| **Together** | **7,011, 2,179,856** | **7,022, 2,182,120** |

<a id="open-functions"></a>

The 11 that are open:

- `Profile_Space::Profile::SingleTableInsertScore` of the game (`Profile/profile.cpp`).
- One template of the C++ library, `vector<char>::_M_fill_insert`.
- 5 of TinyXML, 2 of newlib (`sqrtf`) and 2 of the SingStar microphone code.

[NOTES.md](NOTES.md) says what differs.

</details>
<details>
<summary><b>What is not done</b></summary>

<a id="not-done"></a>

Code built with optimisation, apart from the library functions that `named.py` and `fmod.py` match.

| optimised code that is not matched | functions | bytes |
|---|---:|---:|
| FMOD | 2,219 | 619,416 |
| The studio's engine (the optimised part) | 809 | 103,608 |
| C++ library | 450 | 102,140 |
| Bink | 213 | 86,528 |
| Sony's libraries and shell | 363 | 85,856 |
| Vorbis and Ogg | 74 | 47,708 |
| newlib | 60 | 38,384 |
| Ooura FFT, by inference | 32 | 18,912 |
| libgcc | 21 | 12,364 |
| Logitech's microphone library | 25 | 7,648 |
| SingStar microphone code, by inference | 40 | 5,572 |
| Freeverb, by inference | 32 | 5,180 |
| **Together** | **4,338** | **1,133,316** |

The libraries were told apart by names and by their neighbours in the executable, which does not prove each function's origin.

**Before any code is left out of this project, for whatever reason, the project's owner has to be asked.** That goes for people and for AI agents alike.

</details>
<details>
<summary><b>Which names are the original's</b></summary>

- **The game** (`src/`): classes, functions, variables and file names come from the debug records in the executable.
- **The engine** (`engine/`): the memory card files have full records, so their names are the original's. The sound files have none: their class layouts come from the code, names from assertion texts and local symbols are the original's, and the others are ours (many marked `// our name`).
- **FMOD and Sony:** names of functions, types, structure members and constants are those of FMOD Ex's and Sony's public interfaces. The declarations that hold them were written for this project. FMOD's names were checked against the public headers of FMOD Ex 4.13, except those of its event system and its SPU2 functions, which those headers don't have, and one result; the game has 4.16. Sony's were not compared with its headers.
- **Inside FMOD** (`named/fmod/src/`): classes, functions, parameter types and source files have the original's names, from the executable's symbols. Most members, locals and headers are named by us; a member that a public getter or setter returns has its name from there.
- **Ours:** some members of `glScene` classes (`config/fixes.json`), and the parameter names and most types of the C functions in `include/library.h`.

[NOTES.md](NOTES.md) has the evidence.

</details>
<details>
<summary><b>Library code</b></summary>

<a id="licences"></a>

The project's own work is dedicated to the public domain under CC0 1.0, but not every file is covered. [LICENSE](LICENSE) has the text and names the exceptions: the libraries below, a few other files, the pictures of this page, and the game itself.

`named/` holds the libraries. `config/named.csv` lists their functions, `config/named.json` the compiler and options of each object. `named.py` must end with `3486 of 4111 functions match, 1,204,808 of 1,407,916 bytes`.

Except for `named/shared/sony/` and `named/fmod/`, the libraries are other people's work under their own licences. Each file keeps the notice it came with, and a file that was changed says so ([NOTES.md](NOTES.md) names the exceptions in `named/shared/newlib`).

| Folder | Library | Licence |
|---|---|---|
| `named/fftw` | FFTW 3.1.2 | GNU General Public License, version 2 or later ([COPYING](named/fftw/COPYING), [COPYRIGHT](named/fftw/COPYRIGHT)) |
| `named/lua` | Lua 5.1.2 | MIT ([COPYRIGHT](named/lua/COPYRIGHT)) |
| `named/tinyxml` | TinyXML 2.5.3 | zlib ([readme.txt](named/tinyxml/readme.txt) and each file) |
| `named/ogg` | libogg 1.1.3 | BSD ([COPYING](named/ogg/COPYING)) |
| `named/vorbis` | libvorbis 1.2.0 | BSD ([COPYING](named/vorbis/COPYING)) |
| `named/gcc32` | GCC 3.2's libgcc and its headers | GNU General Public License, version 2 or later, for most files with GCC's exception for linking; 10 files, such as `longlong.h` and `unwind-dw2.c`, don't state the exception ([COPYING](named/gcc32/COPYING), [COPYING.LIB](named/gcc32/COPYING.LIB)) |
| `named/libstdcpp` | GCC 3.2's C++ library and its headers | the same licence; `unwind.h` and `unwind-pe.h` don't state the exception ([COPYING](named/libstdcpp/COPYING), [COPYING.LIB](named/libstdcpp/COPYING.LIB)) |
| `named/newlib` | newlib 1.8.2 | the notices in [COPYING.NEWLIB](named/newlib/COPYING.NEWLIB) |
| `named/shared/newlib` | newlib, with a few headers of GCC | [COPYING.NEWLIB](named/shared/newlib/COPYING.NEWLIB); GCC's headers [COPYING.GCC](named/shared/newlib/COPYING.GCC) |

`named/shared/sony/` has reconstructions of Sony's library functions, written for this and other projects. It isn't Sony's source text. `named/fmod/` is a reconstruction of FMOD Ex 4.16 from the executable. It isn't FMOD's source text, and none of its own header files are here; `config/fmod.csv` lists its functions. FMOD belongs to Firelight Technologies.

</details>
<details>
<summary><b>Compiler</b></summary>

| | |
|---|---|
| Compiler | Sony's GCC 3.2, `ee-gcc3.2-030926`, C++ |
| Flags of the game | `-O0 -g -fno-access-control`, assembler `-g -mdebug` |
| Flags of the sound files (`engine/Zoe*`, `engine/fmod/`) | `-O0 -G8 -fno-access-control`, assembler `-mdebug` |

`config/toolchain.json` has them. `-fno-access-control` is ours and changes no code: the records don't show the original's `friend` declarations. Each library has its own in `config/named.json`, FMOD in `config/fmod.json` (`-O3 -G0`).

</details>
<details>
<summary><b>Layout</b></summary>

| Path | |
|---|---|
| `src/` | the game's code, in the original's folders below `src/main/` |
| `engine/` | the engine's code outside `main/`, its headers in `engine/include/` |
| `named/` | the library code |
| `include/types.h`, `functions.h`, `globals.h`, `engine.h`, `constants.h` | generated from the debug records; don't edit |
| `include/library.h`, `stl.h`, `game.h`, `base.h` | written by hand |
| `config/functions.csv`, `engine.csv`, `emitted.csv`, `named.csv`, `fmod.csv`, `open.csv` | the lists that the report is made from |
| `config/accepted.csv` | odd forms that the original's instructions call for, with the evidence |
| `config/left_out.csv` | every function outside the game's own source, and what it belonged to |
| `tools/` | extraction, comparison and checks ([NOTES.md](NOTES.md)) |
| `NOTES.md`, `AGENTS.md` | what is known, and the source rules |

</details>
<details>
<summary><b>Is the comparison to be trusted?</b></summary>

`tools/selftest.py` plants mistakes and sees whether the comparison notices each. `python tools/selftest.py --objects` needs no more than the setup above; the full test needs the machine drafts of `python tools/drafts.py` first. [NOTES.md](NOTES.md) gives the results and what is not checked. The game was never run.

</details>
<details>
<summary><b>Disclaimer</b></summary>

No executable, picture, sound, 3D model or other file of the game is in this repository, and neither is a compiler. You need your own copy of the game. The source has the texts and tables that a byte match needs, among them the developers' names in the game's own credits (`Credits.cpp`). They belong to their owners.
This is an unofficial project, not connected with the game's developer or publisher, or with anybody whose name it uses.

</details>
</td>
</tr>
</table>
