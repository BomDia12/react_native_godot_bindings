#!/usr/bin/env python3
"""Names, checks and prunes the files of a release. The release workflows run its commands:

    version --commit <sha>         the version to package a commit as and the URL its files will
                                   have: package.json's version until a tag on another commit has
                                   it, then a preview named after the commit
    collect <builds>               moves what each build uploaded, in a directory of its own, into
                                   the checkout, where scripts/package_addon.py reads it
    check <release> [--version v]  fails unless the directory holds every file of the version, for
                                   every target react_native.gdextension names, each with its
                                   notices and version
    rolling <release> <output> --commit <sha>
                                   writes the files as the rolling prerelease keeps them, with the
                                   commit in each name
    fetch <release> --tag <tag> --commit <sha>
                                   downloads the files that the commit's run on main packaged
    uploaded <release>             fails unless the assets on standard input, as gh release view
                                   --json assets prints them, hold every file of the directory
    expired                        names the assets on standard input of all but the latest builds
"""
import argparse
import hashlib
import io
import json
import re
import shutil
import subprocess
import sys
import tarfile
import zipfile
from pathlib import Path

import package_addon

REPO_ROOT = Path(__file__).resolve().parents[1]
DOWNLOADS = "https://github.com/BomDia12/react_native_godot_bindings/releases/download"
ROLLING_TAG = "baseline-linux-latest"
ARTIFACT = "release-files"
KEPT_BUILDS = 5
SUMS = "SHA512-SUMS.txt"
RELEASE_VERSION = re.compile(r"\d+\.\d+\.\d+")
# The names rolling writes. The prerelease also holds files that don't follow them, which stay.
ROLLING_FILE = re.compile(r"(?:react_native|react_native-sdk|godot-react-native|SHA512-SUMS)-\d+\.\d+\.\d+-(?:preview|candidate)\.g([0-9a-f]{12})(?:-\w+)?\.(?:zip|tgz|txt)")


def manifest_version() -> str:
    version = package_addon.package_version()
    if not RELEASE_VERSION.fullmatch(version):
        sys.exit(f"package.json's version is {version}, which isn't major.minor.patch.")
    return version


def tagged_commit(tag: str) -> str | None:
    listed = subprocess.run(["git", "ls-remote", "--tags", "origin", f"refs/tags/{tag}", f"refs/tags/{tag}^{{}}"], cwd=REPO_ROOT, check=True, capture_output=True, text=True).stdout
    # An annotated tag's last line is the commit it points at.
    return listed.splitlines()[-1].split("\t")[0] if listed else None


def packaged_version(commit: str) -> tuple[str, str]:
    version = manifest_version()
    if tagged_commit(f"v{version}") in (None, commit):
        return version, f"{DOWNLOADS}/v{version}"
    return f"{version}-preview.g{commit[:12]}", f"{DOWNLOADS}/{ROLLING_TAG}"


def collect(builds: Path) -> None:
    sources: dict[Path, Path] = {}
    for build in sorted(path for path in builds.iterdir() if path.is_dir()):
        for file in sorted(path for path in build.rglob("*") if path.is_file()):
            name = file.relative_to(build)
            if name not in sources:
                sources[name] = file
            elif file.read_bytes() != sources[name].read_bytes():
                sys.exit(f"{build.name} and {sources[name].relative_to(builds).parts[0]} built different versions of {name}.")
    if not sources:
        sys.exit(f"{builds} holds no builds.")
    for name, file in sources.items():
        (REPO_ROOT / name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(file, REPO_ROOT / name)


def named_lines(extension: str) -> dict[str, list[str]]:
    """The lines of react_native.gdextension that name files, by target."""
    targets: dict[str, list[str]] = {}
    for line in extension.splitlines():
        if match := package_addon.FILES_LINE.match(line):
            targets.setdefault(match.group(1), []).append(line)
    return targets


def read_archive(path: Path) -> dict[str, bytes | None]:
    """The archive's files, with the content of its text files."""
    texts = (".gdextension", ".json", *package_addon.NOTICES)
    if path.suffix == ".tgz":
        with tarfile.open(path) as archive:
            return {member.name: archive.extractfile(member).read() if member.name.endswith(texts) else None for member in archive if member.isfile()}
    with zipfile.ZipFile(path) as archive:
        return {name: archive.read(name) if name.endswith(texts) else None for name in archive.namelist()}


def missing_binaries(files: dict[str, bytes | None], root: str, binaries: list[str]) -> list[str]:
    return [binary for binary in binaries if not any(file == f"{root}/{binary}" or file.startswith(f"{root}/{binary}/") for file in files)]


def addon_problems(files: dict[str, bytes | None], version: str, build: str, extension: str, lines: list[str]) -> list[str]:
    problems = [f"lacks {binary}" for binary in missing_binaries(files, package_addon.ADDON, sorted({file for line in lines for file in package_addon.FILE.findall(line)}))]
    if files.get(f"{package_addon.ADDON}/react_native.gdextension") != package_addon.addon_extension(extension, version, build, lines).encode():
        problems.append(f"has a react_native.gdextension that isn't version {version}'s, of build {build}")
    return problems


def sdk_problems(files: dict[str, bytes | None], version: str, lines: list[str]) -> list[str]:
    binaries = [file for line in lines for file in package_addon.FILE.findall(line) if file.startswith("bin/libreact_native.")]
    problems = [f"lacks {binary}" for binary in missing_binaries(files, "react_native_sdk/extension", sorted(set(binaries)))]
    records = [json.loads(text) for file, text in files.items() if file.endswith("/react_native_abi.json")]
    if not records or any(record["version"] != version for record in records):
        problems.append(f"has ABI records that aren't version {version}'s")
    return problems


def package_problems(files: dict[str, bytes | None], version: str, sums: dict[str, str], targets: list[str]) -> list[str]:
    release = RELEASE_VERSION.fullmatch(version)
    url = f"{DOWNLOADS}/{f'v{version}' if release else ROLLING_TAG}"
    platform = json.loads(files.get("package/godot-platform.json") or "{}")
    archives = {target: f"react_native-{version}-{target}.zip" for target in targets}
    problems = []
    if json.loads(files.get("package/package.json") or "{}").get("version") != version or platform.get("version") != version:
        problems.append(f"isn't version {version}")
    if platform.get("addon") != {target: {"url": f"{url}/{name}", "sha512": sums.get(name)} for target, name in archives.items()}:
        problems.append(f"doesn't name this release's addon archives at {url}")
    if platform.get("package") != (None if release else f"{url}/godot-react-native-{version}.tgz"):
        problems.append("names the wrong package for projects to depend on")
    return problems


def package_platform(package: Path) -> dict:
    return json.loads(read_archive(package).get("package/godot-platform.json") or "{}")


def release_problems(release: Path, version: str) -> list[str]:
    extension = (REPO_ROOT / "extension/react_native.gdextension").read_text(encoding="utf-8")
    targets = named_lines(extension)
    everything, package = f"react_native-{version}.zip", f"godot-react-native-{version}.tgz"
    addons = {everything: [line for lines in targets.values() for line in lines]} | {f"react_native-{version}-{target}.zip": lines for target, lines in targets.items()}
    sdks = {f"react_native-sdk-{version}-{target}.zip": lines for target, lines in targets.items()}
    expected = {*addons, *sdks, package}
    held = {file.name for file in release.iterdir()}
    if held != expected | {SUMS}:
        lacking = [f"{release} lacks {name}" for name in sorted((expected | {SUMS}) - held)]
        return lacking + [f"{release} holds {name}, which version {version} doesn't have" for name in sorted(held - expected - {SUMS})]
    sums = {name: sha512 for sha512, name in (line.split("  ") for line in (release / SUMS).read_text(encoding="utf-8").splitlines())}
    problems = [] if sums == {name: sha512_of(release / name) for name in expected} else [f"{SUMS} doesn't hold the sums of the release's files"]
    build = package_platform(release / package).get("build")
    for name in sorted(expected):
        files = read_archive(release / name)
        root = package_addon.ADDON if name in addons else "react_native_sdk" if name in sdks else "package"
        found = [f"lacks this checkout's {notice}" for notice in package_addon.NOTICES if files.get(f"{root}/{notice}") != (REPO_ROOT / notice).read_bytes()]
        if name in addons:
            found += addon_problems(files, version, build, extension, addons[name])
        elif name in sdks:
            found += sdk_problems(files, version, sdks[name])
        else:
            found += package_problems(files, version, sums, list(targets))
        problems += [f"{name} {problem}" for problem in found]
    return problems


def check(release: Path, version: str) -> None:
    current = manifest_version()
    if version != current and not version.startswith(f"{current}-preview.g"):
        sys.exit(f"Version {version} isn't package.json's {current} or a preview of it.")
    if not release.is_dir():
        sys.exit(f"{release} doesn't exist.")
    if problems := release_problems(release, version):
        sys.exit("\n".join(problems))
    print(f"{release} holds version {version}.")


def sha512_of(file: Path) -> str:
    with file.open("rb") as content:
        return hashlib.file_digest(content, "sha512").hexdigest()


def write_rolling_package(source: Path, destination: Path, version: str, label: str) -> None:
    """Points a release candidate's package at the rolling prerelease, since its release has no files yet."""
    with tarfile.open(source) as package, tarfile.open(destination, "w:gz") as rolling:
        for member in package:
            content = package.extractfile(member).read() if member.isfile() else b""
            if member.name == "package/godot-platform.json":
                platform = json.loads(content)
                platform["package"] = f"{DOWNLOADS}/{ROLLING_TAG}/{destination.name}"
                for archive in platform["addon"].values():
                    archive["url"] = f"{DOWNLOADS}/{ROLLING_TAG}/{Path(archive['url']).name.replace(version, label)}"
                content = (json.dumps(platform, indent=2) + "\n").encode()
                member.size = len(content)
            rolling.addfile(member, io.BytesIO(content))


def write_rolling(release: Path, output: Path, commit: str) -> None:
    package = next(release.glob("godot-react-native-*.tgz"))
    version = package.name.removeprefix("godot-react-native-").removesuffix(".tgz")
    candidate = RELEASE_VERSION.fullmatch(version)
    label = f"{version}-candidate.g{commit[:12]}" if candidate else version
    if not ROLLING_FILE.fullmatch(package.name.replace(version, label)) or not label.endswith(commit[:12]) or package_platform(package).get("build") != commit[:12]:
        sys.exit(f"{package.name} isn't a build of {commit}.")
    output.mkdir(parents=True)
    for file in release.glob("*.zip"):
        (output / file.name.replace(version, label)).hardlink_to(file)
    if candidate:
        write_rolling_package(package, output / package.name.replace(version, label), version, label)
    else:
        (output / package.name).hardlink_to(package)
    sums = "".join(f"{sha512_of(file)}  {file.name}\n" for file in sorted(output.iterdir()))
    (output / f"SHA512-SUMS-{label}.txt").write_text(sums, encoding="utf-8")


def fetch(release: Path, tag: str, commit: str) -> None:
    version = manifest_version()
    if tag != f"v{version}":
        sys.exit(f"The tag is {tag}, but package.json's version is {version}.")
    listed = subprocess.run(["gh", "run", "list", "--workflow", "release.yml", "--branch", "main", "--event", "push", "--commit", commit, "--json", "databaseId,conclusion,url"], check=True, capture_output=True, text=True).stdout
    runs = json.loads(listed)
    if not runs:
        sys.exit(f"release.yml hasn't run on main for {commit}. Tag a commit that was pushed to main.")
    passed = [run for run in runs if run["conclusion"] == "success"]
    if not passed:
        sys.exit(f"The run that packaged {commit} hasn't passed: {runs[0]['url']}")
    if subprocess.run(["gh", "run", "download", str(passed[0]["databaseId"]), "--name", ARTIFACT, "--dir", str(release)]).returncode != 0:
        sys.exit(f"The files of {passed[0]['url']} are missing or have expired. Run all of its jobs again, then this workflow.")
    check(release, version)


def check_uploaded(release: Path, assets: list[dict]) -> None:
    digests = {asset["name"]: asset["digest"] for asset in assets}
    for file in sorted(release.iterdir()):
        with file.open("rb") as content:
            digest = "sha256:" + hashlib.file_digest(content, "sha256").hexdigest()
        if digests.get(file.name) != digest:
            sys.exit(f"The release {'holds another' if file.name in digests else 'lacks'} {file.name}.")


def expired(assets: list[dict]) -> list[str]:
    builds: dict[str, list[dict]] = {}
    for asset in assets:
        if match := ROLLING_FILE.fullmatch(asset["name"]):
            builds.setdefault(match.group(1), []).append(asset)
    oldest_first = sorted(builds.values(), key=lambda build: max(asset["createdAt"] for asset in build))
    return sorted(asset["name"] for build in oldest_first[:-KEPT_BUILDS] for asset in build)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest="command", required=True)
    for name, arguments in {
        "version": ["--commit"],
        "collect": ["builds"],
        "check": ["release", "--version"],
        "rolling": ["release", "output", "--commit"],
        "fetch": ["release", "--tag", "--commit"],
        "uploaded": ["release"],
        "expired": [],
    }.items():
        command = commands.add_parser(name)
        for argument in arguments:
            options = {"required": argument != "--version"} if argument.startswith("--") else {"type": Path}
            command.add_argument(argument, **options)
    arguments = parser.parse_args()
    if arguments.command == "version":
        print("version={}\nurl={}".format(*packaged_version(arguments.commit)))
    elif arguments.command == "collect":
        collect(arguments.builds)
    elif arguments.command == "check":
        check(arguments.release, arguments.version or manifest_version())
    elif arguments.command == "rolling":
        write_rolling(arguments.release, arguments.output, arguments.commit)
    elif arguments.command == "fetch":
        fetch(arguments.release, arguments.tag, arguments.commit)
    elif arguments.command == "uploaded":
        check_uploaded(arguments.release, json.load(sys.stdin)["assets"])
    else:
        print("".join(f"{name}\n" for name in expired(json.load(sys.stdin)["assets"])), end="")
    return 0


if __name__ == "__main__":
    sys.exit(main())
