#!/bin/sh
# Cross-compiles R Oca and leaves dist/<arch>/ROca, resources attached.
# Uses the RenkuOS build trees in local containers, as R Memo's
# tools/cross-build.sh does:
#
#   tools/cross-build.sh arm64      gcc 13, the arm64 tree (haiku-builder)
#   tools/cross-build.sh x86_64     gcc 13, an x86_64 sysroot (haiku-chromium)
#   tools/cross-build.sh x86_gcc2   the 32-bit hybrid's secondary gcc 13
#                                   (vaio-p-builder); the package is roca_x86
#
# The terminal is Haiku's Terminal code (src/term), which wants a few private
# headers (shared, kernel, libroot, textencoding); haiku_devel ships them.
#
#   ARM64_CONTAINER   default haiku-builder
#   ARM64_GENERATED   default /root/renku-arm64-work/generated.arm64
#   X64_CONTAINER     default haiku-chromium
#   X64_SYSROOT       default /root/sysroot-x64
#   X64_CXX           default /root/gen-x64/cross-tools-x86_64/bin/x86_64-unknown-haiku-g++
#   X86_CONTAINER     default vaio-p-builder
#   X86_GENERATED     default /vaio-p/work/generated.x86_gcc2h
set -e

ARCH="$1"
HERE="$(cd "$(dirname "$0")/.." && pwd)"
OUT="$HERE/dist/$ARCH"

ARM64_CONTAINER="${ARM64_CONTAINER:-haiku-builder}"
ARM64_GENERATED="${ARM64_GENERATED:-/root/renku-arm64-work/generated.arm64}"
X64_CONTAINER="${X64_CONTAINER:-haiku-chromium}"
X64_SYSROOT="${X64_SYSROOT:-/root/sysroot-x64}"
X64_CXX="${X64_CXX:-/root/gen-x64/cross-tools-x86_64/bin/x86_64-unknown-haiku-g++}"
X86_CONTAINER="${X86_CONTAINER:-vaio-p-builder}"
X86_GENERATED="${X86_GENERATED:-/vaio-p/work/generated.x86_gcc2h}"

case "$ARCH" in
arm64|x86_64|x86_gcc2) ;;
*) echo "usage: $0 arm64|x86_64|x86_gcc2" >&2; exit 1 ;;
esac

mkdir -p "$OUT"
rm -f "$OUT/ROca"

# Runs inside the container with CXX, HDR (develop/headers), LIBS, RC, XRES
# and LD_LIBRARY_PATH set; compiles src/ and writes ROca to stdout as tar.
cat > "$HERE/dist/.build.sh" <<'SCRIPT'
set -e
P=$HDR/private
FLAGS="-O2 -Wall -Wno-multichar -Wno-unused -Wno-class-memaccess"
FLAGS="$FLAGS -Wno-deprecated-copy -Wno-overloaded-virtual -Wno-sign-compare"
INC="-Isrc -Isrc/term -I$P -I$P/shared -I$P/kernel -I$P/libroot -I$P/system"
INC="$INC -I$P/textencoding -I$P/interface"
objs=
for f in src/*.cpp src/term/*.cpp src/term/*.c; do
	o=obj/$(echo $f | tr / _).o
	mkdir -p obj
	case $f in
	*.c) $CC -c $f -O2 $INC -o $o >&2 ;;
	*) $CXX -c $f $FLAGS $INC -o $o >&2 ;;
	esac
	objs="$objs $o"
done
$CXX -o ROca $objs -Xlinker -soname=_APP_ $LIBS >&2
if [ -n "$RC" ]; then
	$RC -o app.rsrc src/app.rdef src/term/XColors.rdef >&2
	$XRES -o ROca app.rsrc >&2
fi
tar cf - ROca
SCRIPT

payload() {
	( cd "$HERE" && COPYFILE_DISABLE=1 tar --no-xattrs -cf - src \
		-C dist .build.sh )
}

# Resources for a binary built where there is no rc/xres: the arm64 tree's
# host tools handle any ELF.
attach_resources() {
	( cd "$HERE" && COPYFILE_DISABLE=1 tar --no-xattrs -cf - src/app.rdef \
		src/term/XColors.rdef -C "$OUT" ROca ) \
		| docker exec -i "$ARM64_CONTAINER" sh -c "
			set -e
			W=/tmp/roca-res-\$\$; mkdir -p \$W && cd \$W && tar xf -
			T=$ARM64_GENERATED/objects/linux/arm64/release/tools
			RC=\$T/rc/rc; [ -x \$RC ] || RC=\$T/rc
			export LD_LIBRARY_PATH=$ARM64_GENERATED/objects/linux/lib
			\$RC -o app.rsrc src/app.rdef src/term/XColors.rdef >&2
			\$T/xres -o ROca app.rsrc >&2
			tar cf - ROca; cd /; rm -rf \$W" \
		| tar xf - -C "$OUT"
}

case "$ARCH" in
arm64)
	G="$ARM64_GENERATED"
	P="$G/objects/haiku/arm64/packaging/packages_build/minimum"
	payload | docker exec -i "$ARM64_CONTAINER" sh -c "
		set -e
		W=/tmp/roca-cross-\$\$
		mkdir -p \$W/sysroot/boot/system && cd \$W && tar xf -
		ln -sfn $P/hpkg_-haiku_devel.hpkg/contents/develop \$W/sysroot/boot/system/develop
		SYSLIBS=\$(ls -d $G/build_packages/gcc_syslibs-*-arm64/lib | head -1)
		export CXX=\"$G/cross-tools-arm64/bin/aarch64-unknown-haiku-g++ --sysroot=\$W/sysroot\"
		export CC=\"$G/cross-tools-arm64/bin/aarch64-unknown-haiku-gcc --sysroot=\$W/sysroot\"
		export HDR=$P/hpkg_-haiku_devel.hpkg/contents/develop/headers
		export LIBS=\"-L$P/hpkg_-haiku.hpkg/contents/lib -L\$SYSLIBS -L\$W/sysroot/boot/system/develop/lib -lbe -ltracker -ltextencoding -llocalestub -lstdc++\"
		T=$G/objects/linux/arm64/release/tools
		RC=\$T/rc/rc; [ -x \$RC ] || RC=\$T/rc
		export RC XRES=\$T/xres LD_LIBRARY_PATH=$G/objects/linux/lib
		sh .build.sh; cd /; rm -rf \$W" \
		| tar xf - -C "$OUT"
	;;
x86_64)
	payload | docker exec -i "$X64_CONTAINER" sh -c "
		set -e
		W=/tmp/roca-cross-\$\$; mkdir -p \$W && cd \$W && tar xf -
		export CXX=\"$X64_CXX --sysroot=$X64_SYSROOT\"
		export CC=\"\$(echo $X64_CXX | sed 's/g++\$/gcc/') --sysroot=$X64_SYSROOT\"
		export HDR=$X64_SYSROOT/boot/system/develop/headers
		export LIBS=\"-L$X64_SYSROOT/boot/system/develop/lib -L$X64_SYSROOT/boot/system/lib -lbe -ltracker -ltextencoding -llocalestub -lstdc++\"
		export RC= XRES=
		sh .build.sh; cd /; rm -rf \$W" \
		| tar xf - -C "$OUT"
	attach_resources
	;;
x86_gcc2)
	G="$X86_GENERATED"
	P="$G/objects/haiku/x86_gcc2/packaging/packages_build/regular"
	payload | docker exec -i "$X86_CONTAINER" sh -c "
		set -e
		W=/tmp/roca-cross-\$\$; mkdir -p \$W && cd \$W && tar xf -
		SYSLIBS=\$(ls -d $G/build_packages/gcc_x86_syslibs-13* | head -1)
		SYSDEVEL=\$(ls -d $G/build_packages/gcc_x86_syslibs_devel-13* | head -1)
		S=\$W/sysroot/boot/system
		mkdir -p \$S/develop/lib
		ln -sfn $P/hpkg_-haiku_devel.hpkg/contents/develop/headers \$S/develop/headers
		cp -a $P/hpkg_-haiku_x86_devel.hpkg/contents/develop/lib/x86 \$S/develop/lib/
		ln -sfn $P/hpkg_-haiku_x86.hpkg/contents/lib \$S/lib
		X86DEV=$P/hpkg_-haiku_x86_devel.hpkg/contents/develop
		export CXX=\"$G/cross-tools-x86/bin/i586-pc-haiku-g++ --sysroot=\$S/../.. -I\$X86DEV/headers\"
		export CC=\"$G/cross-tools-x86/bin/i586-pc-haiku-gcc --sysroot=\$S/../.. -I\$X86DEV/headers\"
		export HDR=$P/hpkg_-haiku_devel.hpkg/contents/develop/headers
		export LIBS=\"-B\$S/develop/lib/x86/ -L\$S/develop/lib/x86 -L\$SYSDEVEL/develop/lib/x86 -L\$SYSLIBS/lib/x86 -L\$S/lib/x86 -lbe -ltracker -ltextencoding -llocalestub -lstdc++ -lgcc_s\"
		TOOLS=\$(ls -d $G/objects/linux/*/release/tools | head -1)
		RC=\$TOOLS/rc/rc; [ -x \$RC ] || RC=\$TOOLS/rc
		export RC XRES=\$TOOLS/xres LD_LIBRARY_PATH=$G/objects/linux/lib
		sh .build.sh; cd /; rm -rf \$W" \
		| tar xf - -C "$OUT"
	;;
esac
rm -f "$HERE/dist/.build.sh"
file "$OUT/ROca"
