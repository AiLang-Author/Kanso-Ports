#!/bin/bash
# Stage the Haiku NAMp bundle and write an unsigned .kpac.
# Signing is a separate kpac sign, and this script does not publish.
set -euo pipefail

ROOT="${NAMP_BUILD:-/home/bob/kanso-wt/main/build/ports/namp-host}"
BUNDLE="$ROOT/VST3/Release/NAMp-rations.vst3"
SO="$BUNDLE/Contents/x86_64-haiku/NAMp-rations.so"
STAGE="${NAMP_STAGE:-/tmp/namp-kpac-stage}"
OUT="${NAMP_KPAC_OUT:-/home/bob/kanso-wt/main/build/kpac/namp-1.0.0-x86_64.kpac}"
KPAC="${KPAC:-/usr/local/bin/kpac}"
PATCHELF="${PATCHELF:-$(command -v patchelf || true)}"
if [[ -z "$PATCHELF" && -x /home/bob/kanso-br/host/bin/patchelf ]]; then
	PATCHELF=/home/bob/kanso-br/host/bin/patchelf
fi
META="$STAGE.kpacmeta"
PRIV="$STAGE/usr/lib/kanso/namp"

if [[ ! -f "$SO" ]]; then
	echo "missing $SO" >&2
	exit 1
fi
if [[ -z "$PATCHELF" || ! -x "$PATCHELF" ]]; then
	echo "patchelf not found" >&2
	exit 1
fi

rm -rf "$STAGE"
mkdir -p "$STAGE/usr/lib/kanso/add-ons/media/VST3" "$PRIV"
cp -a "$BUNDLE" "$STAGE/usr/lib/kanso/add-ons/media/VST3/NAMp-rations.vst3"
INSTALLED_SO="$STAGE/usr/lib/kanso/add-ons/media/VST3/NAMp-rations.vst3/Contents/x86_64-haiku/NAMp-rations.so"
chmod 755 "$INSTALLED_SO"

skip() {
	case "$1" in
		libc.so.6|libm.so.6|libmvec.so.1|libdl.so.2|libpthread.so.0|librt.so.1|libbe.so|libkanso.so)
			return 0 ;;
		ld-linux-*)
			return 0 ;;
	esac
	return 1
}

find_soname() {
	# ldconfig lists x32 before x86-64. The first match is the wrong ABI.
	ldconfig -p | awk -v s="$1" '$1 == s && $0 ~ /x86-64/ { print $NF; exit }'
}

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
queue="$work/q"
seen="$work/seen"
touch "$queue" "$seen"
echo "$INSTALLED_SO" >> "$queue"

while [[ -s "$queue" ]]; do
	bin=$(head -n 1 "$queue")
	tail -n +2 "$queue" > "$queue.next"
	mv "$queue.next" "$queue"
	readelf -d "$bin" | awk '/NEEDED/ { gsub(/[\[\]]/, "", $5); print $5 }' > "$work/need"
	while IFS= read -r soname; do
		[[ -z "$soname" ]] && continue
		if grep -qxF "$soname" "$seen"; then
			continue
		fi
		echo "$soname" >> "$seen"
		if skip "$soname"; then
			continue
		fi
		src=$(find_soname "$soname")
		if [[ -z "$src" || ! -e "$src" ]]; then
			echo "cannot find $soname" >&2
			exit 1
		fi
		real=$(readlink -f "$src")
		cp -a "$real" "$PRIV/$soname"
		chmod 755 "$PRIV/$soname"
		class=$(readelf -h "$PRIV/$soname" | awk '/Class:/ { print $2; exit }')
		if [[ "$class" != ELF64 ]]; then
			echo "$soname from $real is $class, want ELF64" >&2
			exit 1
		fi
		"$PATCHELF" --set-rpath '$ORIGIN' "$PRIV/$soname"
		echo "$PRIV/$soname" >> "$queue"
	done < "$work/need"
done

"$PATCHELF" --set-rpath '$ORIGIN/../../../../../../namp' "$INSTALLED_SO"

cat > "$META" <<'EOF'
name namp
version 1.0.0
architecture x86_64
summary Neural amp pedalboard for Kasen
provides namp = 1.0.0
requires kanso_base >= 2026.4
net no
EOF

"$KPAC" create --stage "$STAGE" --meta "$META" --output "$OUT"
"$KPAC" info "$OUT"
echo "unsigned $OUT"
