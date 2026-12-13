#!/bin/sh
# Build Mailhound against the Kanso sysroot. No system package installs.
# The Thunderbird tree and the object directory stay outside the git repo.
set -eu

ROOT=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
# The Kanso OS checkout that holds the kit headers.
KANSO_OS=${KANSO_OS:-$HOME/kanso-wt/main}
OBJ=${MAILHOUND_OBJ:-$HOME/kanso-wt/MAILHOUND-obj}
SRC=$OBJ/src/thunderbird-160.0
SYSROOT=$HOME/kanso-br/host/x86_64-buildroot-linux-gnu/sysroot
BR=$HOME/kanso-br/host
DEPS=$OBJ/deps
TARBALL=$OBJ/dl/thunderbird-160.0.source.tar.xz
SHA=0eee5fd3ad212b19d355498dc490d8c672f0dcd3697e242ed9b2fa9519efa4d3
URL=https://ftp.mozilla.org/pub/thunderbird/releases/160.0/source/thunderbird-160.0.source.tar.xz

mkdir -p "$OBJ/dl"
fetch() {
	curl -fL --retry 5 --retry-all-errors -C - -o "$TARBALL" "$URL"
}
if [ ! -f "$TARBALL" ]; then
	fetch
fi
got=$(sha256sum "$TARBALL" | awk '{print $1}')
if [ "$got" != "$SHA" ]; then
	echo "tarball sha256 is $got, resuming" >&2
	fetch
	got=$(sha256sum "$TARBALL" | awk '{print $1}')
	if [ "$got" != "$SHA" ]; then
		echo "resume did not match, fetching the whole tarball" >&2
		rm -f "$TARBALL"
		curl -fL --retry 5 --retry-all-errors -o "$TARBALL" "$URL"
		got=$(sha256sum "$TARBALL" | awk '{print $1}')
	fi
fi
if [ "$got" != "$SHA" ]; then
	echo "tarball sha256 is $got" >&2
	exit 1
fi

if [ ! -f "$SRC/configure.py" ]; then
	mkdir -p "$OBJ/src"
	tar -C "$OBJ/src" -xJf "$TARBALL"
fi

cd "$SRC"
# A second run must not re-apply the series. Re-unpack to take a new series.
if [ ! -f "$SRC/widget/haiku/nsWindow.cpp" ]; then
	for p in $(grep -v '^#' "$ROOT/patches/series"); do
		patch -p1 --forward --batch --fuzz=0 < "$ROOT/patches/$p" || {
			echo "patch failed: $p" >&2
			exit 1
		}
	done
fi

if [ ! -f "$SYSROOT/usr/lib/libfontconfig.so" ] || [ ! -f "$SYSROOT/usr/lib/libglib-2.0.so" ]; then
	echo "sysroot is missing fontconfig or glib; the Iceweasel build installs them" >&2
	exit 1
fi

# Host gawk. Mach's configure scripts call it; the host only has mawk.
# The Buildroot host gawk is enough. Build one into deps only if it is absent.
GAWK_SHA=f8c3486509de705192138b00ef2c00bbbdd0e84c30d5c07d23fc73a9dc4cc9cc
if [ -x "$HOME/kanso-br/host/bin/gawk" ]; then
	mkdir -p "$DEPS/bin"
	ln -sfn "$HOME/kanso-br/host/bin/gawk" "$DEPS/bin/gawk"
fi
if [ ! -x "$DEPS/bin/gawk" ]; then
	gawk_tar=$OBJ/dl/gawk-5.3.2.tar.xz
	if [ ! -f "$gawk_tar" ]; then
		curl -fL --retry 3 -o "$gawk_tar" https://ftp.gnu.org/gnu/gawk/gawk-5.3.2.tar.xz
	fi
	got=$(sha256sum "$gawk_tar" | awk '{print $1}')
	if [ "$got" != "$GAWK_SHA" ]; then
		echo "gawk sha256 is $got" >&2
		exit 1
	fi
	rm -rf "$OBJ/dep-src/gawk-5.3.2"
	mkdir -p "$OBJ/dep-src"
	tar -C "$OBJ/dep-src" -xJf "$gawk_tar"
	(
		cd "$OBJ/dep-src/gawk-5.3.2"
		./configure --prefix="$DEPS" --disable-nls
		make -j4
		make install
	)
fi

mkdir -p "$DEPS/lib"
for so in \
	"$SYSROOT/usr/lib"/libfontconfig.so* \
	"$SYSROOT/usr/lib64"/libffi.so* \
	"$SYSROOT/usr/lib"/libpcre2-8.so* \
	"$SYSROOT/usr/lib"/libglib-2.0.so* \
	"$SYSROOT/usr/lib"/libgobject-2.0.so* \
	"$SYSROOT/usr/lib"/libgmodule-2.0.so* \
	"$SYSROOT/usr/lib"/libgio-2.0.so*
do
	[ -e "$so" ] || continue
	cp -a "$so" "$DEPS/lib/"
done

export PATH="$DEPS/bin:$HOME/.cargo/bin:/usr/bin:$PATH"
export MOZCONFIG=$SRC/mozconfig
export MOZ_OBJDIR=$OBJ/obj
cp "$ROOT/mozconfig" "$MOZCONFIG"
cat >> "$MOZCONFIG" << EOF
mk_add_options MOZ_OBJDIR=$MOZ_OBJDIR
ac_add_options --with-sysroot=$SYSROOT
EOF

if [ -z "${CC:-}" ]; then
	clang=$(find "$HOME/.mozbuild/clang/bin" -name clang -print -quit)
	if [ -z "$clang" ]; then
		echo "no clang in ~/.mozbuild" >&2
		exit 1
	fi
	triple=x86_64-buildroot-linux-gnu
	export CC="$clang --target=$triple --gcc-toolchain=$BR --sysroot=$SYSROOT"
	export CXX="${clang}++ --target=$triple --gcc-toolchain=$BR --sysroot=$SYSROOT"
fi

export CFLAGS="-march=x86-64 -mtune=generic"
export CXXFLAGS="-march=x86-64 -mtune=generic"
export LDFLAGS="--sysroot=$SYSROOT -L$SYSROOT/usr/lib -L$SYSROOT/usr/lib64 -L$HOME/kanso-br/target/usr/lib -L$DEPS/lib"
export PKG_CONFIG=$BR/bin/pkg-config
export PKG_CONFIG_SYSROOT_DIR=$SYSROOT
export PKG_CONFIG_LIBDIR=$DEPS/lib/pkgconfig:$SYSROOT/usr/lib/pkgconfig
export RUSTFLAGS="-C target-cpu=x86-64 -C linker=$BR/bin/x86_64-buildroot-linux-gnu-gcc"
export CARGO_BUILD_TARGET=x86_64-unknown-linux-gnu
export BINDGEN_EXTRA_CLANG_ARGS="--target=x86_64-buildroot-linux-gnu --gcc-toolchain=$BR --sysroot=$SYSROOT -I$KANSO_OS/src/kanso/libs/include/flat -I$KANSO_OS/src/kanso/libs/include/kanso"

cat >> "$MOZCONFIG" << EOF
export CXXFLAGS="\$CXXFLAGS -I$KANSO_OS/src/kanso/libs/include/flat -I$KANSO_OS/src/kanso/libs/include/kanso"
export CFLAGS="\$CFLAGS"
EOF

cd "$SRC"
if [ "${MAILHOUND_PHASE:-build}" = configure ]; then
	./mach configure
	exit $?
fi
./mach build
exit $?
