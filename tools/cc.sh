# cc.sh FOLDER JOBS -- compile the files listed in FOLDER/units with the original compiler. Runs in WSL; tools/build.py calls it.
# FOLDER/options names the units that have flags of their own (config/toolchain.json, "folders").
#
# FOLDER has include/ and src/main/, as the original's tree had: its compiler was called in build/code/obj/ps2/debug with ../../../src/main/FILE, and that
# spelling is in the messages of assert(). A header with inline functions is compiled as a file of its own, with `inline` taken away from the
# project's headers (not from the library's, which stl.h includes first).
# The compiler is an old 32-bit program that can't open files on a Windows drive, so everything happens in a folder of Linux.
root=$1; jobs=$2
one() {
  local unit=$1 out="$2/out/$1" lang=c++ cc=$cc wrap=""
  mkdir -p "$(dirname "$out")" "$2/a/b/c"; cd "$2/a/b/c" || exit 1
  local input="../../../src/main/$unit" cflags=$cflags asflags=$asflags
  case "$unit" in engine/*) input="../../../src/${unit#engine/}";; esac
  local own; own=$(awk -F '\t' -v u="$unit" '$1 == u { print $2 "\t" $3 }' "$2/options")
  [ -z "$own" ] || { cflags=${own%%$'\t'*}; asflags=${own#*$'\t'}; }
  case "$unit" in
    # the one C file, SING/assert_fail_ps2.c, has no debug records and filled delay slots: it was built without -g
    *.c) lang=c; cc=$cc_c; cflags="-O0" asflags="";;
    # The wrapper stands in the folder we are in, so that __FILE__ of the header is the original's ../../../src/main/...
    *.h) wrap="unit_${unit//\//_}.cpp"; printf '#include "stl.h"\n#define inline\n#include "game.h"\n#include "%s"\n' "$input" > "$wrap"; input="$wrap";;
  esac
  rm -f "$out.o"
  local lib="-I ../../../named/libstdcpp/include -I ../../../named/gcc32/include -I ../../../named/newlib/include"
  local d="-D__GNUC__=3 -D__GNUC_MINOR__=2 -D__GNUC_PATCHLEVEL__=0 -Dmips -DMIPSEL -DR5900 -D__ee__ -D__mips__ -D__MIPSEL__ -D__R5900__ -D__mips=3 -D__mips64 -D__NO_INLINE__ -D__STDC_HOSTED__=1"
  d="$d -D_GLIBCPP_RESOLVE_LIB_DEFECTS -D_GLIBCPP_USE_LONG_LONG -U__SIZE_TYPE__ -D__SIZE_TYPE__=unsigned -U__PTRDIFF_TYPE__ -D__PTRDIFF_TYPE__=int -U__WCHAR_TYPE__ -D__WCHAR_TYPE__=int"
  [ $lang = c ] || d="$d -D__GNUG__=3 -D__DEPRECATED -D__EXCEPTIONS -D__GXX_WEAK__=1 -D_GNU_SOURCE -D__cplusplus"
  { "$cpp" -lang-$lang $d -I . -I ../../../include $lib -I ../../../src/main "$input" "$out.i" &&
    "$cc" -quiet $cflags -w -fmessage-length=0 "$out.i" -o "$out.s" < /dev/null &&
    "$as" $asflags -o "$out.o" "$out.s"; } > "$out.log" 2>&1
  rm -f "$out.i" ${wrap:+"$wrap"}
  sed -i 's#\.\./\.\./\.\./##g' "$out.log"
}
export -f one; export cc cc_c cpp as cflags asflags
tr '\n' '\0' < "$root/units" | xargs -0 -P "$jobs" -I{} bash -c 'one "$1" "$2"' _ {} "$root"
