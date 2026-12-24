#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(dirname "$SCRIPT_DIR")

# shellcheck source=../baseline.env
source "$REPO_ROOT/baseline.env"

HERMES_DIR="$REPO_ROOT/extension/react_native_bindings/engines/hermes"
GODOT_CPP_DIR="$REPO_ROOT/extension/godot-cpp"
THIRDPARTY_DIR="$REPO_ROOT/extension/react_native_bindings/thirdparty"

# An empty repository has no files to report as modified, so a fresh checkout
# passes the check below and fetches only the pinned commit.
if [[ ! -e "$GODOT_CPP_DIR" ]]; then
	git init -q "$GODOT_CPP_DIR"
	git -C "$GODOT_CPP_DIR" remote add origin https://github.com/godotengine/godot-cpp.git
elif [[ ! -e "$GODOT_CPP_DIR/.git" ]]; then
	echo "godot-cpp path exists but is not a Git checkout: $GODOT_CPP_DIR" >&2
	exit 1
fi
if [[ $(git -C "$GODOT_CPP_DIR" rev-parse HEAD 2>/dev/null || true) != "$GODOT_CPP_COMMIT" ]]; then
	if [[ -n $(git -C "$GODOT_CPP_DIR" status --porcelain) ]]; then
		echo "godot-cpp checkout has local modifications; refusing to change revisions: $GODOT_CPP_DIR" >&2
		exit 1
	fi
	git -C "$GODOT_CPP_DIR" fetch --depth 1 origin "$GODOT_CPP_COMMIT"
	git -C "$GODOT_CPP_DIR" checkout --detach "$GODOT_CPP_COMMIT"
fi
if ! git -C "$GODOT_CPP_DIR" diff --quiet HEAD; then
	echo "godot-cpp checkout has local modifications; the extension builds against the unmodified pinned commit: $GODOT_CPP_DIR" >&2
	exit 1
fi

git -C "$REPO_ROOT" submodule update --init --recursive extension/react_native_bindings/engines/hermes
git -C "$REPO_ROOT" submodule update --init --depth 1 \
	"$THIRDPARTY_DIR/react-native" "$THIRDPARTY_DIR/folly" "$THIRDPARTY_DIR/glog" \
	"$THIRDPARTY_DIR/fmt" "$THIRDPARTY_DIR/double-conversion" "$THIRDPARTY_DIR/fast_float" "$THIRDPARTY_DIR/nlohmann_json"

for entry in "react-native:$REACT_NATIVE_COMMIT" "folly:$FOLLY_COMMIT" "glog:$GLOG_COMMIT" "fmt:$FMT_COMMIT" \
	"double-conversion:$DOUBLE_CONVERSION_COMMIT" "fast_float:$FAST_FLOAT_COMMIT" "nlohmann_json:$NLOHMANN_JSON_COMMIT"; do
	if [[ $(git -C "$THIRDPARTY_DIR/${entry%%:*}" rev-parse HEAD) != "${entry#*:}" ]]; then
		echo "Submodule ${entry%%:*} does not match baseline.env" >&2
		exit 1
	fi
done

BOOST_DIR="$THIRDPARTY_DIR/boost"
if [[ ! -f "$BOOST_DIR/boost/version.hpp" || ! -f "$BOOST_DIR/LICENSE_1_0.txt" ]]; then
	BOOST_ARCHIVE=$(mktemp)
	trap 'rm -f "$BOOST_ARCHIVE"' EXIT
	curl -sSLf -o "$BOOST_ARCHIVE" "https://archives.boost.io/release/${BOOST_VERSION//_/.}/source/boost_$BOOST_VERSION.tar.gz"
	echo "$BOOST_SHA256  $BOOST_ARCHIVE" | sha256sum --check --status || {
		echo "Boost archive does not match BOOST_SHA256" >&2
		exit 1
	}
	mkdir -p "$BOOST_DIR"
	tar -xzf "$BOOST_ARCHIVE" -C "$BOOST_DIR" --strip-components=1 "boost_$BOOST_VERSION/boost" "boost_$BOOST_VERSION/LICENSE_1_0.txt"
fi

ICU_DIR="$THIRDPARTY_DIR/icu"
if [[ $(sed -n 's/^#define U_ICU_VERSION "\(.*\)"$/\1/p' "$ICU_DIR/source/common/unicode/uvernum.h" 2>/dev/null) != "$ICU_VERSION" ]]; then
	ICU_ARCHIVE=$(mktemp)
	trap 'rm -f "${BOOST_ARCHIVE:-}" "$ICU_ARCHIVE"' EXIT
	curl -sSLf -o "$ICU_ARCHIVE" "https://github.com/unicode-org/icu/releases/download/release-$ICU_VERSION/icu4c-$ICU_VERSION-sources.tgz"
	echo "$ICU_SHA256  $ICU_ARCHIVE" | sha256sum --check --status || {
		echo "ICU archive does not match ICU_SHA256" >&2
		exit 1
	}
	rm -rf "$ICU_DIR"
	mkdir -p "$ICU_DIR"
	tar -xzf "$ICU_ARCHIVE" -C "$ICU_DIR" --strip-components=1
fi

if [[ $(git -C "$HERMES_DIR" rev-parse HEAD) != "$HERMES_COMMIT" ]]; then
	echo "Hermes submodule does not match HERMES_COMMIT" >&2
	exit 1
fi

printf 'godot-cpp: %s\nHermes: %s\nNext: scripts/build_hermes.sh && scripts/build_extension.sh editor && scripts/run_baseline.sh\n' \
	"$GODOT_CPP_DIR" "$HERMES_DIR"
