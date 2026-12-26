#!/usr/bin/env python3
"""Packages the GDExtension libraries in extension/bin/ for a release, into artifacts/release/.

Writes react_native-<version>-<target>.zip for each target with libraries, react_native-<version>.zip
with every target, react_native-sdk-<version>-<target>.zip with what native libraries build against,
and their SHA-512 sums in SHA512-SUMS.txt. extension/react_native.gdextension names each target's
files; an archive holds, and its react_native.gdextension lists, the ones that are built.
"""
import argparse
import hashlib
import json
import re
import shutil
import subprocess
import sys
import tempfile
import zipfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[1]
ADDON = "addons/react_native"
NOTICES = ("LICENSE", "THIRD_PARTY_NOTICES.txt")
# A library or dependencies line: its feature tag starts with the target, and it names files in bin/.
FILES_LINE = re.compile(r'^(\w+)[.\w]*\s*=.*"bin/')
DEPENDENCIES_LINE = re.compile(r"^[.\w]+\s*=\s*\{")
FILE = re.compile(r'"(bin/[^"]+)"')


def package_version() -> str:
    return json.loads((REPO_ROOT / "packages/godot-react-native/package.json").read_text(encoding="utf-8"))["version"]


def checkout_build() -> str:
    """The commit that tells the builds of one version apart, as the npm package names it too."""
    return subprocess.run(["git", "rev-parse", "HEAD"], cwd=REPO_ROOT, check=True, capture_output=True, text=True).stdout[:12]


def built_lines(extension: str) -> dict[str, list[str]]:
    """The lines of react_native.gdextension whose files are built, by target."""
    targets: dict[str, list[str]] = {}
    for line in extension.splitlines():
        match = FILES_LINE.match(line)
        if match is None:
            continue
        target = match.group(1)
        missing = [file for file in FILE.findall(line) if not (REPO_ROOT / "extension" / file).exists()]
        if not missing:
            targets.setdefault(target, []).append(line)
        elif DEPENDENCIES_LINE.match(line) and target in targets:
            sys.exit(f"The {target} libraries depend on {', '.join(missing)}, which extension/ lacks.")
    return targets


def addon_extension(extension: str, version: str, build: str, lines: list[str]) -> str:
    kept = [line for line in extension.splitlines() if not FILES_LINE.match(line) or line in lines]
    return "\n".join(kept).replace("[configuration]\n", f'[configuration]\nversion = "{version}"\nbuild = "{build}"\n', 1) + "\n"


def write_files(archive: zipfile.ZipFile, source: Path, name: str) -> None:
    files = sorted(path for path in source.rglob("*") if path.is_file()) if source.is_dir() else [source]
    for file in files:
        archive.write(file, f"{name}/{file.relative_to(source).as_posix()}" if source.is_dir() else name)


def write_addon(path: Path, extension: str, version: str, build: str, lines: list[str]) -> None:
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as archive:
        archive.writestr(f"{ADDON}/react_native.gdextension", addon_extension(extension, version, build, lines))
        for file in sorted({file for line in lines for file in FILE.findall(line)}):
            write_files(archive, REPO_ROOT / "extension" / file, f"{ADDON}/{file}")
        for notice in NOTICES:
            archive.write(REPO_ROOT / notice, f"{ADDON}/{notice}")


def write_sdk(path: Path, version: str, target: str) -> None:
    with tempfile.TemporaryDirectory(dir=path.parent) as staging:
        sdk = Path(staging) / "react_native_sdk"
        subprocess.run([str(REPO_ROOT / "scripts/package_extension_sdk.sh"), str(sdk), target], check=True)
        # Libraries run codegen with the npm package that the archive ships beside.
        for record in sdk.glob("extension/build/abi.*/react_native_abi.json"):
            record.write_text(json.dumps(json.loads(record.read_text(encoding="utf-8")) | {"version": version}, indent=2) + "\n", encoding="utf-8")
        with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as archive:
            write_files(archive, sdk, sdk.name)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--version", default=package_version(), help="version to package, which defaults to the npm package's")
    version = parser.parse_args().version

    missing = [notice for notice in NOTICES if not (REPO_ROOT / notice).is_file()]
    if missing:
        sys.exit(f"The archives need {' and '.join(missing)}, which this checkout lacks.")
    extension = (REPO_ROOT / "extension/react_native.gdextension").read_text(encoding="utf-8")
    targets = built_lines(extension)
    if not targets:
        sys.exit("extension/bin has no libraries to package. Run scripts/build_extension.sh.")
    build = checkout_build()
    release = REPO_ROOT / "artifacts/release"
    shutil.rmtree(release, ignore_errors=True)
    release.mkdir(parents=True)
    with ThreadPoolExecutor() as pool:
        archives = [pool.submit(write_addon, release / f"react_native-{version}.zip", extension, version, build, [line for lines in targets.values() for line in lines])]
        for target, lines in targets.items():
            archives.append(pool.submit(write_addon, release / f"react_native-{version}-{target}.zip", extension, version, build, lines))
            archives.append(pool.submit(write_sdk, release / f"react_native-sdk-{version}-{target}.zip", version, target))
    for archive in archives:
        archive.result()
    sums = "".join(f"{hashlib.sha512(archive.read_bytes()).hexdigest()}  {archive.name}\n" for archive in sorted(release.glob("*.zip")))
    (release / "SHA512-SUMS.txt").write_text(sums, encoding="utf-8")
    print(sums, end="")
    return 0


if __name__ == "__main__":
    sys.exit(main())
