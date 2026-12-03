#!/bin/sh
# Builds test/msvc/test_*.c with the MS 6.0 command-line tools and runs the
# resulting executables under wibo. Each test returns 0 when it passes.
#
# usage: test/msvc/run.sh MSVC_DIR WIBO_BINARY DEF_DIR
#   MSVC_DIR     extracted msvc6.0.tar.gz (contains Bin/ and Include/)
#   WIBO_BINARY  wibo32 executable to run the tests with
#   DEF_DIR      directory with the generated kernel32.def and msvcrt.def
set -eu

if [ "$#" -ne 3 ]; then
	echo "usage: $0 MSVC_DIR WIBO_BINARY DEF_DIR" >&2
	exit 2
fi

src=$(cd "$(dirname "$0")" && pwd)
msvc=$(cd "$1" && pwd)
wibo=$(cd "$(dirname "$2")" && pwd)/$(basename "$2")
defs=$(cd "$3" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

# wibo maps C:\ onto the host root, so /tmp/x becomes C:\tmp\x.
winpath() {
	printf 'C:%s' "$(printf '%s' "$1" | tr / '\\')"
}

tool() {
	prog=$1
	shift
	(cd "$work" && "$wibo" "$(winpath "$msvc/Bin")\\$prog" "$@")
}

export INCLUDE
INCLUDE=$(winpath "$msvc/Include")
export LIB
LIB=$(winpath "$work")

cp "$src"/entry.c "$src"/test_*.c "$src"/test_*.cpp "$work"/
cd "$work"

for lib in kernel32 msvcrt; do
	tool LIB.EXE /nologo /MACHINE:X86 "/DEF:$(winpath "$defs")\\$lib.def" "/OUT:$lib.lib"
done

tool CL.EXE /nologo /c entry.c
python3 "$src/make_except_list.py" except_list.obj

fail=0
for c in test_*.c test_*.cpp; do
	name=${c%.*}
	case $c in
	*.cpp) tool CL.EXE /nologo /GX /c "$c" ;;
	*) tool CL.EXE /nologo /c "$c" ;;
	esac
	tool LINK.EXE /nologo /NODEFAULTLIB /ENTRY:entry "/OUT:$name.exe" \
		"$name.obj" entry.obj except_list.obj msvcrt.lib kernel32.lib
	if "$wibo" "./$name.exe"; then
		echo "[  OK  ] msvc.$name"
	else
		rc=$?
		echo "[ FAIL ] msvc.$name (exit $rc)"
		fail=1
	fi
done

exit "$fail"
