#!/usr/bin/env bash
# Packs godot-react-native into artifacts/release/, beside the addon archives that
# scripts/package_addon.py wrote for the same version. Its godot-platform.json names the
# official Godot release, pinned in baseline.env, and the addon archives, which the CLI
# downloads from the release URL.
# Usage: scripts/package_npm.sh [version] [release url]
set -euo pipefail

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(dirname "$SCRIPT_DIR")
RELEASE_DIR="$REPO_ROOT/artifacts/release"
PACKAGE="$REPO_ROOT/packages/godot-react-native"
BUILD=$(git -C "$REPO_ROOT" rev-parse HEAD | cut -c 1-12)
VERSION=${1:-$(node -p "require('$PACKAGE/package.json').version")}
RELEASE_URL=${2:-https://github.com/BomDia12/react_native_godot_bindings/releases/download/v$VERSION}

STAGING=$(mktemp -d)
trap 'rm -rf -- "$STAGING"' EXIT
tar -xzf "$(npm pack "$PACKAGE" --pack-destination "$STAGING" --silent | sed "s|^|$STAGING/|")" -C "$STAGING"
cp "$REPO_ROOT/LICENSE" "$REPO_ROOT/THIRD_PARTY_NOTICES.txt" "$STAGING/package/"
set -a
# shellcheck source=../baseline.env
source "$REPO_ROOT/baseline.env"
set +a
node - "$STAGING/package" "$RELEASE_DIR" "$VERSION" "$BUILD" "$RELEASE_URL" <<'NODE'
const fs = require('fs');
const path = require('path');
const [packageDir, releaseDir, version, build, releaseUrl] = process.argv.slice(2);
const env = process.env;

const addon = {};
for (const line of fs.readFileSync(path.join(releaseDir, 'SHA512-SUMS.txt'), 'utf8').trim().split('\n')) {
  const [sha512, name] = line.split('  ');
  const prefix = `react_native-${version}-`;
  if (name.startsWith(prefix)) {
    addon[name.slice(prefix.length, -'.zip'.length)] = {url: `${releaseUrl}/${name}`, sha512};
  }
}
if (Object.keys(addon).length === 0) {
  throw new Error(`${releaseDir} has no addon archives of version ${version}. Run scripts/package_addon.py --version ${version} first.`);
}

const manifestPath = path.join(packageDir, 'package.json');
const manifest = JSON.parse(fs.readFileSync(manifestPath, 'utf8'));
// npm serves the version package.json names. Other versions are previews, which only the release URL serves.
const preview = version !== manifest.version;
// The scripts need the repository's sources and tools, and npm 10 runs "prepare" even with --ignore-scripts.
fs.writeFileSync(manifestPath, JSON.stringify({...manifest, version, scripts: undefined}, null, 2) + '\n');

const godot = (file, sha512) => ({url: `https://github.com/godotengine/godot/releases/download/${env.GODOT_RELEASE_VERSION}-stable/Godot_v${env.GODOT_RELEASE_VERSION}-stable_${file}`, sha512});
const platform = {
  version,
  // As in the addon, whose C++ this JavaScript was built with.
  build,
  ...(preview ? {package: `${releaseUrl}/godot-react-native-${version}.tgz`} : {}),
  godot: env.GODOT_RELEASE_VERSION,
  editors: {
    'linux-x86_64': godot('linux.x86_64.zip', env.GODOT_RELEASE_EDITOR_SHA512),
    'win32-x86_64': godot('win64.exe.zip', env.GODOT_RELEASE_WINDOWS_EDITOR_SHA512),
    'darwin-x86_64': godot('macos.x86_64.zip', env.GODOT_RELEASE_MACOS_X86_64_EDITOR_SHA512),
    'darwin-arm64': godot('macos.arm64.zip', env.GODOT_RELEASE_MACOS_ARM64_EDITOR_SHA512),
  },
  templates: godot('export_templates.tpz', env.GODOT_RELEASE_TEMPLATES_SHA512),
  addon,
};
fs.writeFileSync(path.join(packageDir, 'godot-platform.json'), JSON.stringify(platform, null, 2) + '\n');
NODE
npm pack "$STAGING/package" --pack-destination "$RELEASE_DIR" --silent > /dev/null
TARBALL="$RELEASE_DIR/godot-react-native-$VERSION.tgz"
FILES=$(tar -tzf "$TARBALL")
for notice in LICENSE THIRD_PARTY_NOTICES.txt; do
	if ! grep -qx "package/$notice" <<< "$FILES"; then
		echo "$(basename "$TARBALL") is missing $notice." >&2
		exit 1
	fi
done
(cd "$RELEASE_DIR" && sha512sum -- *.zip *.tgz > SHA512-SUMS.txt)
echo "Created $TARBALL"
