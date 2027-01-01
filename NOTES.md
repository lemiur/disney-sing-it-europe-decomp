# What is known about this game

## State (2027-01-01)

**2,419 of 2,420 functions match, covering 822,860 of 823,384 bytes.** The 2,419 are 1,846 methods, 293 free functions and 280 inline functions of headers, in 227 source files and headers.

The one open function is `Profile_Space::Profile::SingleTableInsertScore` (`Profile/profile.cpp`, 524 bytes). The original sign-extends the index with `dsll32` and `dsra32`. The readable source compiles to 128 instructions against 131 in the original.

The 195 entries of routines that the compiler wrote are 157 different functions (23,900 bytes), as some are listed for several files. `emitted.py` finds all 157 in our objects, and they match. They don't count in the numbers above.

**The engine's code without optimisation is complete: 492 of 492 functions, 79,696 bytes** (`compare.py`, see "The engine" below). It is counted apart from the game.

The eight functions of `AudioPlaybackBuffer<T>` (3,780 bytes, `audio/SoundInterface.cpp`) count as methods: the game wrote the template, although the compiler emits it like its own routines.

| | functions | bytes |
|---|---|---|
| the game's own `.cpp` and `.c` files | 2,140 | 908,416 (constructors and destructors counted with their copies) |
| inline functions in the game's own headers | 280 | 27,100 |
| written by the compiler (static constructors, copies of classes) | 195 | 37,016 |
| **together to write, each function once** | **2,420** | **823,384** |
| of these in `video/BinkPS2Textures/binktextures.h`, by its name from the sample code of Bink's makers, written from the executable like the rest | 8 | 6,456 |
| **matching in `src/`** | 2,419 | 822,860 |
| machine drafts that match, each compiled by itself (not source: a starting point) | 1,889 | 414,280 |
| the same, put together as whole files (an earlier set of 1,831 drafts) | 1,830 | 396,196 |

## Accepted forms

Forms that `AGENTS.md` would not allow, kept because the original's instructions call for them. `config/accepted.csv` is the list that `rules.py` reads: each line with a rule number takes away one finding of that rule in one function. The other lines (`cast`, `const_cast`, `empty-branch`, `form`) are for the reader: no rule looks for these forms.

| function | form | evidence |
|---|---|---|
| `Carousel::MoveCardsUp` | `... - 180.0f + 0.0f` | The original has `sub.s; mtc1 $zero; add.s` in one statement (line 463). Without `+ 0.0f` the function has 110 instructions instead of 112. Of seven other spellings only the two that also add 0.0f match. That 0.0f stands for the angle at which the circle starts again is a guess. |
| `Carousel::MoveCardsAutomatic` | two empty branches (`MOVE_DOWN`, `MOVE_UP`) | The original has them (lines 486 and 490, each a `b` to the end). Two ways of joining the conditions gave 183 and 179 instructions instead of 187. |
| `glSceneButtonMenuItem::SetFocus` | `f == true` | The original loads the byte, adds `addiu 1` and branches with `bne`. `if (f)` and `if (f != false)` are one instruction short. `f == 1` matches but reads worse. |
| `glSceneButtonMenuItem::SetEnabled` | `enable == true` | The same as in `SetFocus`. |
| `SingItLogic::CheckPlayerMultiplier` | `emptyPage == true` | Both `if (emptyPage)` and `emptyPage != false` change the instructions. Comparing to 1 or putting `true` first also matches. |
| `GigModeScoreBreakdown::OnEnter` | `twoScoreBoards == true` | The comparison gives 2,265 instructions. The plain test gives 2,264. |
| `SingItGameScreen::DrawGame` | `OnYourOwn() != true` and `m_cheatMode == true` | Removing either comparison gives 568 instructions instead of 569. |
| `SingItGameScreen::DrawGame` | disabled block with a local font | The original reserves 16 bytes and records line 667 without instructions. A constant boolean gives 570 instructions instead of 569. The contents of the block are a guess. |
| `SingItGameScreen::FinishGame` | `OnYourOwn() == true` | The plain test gives 469 instructions instead of 470. |
| `HighScores::IsInNameEntryMode` | two score submission tests and two `IsDone()` tests against true | The plain tests give 421 instructions instead of 425. |
| `HighScores::CheckForNewScoreEntries` | four score submission tests against true | The plain tests give 397 instructions instead of 401. |
| `Backplate::Render`, `BarRenderer::Render`, `LineRenderer::Render`, `Caret::RenderCaret`, `RenderBall`, `RenderParticles` | `OnYourOwn() == true` | Each is one instruction longer than the plain test or `!= false`. |
| `Cursor::Update` | `active` set and tested, `0.0f + m_screenZeroOffset` | 294 instructions; 285 without both, 289 or 290 with one. `active` is a recorded local. What was there is unknown. |
| `VideoScreen::RenderTitles` | switched-off block with a local font | 16 bytes of stack and line record 394; 18 differences without it. Probably the subtitle: a guess. |
| `TeamRoundScreen::SetInfoText`, `SongSelectScreen::SetInfoText` | empty branch | 116 instructions (114 inverted) and 262 (260 inverted, 252 without). The original has a jump for each, and its line numbers leave room only for the braces. |
| `TextEntry::SetName`, `ScoreNameEntry::SetName` | explicit comparison with a bool | 129 instructions, 128 plain. |
| `ScoreNameMessageBox::UpdateInput` | explicit comparison with a bool | 300 instructions, 299 plain. |
| `TextEntry::SetName`, `ScoreNameEntry::SetName` | `j < (int) m_charPoolSize` | One instruction differs without the cast. The assertion text `playerId < (int)MAX_PLAYERS` shows the same habit. |
| `TextEntry::CalculateOffset`, `ScoreNameEntry::CalculateOffset` | `const_cast` at `DefaultTypeface()` | A const local gives 147 instructions instead of 148, and 153 instead of 154. |
| `get_next_bit_level` | one line of assembly, `plzcw` | 87 of 87 instructions and line record 117. The plain loop leaves 11 places; assembly through a second variable gives 89 instructions. |

## Audio and screen reconstruction

- `StartVideoPlayback` rounds the buffer size up to the next block and then steps back one block. Several expressions give the same 280 instructions. The original spelling is unknown.
- `PitchDetection::Update` records both `doFft` and its test. Removing the test reduces the instruction count from 91 to 88. The FFT plan uses `FFTW_ESTIMATE` (64).
- The disabled prints in `IncreaseIfQuiet` and `DecreaseIfLoud` account for line records 324 and 339 without instructions. The corresponding guess in `AttackDetector::Update` has weaker evidence. The print text is unknown. `StartMicPlayback` has an unexplained line record at 1054.
- `SingItGameScreen::RenderScore` updates the multiplier cache in a const method. The records cannot distinguish a mutable member from a cast. `HighScores::OnEnter` uses a cast to keep the recorded non-const typeface pointer. A const pointer gives 954 instructions instead of 955.
- The four slots of `ScreenPositionScreen::m_moveArrowSelection` and both loops give `NUM_ARROW_DIRECTIONS` its value of four.
- The colour initializers combine each colour mask with the alpha mask. Their order relative to other file variables matters because the compiler emits a single initialization routine for each translation unit.
- `TextProfilerStopTimer` is empty here. The original records line 207 without instructions: switched-off code stood there, probably a loop under a constant. Its contents are unknown.
- `InitTim2PictureHeader` stores the plain width in a field of `GsTex0` that counts units of 64 pixels. Nothing reads the field.
- Where the original has a line record between the two halves of an `&&`, the source nests two `if`s. 23 line records of the original still have none of ours: 8 in the `Microphone` constructor, 4 in `SingleTableInsertScore`, and 11 single ones.
- A `return;` in braces leaves a line record of its own. Six functions whose locals begin after such a test have none in the original. There the source has the positive condition around the block (`AcademyMenuScreen::Draw`, `TitleScreen::UpdateInput`). It gives the same instructions, lines and scopes.
- `tools/blocks.py` compares the scopes and order of locals with the records. Two functions differ: `SingleTableInsertScore`, and `Data::ShrinkFonts`, whose loop body ends 8 bytes later in the original. A `continue;` as its last statement gives that, but nothing says one stood there.
- Some headers stand in `game/conversions` and `game/loading`, which the records of an include spell with a capital: the original was built where case doesn't count.

## Values and declarations found by hand

- `Carousel::NUM_VISIBLE_CARDS` = 6, `SingItGenericMenu::MAX_BUTTONS` = 5, `MessageBox::kMaxOptions` = 3, `GameInput::NUM_PLAYERS` = 2: the names are recorded, the values are from the array sizes and loops that use them.
- `NewMicPS2Logitech::TryConnect` is declared with an empty body in the class: the virtual table has it, and its 9 instructions do nothing. The records list it under the .cpp file, so where its body stood is not proven.
- `LGAUD_SUCCESS` (0): named by the texts of ASSERTs. The parameters of `lgAudInit`, `lgAudEnumHint`, `lgAudRead` and `RAD_IOPStartSound` in `library.h` are from the way the code calls them.
- The microphone factories each hold two microphone pointers. Their loop bounds give `MicFactoryPS2Logitech::MAX_MICS` and `MicFactoryPS2SingStar::NUM` the value 2. The executable has no separate definitions for these members.
- Assertions name `DListSize` (4096) and `kMaxEntriesInTable` (25). These and `LGAUD_SUCCESS` are enumerators here because file constants would emit extra variables. The original declaration syntax is unknown.
- The recorded non-const `TiXmlNode::IterateChildren` returns `TiXmlNode *`. The XML loader uses that result directly.
- Six files define `std::ios_base::Init __ioinit`, the one-byte library object normally supplied by `<iostream>`. They include it (`iostream.inl`). The records attribute the generated routines to library headers. `emitted.py` compares the initializer and both wrappers of each. The records also place the file variables `RED` and `interupt_was_enabled` in TextMenuItem.cpp.
- The symbol sizes of `SingItLogic::GetInstance` and `StaticSingleton<ZoeSound::ZoeSoundSystem>::Instance` stop before the return. The instruction sequences through the delay slots occupy 208 and 112 bytes respectively. Each ends immediately before the next function. Both generated tables include the full lengths.

## What is in the executable

- **Debug info:** stabs in `.mdebug`, as GCC 3.2 writes them for C++: classes with bases, members, access, methods, slots of virtual functions, `const`; parameters, locals with their blocks and places on the stack; source lines; file names (`../../../src/main/...`, compiled in `/cygdrive/c/DEV/SingIt/build/code/obj/ps2/debug/`).
- **Not in it:** the namespace or class around a class (taken from the mangled names of its methods), the place of enumerations without a function that takes one (put into the class that uses them), parameters of function pointers, whether something was `class` or `struct`, default arguments, macros, friends, which header a class stood in.
- **The 480 KB behind `tlbtrap.s`** are link-once functions, which the linker put behind the last file. 2,406 of them (291,512 bytes) are instances of the C++ library's templates (`stl_vector.h`, `stl_algobase.h`, `stl_tree.h` ...); 420 (43,320 bytes) come from headers of the game and the engine or are copies that the compiler wrote; 908 (126,728 bytes) belong to the engine's files alone. The records name the header, the line, and every file that had them.

## The compiler

**Sony's `gcc-3.2-ee-030926` (`cc1plus`, `as`), a Linux program, with `-O0 -g`.** 1,889 drafts match with it.

| what | evidence |
|---|---|
| `-O0` | every function has `move $fp,$sp`; the drafts match |
| `-G8` (the default) | small variables and float constants are reached with `$gp`; tables and `vtable` pointers aren't |
| exceptions on | 1,292 calls of `_Unwind_Resume` in the game's functions |
| run-time type information on | `_ZTI`, `_ZTS` and `__dynamic_cast` are used |
| `as -g -mdebug` | without `-g` the assembler leaves out the `nop` behind the last `jr $ra` |
| the engine's sound files: `-O0 -G8` without `-g`, for compiler and assembler | no records of lines or types; filled delay slots. With `-g` for both, none of the 286 functions of those files and their headers matches. `folders` in `config/toolchain.json` |

- GCC 3.2-ee can give a generated copy constructor an implied `throw()` if it sees `const Class` before the first data member. The original copies of `SongData::Page`, `GameInput` and `GameOutput` lack that exception handler, and so do those of `SongData::Syllable`, `SongRenderer::Line` and `SongRenderer::Syllable`. Their fields precede the methods here, and `PitchHistory` follows `Page` because one of its parameters mentions `const SongData::Page &`.
- `-fno-access-control` is ours: the original had friends that the records don't show. It changes no code.
- No function of the game is declared with `throw()`: with it on the inline functions that call nothing, 9 drafts fewer match and none more. The C functions in `library.h` have it, as newlib's headers do for C++: not proven one by one.
- **The C++ library's headers are GCC 3.2's**, in `named/libstdcpp`, adapted to Sony's; `include/stl.h` includes the ones the game uses, and the library in `named/` is built with the same files. Their templates are written out in the game's objects, as in the executable.
- The compiler can't open files on a Windows drive (32-bit, "Value too large"), so `tools/cc.sh` works in `/tmp`.

## Left out

**Before any code is left out of this project, for whatever reason, the project's owner has to be asked.** That goes for people and for AI agents alike.

`config/left_out.csv` names every function of the executable outside of the game's own source, and what it belonged to when first classified. The engine's functions without optimisation, which it includes, are now written (`config/engine.csv`). What is left of all the code that is not the game's is optimised, but for the 10 functions under "Code emitted with other code".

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

## FMOD

`named/fmod/` holds FMOD Ex 4.16, as far as it is written: 936 of 3,157 functions match, 62,208 of 684,632 bytes. `tools/fmod.py` compiles and compares it, `config/fmod.csv` lists every function with the original's file.

- **Written:** the public methods and C functions of all classes, the raw decoder, strings, file kinds and memory pools in part, and short functions of the main classes. Of the large functions hardly any.
- **Options:** `-O3 -G0` for every file. Of 55 functions tried in 10 files, 50 match with `-O3`, 7 with `-O2`; no other option alone does better. Exceptions and type information were on.
- **Members** of the main classes are worked out from the instructions. `tools/fmod_layout.py` lets the compiler check their offsets and the sizes of the classes, `tools/fmod_trace.py` shows what each function does with an offset. Matching bytes don't prove a name: most are ours.
- **Virtual functions** of `EventI`, `EventGroupI`, `EventSystemI` and `ChannelReal` are declared from the executable's tables. Their return types are `FMOD_RESULT` unless a caller shows another.
- **Constants** come from the executable's texts and uses, or were checked against the public headers of FMOD Ex 4.13. A few values can have changed until 4.16.
- **Open** functions that are written have `// OPEN:` with what differs.
- **Still missing:** `tools/rules.py` reports 426 findings in `named/fmod/`: 385 functions without a description and 41 lines over 160 columns.

## The engine

- **Where it stands:** `engine/` holds the files of the original's `src/` outside of `main/`, `engine/include/` its headers. The original kept some headers in the folders of its libraries (zoeMath, glTools and others); here they are all in one folder.
- **Counting:** `config/engine.csv` lists the 492 functions built without optimisation, at 492 addresses: many are one inline function that several files have a copy of. `extract.py` puts them into `config/functions.csv` with the kind `engine`. A function matches when one of our objects has it right, that of the original's file first. A `static` function of a header is looked for in the file that had it, and a copy in a file that had none is a difference.
- **Data:** `compare.py` compares variables, virtual tables and the CRC table. The constants of the sound files are compared one file at a time with the names that the executable's symbol table gives for that file. Variables of the memory card files without a symbol of their own are in `config/engine_variables.csv`, with addresses from the debug records.
- **Names:** the memory card files have full records, so their names are the original's. The sound files have none: their class layouts are from the code, names from assertion texts and local symbols are the original's, and the others are ours, many marked `// our name`.
- **FMOD and Sony:** names of functions, types, structure members and constants are those of FMOD Ex's and Sony's public interfaces (`fmod_event_calls.h`, `fmod_errors.h`, `fmod/ZoeSoundFmodConstants.h`, `mc_sony.h`). The declarations are written for this project. Values, offsets and types agree with the executable. FMOD's names were checked against the public headers of FMOD Ex 4.13; the game has 4.16. Not in those headers, so not checked: the event system (`FMOD_EVENT...`, `FMOD_Event...`) and `FMOD_SPU2_...`; the functions' names are in the executable's symbols. `FMOD_Memory_Initialize` has a sixth argument in the game, and five in 4.13. Sony's were not compared with its headers. The results of `FMOD_RESULT` got their names by their texts in `FMOD_ErrorString`: 4.13 has 87 of the 88. Its text of `FMOD_ERR_SUBSOUNDS` is another one, and `FMOD_ERR_SUBSOUND_CANTMOVE` (71) is not in 4.13: the name is that of later releases, from knowledge of them and not from a header here. `kEventMode` (2, the mode an event is asked for with) is ours, and so are the names of parameters.
- **`named/shared/sony/00/include/libmc.h`** can't be included: its types of the SIF are already in `types.h`, and its string functions lack the `throw()` of `library.h`. `mc_sony.h` repeats its directory entry with the same names.
- **`zoeMath.h`:** the 99 files of the game whose records name `zoeMath.h` and `zoeMath_ps2_c.h` include `zoeMath.h`; each has its own copy of the `static` `operator*`. Which header of the original brought it in is not recorded: no other header of the game is in all 99 files.
- **`MsgBox`'s messages** are `zoeMC::eMCMsg`. The game's records put the enumeration into `MsgCallbackParams`; the engine's records and the mangled name say otherwise.
- **Mistakes of the original** are kept and marked `// BUG:`.
- **Scopes:** in `zoeMC::Update` three `break;` stand inside the braces of their case, the others behind them: the records end those three blocks behind the jump.

## The tools

| | |
|---|---|
| `world.py` | reads the executable once (`build/world.pickle`): classes by full name, functions, variables |
| `extract.py`, `constants.py` | `include/types.h`, `functions.h`, `globals.h`, `engine.h`, `constants.h`, `config/functions.csv`, `symbols.csv`, `variables.csv` |
| `build.py --types` | every class has its original size |
| `compare.py`, `match.py` | the game and the engine: instructions, addresses, missing and extra variables, initial values, virtual tables |
| `show.py`, `texts.py` | the original's listing, its texts |
| `draft.py`, `drafts.py`, `draft_files.py` | machine drafts: one function, all functions tried in several ways, whole files |
| `blocks.py` | scopes and order of locals against the records |
| `rules.py` | the rules of AGENTS.md, by patterns: it doesn't parse C++ and can miss things. Reads `config/accepted.csv` |
| `link.py` | links the objects with GNU ld and lists the files that come out as in the original (`--write`: `config/linked.csv`). On 2027-01-01 none of 164 did; it takes more than ten minutes |
| `status_chart.py`, `progress_report.py` | the progress map, the figures of the README and the report for ByteMatch, from the lists in `config/` alone; open functions of the game and the engine stand in `config/open.csv`, by hand |
| `selftest.py` | plants mistakes in matching drafts: 229 compiled (numbers, floats, texts, methods, members, variables, conditions, ASSERT lines), 228 noticed. The other renames a local constant that nothing uses, which changes no instruction (`blocks.py` compares such names): the test ends with exit code 0 when this one alone is unnoticed, and with 1 for any other. Needs the drafts: run `drafts.py` first |

A function goes by its mangled name everywhere (functions.csv, table.csv, show/, drafts). A constructor or destructor is one function; `symbols` in functions.csv lists its copies, and all of them are compared.

The comparator follows each singleton's cleanup pointer and compares the referenced callback body. It checks file-local linkage for free functions and locates computed initializers by compilation unit, including those attributed to headers. `compare.py --lines` reports original-only line records by offset and multiplicity. The current comparison finds 23. A difference in source layout can change these records without changing the instructions.

`selftest.py --objects` tests two damaged cleanup routines, two incorrect colour-mask loads, two changes of function linkage and two missing line records. It also swaps two locals and removes a scope for `blocks.py`. For `emitted.py` it changes an instruction behind a symbol's size, asks for a length that doesn't fit, and turns a call to a static function to another one and into its middle. For the engine it changes a value of the CRC table, a constant of a sound file, a constant of a header that a sound file includes, a slot of a virtual table and an instruction, and adds a copy of a `static` function in a file that had none. All twenty changes were detected.

## Not checked

- The tables for exceptions (`.gcc_except_table`, `.eh_frame`), and the order of functions and variables in a file.
- Extra copies of constructors in a header's unit.
- A static of a function has to stand where the function's record says. No record names the guard of such a static: it is only checked to be a zeroed place without a name, the same one everywhere.
- When a shared header introduces a variable recorded in another file, the inventory checks for a definition in the source before reporting it as extra. This is a pattern check. It can miss unusual declarations. Standalone header builds have no original object for a full inventory.
- The source rules check for a boolean comparison once per line. Two comparisons on one line can produce just one finding.
- Variables of a file whose name another variable has too (`interupt_was_enabled`): their values aren't compared.
- The tables for exceptions of the engine, and a link of the game or the engine.
- The source in `engine/` was read against the listing only in part, its names of Sony were not compared with Sony's headers, and those of FMOD only with 4.13's, which lack the event system and `FMOD_SPU2_...`.
- The source in `src/` was read against the original's listing only in part. That its comments are true of the running game is not checked.
- `include/library.h`: names of parameters and most types of the C functions come from general knowledge and from the calls. Return types `int` in `engine.h` mean "not known".
- The members of `glScene::Node`, `Component` and `Text` (`config/fixes.json`) were found from the use; the names are ours.
- A constant that stood in a namespace is written without it: only a text of `assert()` shows it (`Audio::kPlayersMax`).
- The game was never run.

## Public library comparison (2027-01-01)

The following totals count original addresses once in `config/named.csv`, including unresolved entries. Some boundaries between libraries differ from those of `left_out.csv`. None of these count in the game's numbers.

| Library | Matches / functions | Matched / total bytes | Build |
|---|---:|---:|---|
| Lua 5.1.2 | 608 / 608 | 105,232 / 105,232 | O1 G8, 52-word aligned EE jump buffer |
| TinyXML 2.5.3 | 228 / 233 | 43,372 / 43,748 | O1 G8, STL, exceptions, original assertion paths |
| Ogg 1.1.3 candidate | 48 / 52 | 4,532 / 6,884 | O3 G0 |
| Vorbis 1.2.0 candidate | 122 / 192 | 43,268 / 88,624 | O3 G0, short double |
| GCC 3.2 runtime and CRT | 74 / 95 | 16,608 / 28,972 | O2 G0, GOFAST and separate runtime objects |
| libstdc++ and libsupc++ 3.2 | 775 / 1,183 | 68,944 / 161,040 | O2 G0, generic atomicity |
| newlib 1.8.2 candidate plus existing sources | 182 / 244 | 50,004 / 88,492 | O2 G0, IEEE libm, reentrant allocation |
| Sony SDK, existing entries only | 423 / 478 | 32,188 / 44,264 | Original per-file settings |
| FFTW 3.1.2 | 1,026 / 1,026 | 840,660 / 840,660 | O0 G8, single precision, alloca |

Together 3,486 of 4,111 functions and 1,204,808 of 1,407,916 bytes match. FFTW is under the GNU General Public License and stands alone in `named/fftw` with COPYING and COPYRIGHT. The project's owner allowed its publication on 2027-01-01.

The new builds use EE GCC 3.2-030926. Every file outside of `named/shared` that isn't as published says what was changed, nearly always in its first lines. `named/shared/newlib` came from earlier projects: thirteen of its files have small changes without a note, and its `limits.h` is put together from GCC's. `tconfig.h`, `c++config.h`, `cpu_limits.h`, `gthr.h`, `gthr-default.h`, `config_types.h`, `setjmp.h` and FFTW's `config.h` are written for this project, mostly in place of files that a library's configure makes, and say so. The compiler input archive includes headers by suffix, so extensionless C++ headers and .tcc files have .inl appended and their include directives follow those names. GCC and newlib use small compilation units to select the published runtime routines. The generated target headers describe a comparison build. They have not been verified for running or linking a complete program.

- Lua's stock print calls tostring and writes tab-separated values with fputc and fputs. The stock debug prompt reads with fgets and executes the line through luaL_loadbuffer and lua_pcall. Both compare exactly.
- **The C++ library is older than GCC 3.2.0's.** The EE symbols have `__normal_iterator` in `std`. `basic_ios` holds the exception mask and the state (+0xbc, +0xc4), `ios_base` has its words before the spare one, `basic_streambuf` has a pointer and a size for the putback buffer (+0x38, +0x3c) and no `_M_pos`, and `istreambuf_iterator` holds -2 when it has no character. Seven files in `named/libstdcpp` were changed after the executable's instructions; the exact revision isn't known and the new members' names `_M_pback_size` and `_M_pback` are partly ours. 106 more functions match with it, eight of TinyXML's stream routines among them. `_M_grow_words` and the file buffer (its `_M_file` is a pointer, its `mbstate_t` has 24 bytes) still differ.
- In TinyXML `SetAttribute` differs, and four non-const inline methods have no emitted copy here.
- Ogg and Vorbis are part of FMOD in the game. Their sources here are the public releases with `int` for `long`, because the counts have 32 bits. FMOD allocation calls pass the source location. The #line directives restore paths and line numbers from those arguments. The read chunk is 8,500 bytes and sync growth adds 16. Float calls include powf, floorf, sinf and cosf. The allocator declarations are inferred. Stream initialization, page handling and oggpackB_read still differ. Vorbis has 65 differences and five missing names, including floor0_map_lazy_init. Exact Xiph revisions remain unproven.
- The unwind context's language data at 0x2cc and region at 0x2d8 imply 176 frame registers. Arithmetic, packing, frame registration and EE threading remain open. The saved single-thread configuration cannot reproduce EE locks. C++ also differs in locale and file buffer layouts. The build uses the library's own instantiations only.
- Newlib's signal switch uses integer case labels for GCC 3.2. The EE conversions strtoll and strtoull are declared for locale compilation. Their implementations, machine assembly and parts of formatted I/O remain open. The executable identifies Sony SDK 3100 while the shared pad file identifies 2800. An alternate 991111 compiler selection recovered none of the 55 differences.
- FFTW calls exit on assertion failure. The allocator and planner assertions carry the original relative filenames. Identical static bodies can confuse named.py. It first assigned both okp functions at 0x3da290 and 0x3da490 to r2hc.c. The hc2r and r2hc genus records point to the respective functions. Twelve further ties were resolved by relative positions of unique functions in each object. The checker needs those anchors and one-to-one assignment to infer this on a fresh table. The existing five Sony Copy entries still point to one file. Their original individual ownership is unverified.

The named comparison checks emitted functions and references. It does not prove full data tables, runtime behavior, upstream revision identity or unique origins for identical code. The remaining 625 entries comprise 458 differences and 167 missing definitions.

## Code emitted with other code (2027-01-01)

`config/emitted.csv` lists every function with a frame pointer that is neither in `config/functions.csv` nor matched in `config/named.csv`. `tools/emitted.py` compares each one with the symbol of the same name in every object of `src/` and `named/`, as `compare.py` does, and checks `static` against the executable. `selftest.py --objects` plants mistakes for what it allows beyond that.

| Library | match | differs | missing |
|---|---:|---:|---:|
| Game (constructor copies, compiler-made functions, `__assert`) | 462 / 119,220 bytes | 0 | 0 |
| C++ templates in the game's files | 2,361 / 283,724 | 1 / 1,160 | 0 |
| C++ library helpers | 18 / 1,608 | 0 | 0 |
| GCC threads | 74 / 5,180 | 0 | 0 |
| TinyXML, FMOD, newlib, SingStar microphone | 2 / 3,008 | 1 / 104 | 8 / 476 |

**Optimised, not counted.** 26 functions (26,680 bytes) have a frame pointer only because of `alloca` (a few of a size known at compile time): 8 of Vorbis (built with `-O3`), 14 of libstdc++ (`-O2`) and 4 of FMOD. Behind `move fp, sp` they don't store their first argument, which every function built at `-O0` does first; their arguments stay in registers and the delay slots are filled. The tool marks them `optimised`.

**Callbacks.** 21 of the 462 are copies of the cleanup callbacks `__tcf_N` of `audio/Singleton.h`, one for each file that used the singleton. Here only the header's own object has them, so all 21 are compared with those. The executable's copies count as separate functions, because they are at separate addresses.

**Sizes.** For some functions that the linker had several copies of, the executable's symbol gives the size of a shorter copy: `_Rb_tree_rotate_left` has 84 in the symbol and 244 in the code. The tool compares the full length when ours fits before the next symbol and only zeros follow. The byte counts are still the symbols' sizes.

**Sony's C++ library**, as the executable shows it, differs from GCC 3.2's published headers. Each changed file says so at its top:

- `__normal_iterator` subtracts another of its type with a member; `==`, `!=`, `<`, `>`, `<=`, `>=` have the two-type form alone; `!=` calls `==`.
- `basic_string::replace` has no overloads for pointers and iterators beside the template. The executable lacks those four functions, and its `append(const char *, const char *)` calls the template. With them gone, all 16 functions behind `std::string` from two `const char *` match.
- `<new>` has no placement `operator delete`. `<iostream>` defines `__ioinit` outside of `std`.
- `gthr-default.h` locks with `DIntr` and `EIntr` and has `static int interupt_was_enabled`.
- `__default_alloc_template` rounds to 16 bytes, not 8, and has no `extern template`.

**What else the records needed.** `extract.py` no longer declares the constructors and destructors that the compiler wrote, which kept them from being written out (of an abstract class only the base copy of the constructor exists). A `std::vector<T>` in front of `class T`, or a member function that returns `std::string` in front of the data, gives `T`'s copies an implied `throw()` that the original's don't have; `extract.py` orders these classes. `SING/assert_fail_ps2.c` is the one C file: it has no debug records and filled delay slots, so `cc.sh` builds `.c` files without `-g`. A header compiled alone now takes `inline` away from the project's headers only, not from the library's.

**Open.**

- `vector<char>::_M_fill_insert`: two instructions in the code of `max`. The original compares the values where the library calls `std::max`. With `#define max(a, b) (((a) > (b)) ? (a) : (b))` in front of `<vector>` in `data/FrontendSkin.cpp` the function matches and nothing else changes, so a header of the original probably had such a macro. It isn't in the source, because no record shows where it stood.
- TinyXML 5, `sqrt`/`sqrtf` 2 of newlib, the SingStar microphone 2.
