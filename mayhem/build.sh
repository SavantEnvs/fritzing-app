#!/usr/bin/env bash
#
# mayhem/build.sh — fritzing-app fuzz harnesses + upstream unit tests.
#
# Fritzing's full build (phoenix.pro) is a Qt6 GUI app. The untrusted-input parsers (SVG
# clean-up/split/gerber, svg path grammar, gEDA/KiCad importers, .fzp info) live in src/svg,
# src/utils and src/model and only need QtCore/Gui/Xml/Svg/Widgets + header-only boost/svgpp, so
# we compile exactly those upstream sources (the same sets tests/auto/*.pro use) with the
# sanitizer flags and link them into each harness. The upstream Boost.Test unit tests
# (tests/auto/test_textutils, tests/auto/test_svg) are built with normal flags for test.sh.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"
MOC=/usr/lib/qt6/libexec/moc
QT_MODS="Qt6Core Qt6Gui Qt6Xml Qt6Svg Qt6Widgets Qt6SvgWidgets quazip1-qt6"
QTF="$(pkg-config --cflags $QT_MODS) -fPIC"
QTL="$(pkg-config --libs $QT_MODS)"
# QT_NO_DEBUG matches upstream release builds (Qt's inline Q_ASSERTs off, so ASan reports the
# real out-of-bounds access instead of a Qt assert abort).
DEFS='-DQT_NO_DEBUG -DGIT_VERSION="fuzz" -DGIT_DATE="2025-01-01"'
INC="-I$SRC/src -I$SRC/src/utils -I$SRC/src/svg"

SRCS="utils/textutils.cpp utils/textmetrics.cpp utils/misc.cpp utils/graphicsutils.cpp
utils/folderutils.cpp utils/sanitizeforpath.cpp utils/lockmanager.cpp utils/fmessagebox.cpp
debugdialog.cpp viewlayer.cpp version/version.cpp
model/fzpinfo.cpp model/floaderror.cpp
svg/kicadmodule2svg.cpp svg/kicadschematic2svg.cpp svg/kicad2svg.cpp svg/x2svg.cpp
svg/gedaelement2svg.cpp svg/gedaelementparser.cpp svg/gedaelementlexer.cpp svg/gedaelementgrammar.cpp
svg/svg2gerber.cpp svg/svgflattener.cpp svg/svgfilesplitter.cpp
svg/svgpathparser.cpp svg/svgpathlexer.cpp svg/svgpathgrammar.cpp svg/svgpathrunner.cpp svg/svgtext.cpp"
MOCH="debugdialog.h viewlayer.h svg/svgfilesplitter.h svg/svgpathrunner.h svg/svgflattener.h svg/svg2gerber.h model/fzpinfo.h model/floaderror.h utils/lockmanager.h utils/fmessagebox.h"

# build/ and build-*/ at the repo root are gitignored by upstream (/build*), so `git clean -ffdX`
# removes them; every step below regenerates them.
B="$SRC/build-fuzz"
mkdir -p "$B/moc" "$B/obj"

# 1) moc + compile the upstream sources with the sanitizer flags (instrumented project code)
for h in $MOCH; do
  "$MOC" $DEFS $INC "src/$h" -o "$B/moc/moc_$(basename "${h%.h}").cpp"
done
compile() { # <src> <obj>
  $CXX -std=c++20 -O1 $SANITIZER_FLAGS $DEBUG_FLAGS -fsanitize=fuzzer-no-link $DEFS $QTF $INC -c "$1" -o "$2"
}
export -f compile; export DEFS QTF INC
{
  for s in $SRCS; do echo "src/$s $B/obj/$(echo "$s" | tr / _).o"; done
  for m in "$B"/moc/*.cpp; do echo "$m $B/obj/$(basename "$m" .cpp).o"; done
  echo "mayhem/harnesses/fzsvgrenderer_stub.cpp $B/obj/fzsvgrenderer_stub.o"
} | xargs -P "$MAYHEM_JOBS" -n 2 bash -c 'compile "$0" "$1"'
rm -f "$B/libfritzing_fuzz.a"
ar rcs "$B/libfritzing_fuzz.a" "$B"/obj/*.o

$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o "$B/lsan_off.o"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$B/standalone_main.o"

# 2) each harness: libFuzzer binary + run-once standalone reproducer
HARNESSES="fuzz_kicad_mod fuzz_kicad_sch fuzz_svg2gerber fuzz_svgfilesplitter fuzz_textutils fuzz_transform fuzz_svgpath fuzz_fzpinfo fuzz_unzip"
for h in $HARNESSES; do
  $CXX -std=c++20 -O1 $SANITIZER_FLAGS $DEBUG_FLAGS -fsanitize=fuzzer-no-link $DEFS $QTF $INC \
    -c "mayhem/harnesses/$h.cpp" -o "$B/$h.o"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "$B/$h.o" "$B/lsan_off.o" \
    "$B/libfritzing_fuzz.a" $QTL -o "$SRC/$h"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS "$B/standalone_main.o" "$B/$h.o" "$B/lsan_off.o" \
    "$B/libfritzing_fuzz.a" $QTL -o "$SRC/$h-standalone"
done

# 2b) fuzz_geda: AFL file-input target (see mayhem/harnesses/afl_geda.cpp for why). The gEDA importer
#     same upstream sources are rebuilt with afl-clang-fast++ (AFL edge instrumentation + the same
#     sanitizers) into build-fuzz/afl/.
AFLCXX="${AFL_CXX:-afl-clang-fast++}"
A="$B/afl"
mkdir -p "$A"
GEDA_SRCS="$(for x in $SRCS; do echo "src/$x"; done) $B/moc/*.cpp mayhem/harnesses/fzsvgrenderer_stub.cpp
mayhem/harnesses/afl_geda.cpp"
aflcompile() { # <src> <obj>
  AFL_QUIET=1 $AFLCXX -std=c++20 -O1 $SANITIZER_FLAGS $DEBUG_FLAGS $DEFS $QTF $INC -c "$1" -o "$2"
}
export -f aflcompile; export AFLCXX
for s in $GEDA_SRCS; do echo "$s $A/$(basename "$s" .cpp).o"; done \
  | xargs -P "$MAYHEM_JOBS" -n 2 bash -c 'aflcompile "$0" "$1"'
AFL_QUIET=1 $AFLCXX $SANITIZER_FLAGS $DEBUG_FLAGS "$A"/*.o "$B/lsan_off.o" $QTL -o "$SRC/fuzz_geda"

# 3) upstream unit tests (Boost.Test, header-only runner) with NORMAL flags
T="$SRC/build-tests"
mkdir -p "$T"
$CXX -std=c++20 -O1 $COVERAGE_FLAGS -DGIT_VERSION='"t"' -DGIT_DATE='"t"' $QTF $INC \
  tests/auto/test_textutils/*.cpp src/utils/textutils.cpp src/utils/textmetrics.cpp \
  $QTL -o "$T/test_textutils"
$CXX -std=c++20 -O1 $COVERAGE_FLAGS -DGIT_VERSION='"t"' -DGIT_DATE='"t"' $QTF $INC \
  tests/auto/test_svg/*.cpp src/svg/svgtext.cpp src/svg/svgpathlexer.cpp src/svg/svgpathparser.cpp \
  src/svg/svgpathgrammar.cpp src/utils/textutils.cpp src/utils/textmetrics.cpp \
  $QTL -o "$T/test_svg"
echo "build.sh: done"
