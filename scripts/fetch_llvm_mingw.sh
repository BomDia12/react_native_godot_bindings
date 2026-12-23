#!/usr/bin/env bash
# Downloads the llvm-mingw toolchain that cross-compiles Windows x86_64 binaries on Linux into
# artifacts/llvm-mingw/, checks it against baseline.env's SHA-512, and prints its path.
set -euo pipefail

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(dirname "$SCRIPT_DIR")

# shellcheck source=../baseline.env
source "$REPO_ROOT/baseline.env"

TOOLCHAIN_DIR="$REPO_ROOT/artifacts/llvm-mingw"
NAME="llvm-mingw-$LLVM_MINGW_VERSION-ucrt-ubuntu-22.04-x86_64"
STAMP="$TOOLCHAIN_DIR/.sha512"

if [[ $(cat "$STAMP" 2>/dev/null) != "$LLVM_MINGW_SHA512" ]]; then
	ARCHIVE=$(mktemp)
	trap 'rm -f "$ARCHIVE"' EXIT
	curl -sSLf --user-agent "llvm-mingw-fetch" -o "$ARCHIVE" "https://github.com/mstorsjo/llvm-mingw/releases/download/$LLVM_MINGW_VERSION/$NAME.tar.xz"
	echo "$LLVM_MINGW_SHA512  $ARCHIVE" | sha512sum --check --status || {
		echo "$NAME.tar.xz does not match baseline.env's SHA-512" >&2
		exit 1
	}
	rm -rf "$TOOLCHAIN_DIR"
	mkdir -p "$TOOLCHAIN_DIR"
	tar -xJf "$ARCHIVE" -C "$TOOLCHAIN_DIR" --strip-components=1 \
		--exclude='*/aarch64-w64-mingw32' --exclude='*/armv7-w64-mingw32' --exclude='*/i686-w64-mingw32'
	echo "$LLVM_MINGW_SHA512" > "$STAMP"
fi

for license in LICENSE.TXT x86_64-w64-mingw32/share/mingw32/COPYING.{winpthreads,MinGW-w64-runtime}.txt; do
	if ! cmp -s "$TOOLCHAIN_DIR/$license" "$REPO_ROOT/extension/licenses/llvm-mingw/$(basename "$license")"; then
		echo "llvm-mingw's $(basename "$license") changed: copy it to extension/licenses/llvm-mingw/ and run scripts/third_party_notices.py." >&2
		exit 1
	fi
done

echo "$TOOLCHAIN_DIR"
