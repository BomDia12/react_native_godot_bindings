import contextlib
import io
import json
import subprocess
import sys
import tarfile
import tempfile
import unittest
import zipfile
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

import package_addon
import release_files

COMMIT = "0123456789abcdef0123456789abcdef01234567"
OTHER_COMMIT = "f" * 40
EXTENSION = """[configuration]
entry_symbol = "react_native_library_init"

[libraries]
linux.editor.x86_64 = "bin/libreact_native.linux.editor.x86_64.so"
ios.debug = "bin/libreact_native.ios.template_debug.xcframework"
windows.editor.x86_64 = "bin/libreact_native.windows.editor.x86_64.dll"

[dependencies]
windows.editor.x86_64 = {"bin/libc++.dll": ""}
"""
BINARIES = {
    "linux": ["libreact_native.linux.editor.x86_64.so"],
    "ios": ["libreact_native.ios.template_debug.xcframework/ios-arm64/libreact_native"],
    "windows": ["libreact_native.windows.editor.x86_64.dll", "libc++.dll"],
}


def write_zip(path: Path, files: dict[str, str]) -> None:
    with zipfile.ZipFile(path, "w") as archive:
        for name, content in files.items():
            archive.writestr(name, content)


def write_tgz(path: Path, files: dict[str, str]) -> None:
    with tarfile.open(path, "w:gz") as archive:
        for name, content in files.items():
            member = tarfile.TarInfo(name)
            member.size = len(content.encode())
            archive.addfile(member, io.BytesIO(content.encode()))


class ReleaseFilesTests(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        self.release = self.root / "release"
        self.write("packages/godot-react-native/package.json", json.dumps({"version": "0.2.0"}))
        self.write("extension/react_native.gdextension", EXTENSION)
        self.write("LICENSE", "MIT")
        self.write("THIRD_PARTY_NOTICES.txt", "notices")
        for module in (package_addon, release_files):
            patch = mock.patch.object(module, "REPO_ROOT", self.root)
            patch.start()
            self.addCleanup(patch.stop)

    def write(self, file: str, text: str) -> None:
        (self.root / file).parent.mkdir(parents=True, exist_ok=True)
        (self.root / file).write_text(text, encoding="utf-8")

    def tag(self, commit: str | None) -> None:
        patch = mock.patch.object(release_files, "tagged_commit", return_value=commit)
        patch.start()
        self.addCleanup(patch.stop)

    def write_sums(self) -> dict[str, str]:
        sums = {file.name: release_files.sha512_of(file) for file in sorted(self.release.iterdir()) if file.name != "SHA512-SUMS.txt"}
        (self.release / "SHA512-SUMS.txt").write_text("".join(f"{sha512}  {name}\n" for name, sha512 in sums.items()), encoding="utf-8")
        return sums

    def write_package(self, version: str, url: str, **platform) -> None:
        sums = self.write_sums()
        addon = {target: {"url": f"{url}/react_native-{version}-{target}.zip", "sha512": sums[f"react_native-{version}-{target}.zip"]} for target in BINARIES}
        notices = {"package/LICENSE": "MIT", "package/THIRD_PARTY_NOTICES.txt": "notices"}
        manifest = {"package/package.json": json.dumps({"version": version}), "package/godot-platform.json": json.dumps({"version": version, "build": COMMIT[:12], "addon": addon} | platform)}
        write_tgz(self.release / f"godot-react-native-{version}.tgz", manifest | notices)
        self.write_sums()

    def write_release(self, version: str = "0.2.0") -> None:
        self.release.mkdir()
        lines = release_files.named_lines(EXTENSION)
        for target, binaries in BINARIES.items():
            self.write_addon(f"react_native-{version}-{target}.zip", version, lines[target], binaries)
            sdk = {f"react_native_sdk/extension/bin/{binary}": "" for binary in binaries if binary != "libc++.dll"}
            record = {f"react_native_sdk/extension/build/abi.{target}.editor/react_native_abi.json": json.dumps({"version": version})}
            write_zip(self.release / f"react_native-sdk-{version}-{target}.zip", sdk | record | {"react_native_sdk/LICENSE": "MIT", "react_native_sdk/THIRD_PARTY_NOTICES.txt": "notices"})
        self.write_addon(f"react_native-{version}.zip", version, sum(lines.values(), []), sum(BINARIES.values(), []))
        if version == "0.2.0":
            self.write_package(version, f"{release_files.DOWNLOADS}/v0.2.0")
        else:
            url = f"{release_files.DOWNLOADS}/{release_files.ROLLING_TAG}"
            self.write_package(version, url, package=f"{url}/godot-react-native-{version}.tgz")

    def write_addon(self, name: str, version: str, lines: list[str], binaries: list[str], build: str = COMMIT[:12]) -> None:
        files = {"react_native.gdextension": package_addon.addon_extension(EXTENSION, version, build, lines), "LICENSE": "MIT", "THIRD_PARTY_NOTICES.txt": "notices"}
        write_zip(self.release / name, {f"addons/react_native/{file}": content for file, content in (files | {f"bin/{binary}": "" for binary in binaries}).items()})

    def remove(self, archive: str, file: str) -> None:
        path = self.release / archive
        if path.suffix == ".tgz":
            with tarfile.open(path) as package:
                files = {member.name: package.extractfile(member).read().decode() for member in package}
        else:
            with zipfile.ZipFile(path) as package:
                files = {name: package.read(name).decode() for name in package.namelist()}
        files.pop(file)
        (write_tgz if path.suffix == ".tgz" else write_zip)(path, files)

    def assert_refused(self, message: str) -> None:
        with self.assertRaises(SystemExit) as refusal:
            release_files.check(self.release, "0.2.0")
        self.assertIn(message, str(refusal.exception))

    def check(self, version: str) -> None:
        with contextlib.redirect_stdout(io.StringIO()):
            release_files.check(self.release, version)

    def test_a_version_is_packaged_until_another_commit_has_its_tag(self):
        for tagged in (None, COMMIT):
            with mock.patch.object(release_files, "tagged_commit", return_value=tagged):
                self.assertEqual(release_files.packaged_version(COMMIT), ("0.2.0", f"{release_files.DOWNLOADS}/v0.2.0"))
        self.tag(OTHER_COMMIT)
        self.assertEqual(release_files.packaged_version(COMMIT), ("0.2.0-preview.g0123456789ab", f"{release_files.DOWNLOADS}/baseline-linux-latest"))

    def test_a_tag_names_the_commit_it_points_at(self):
        def git(*arguments: str) -> str:
            identity = ["-c", "user.name=test", "-c", "user.email=test@example.com", "-c", "commit.gpgsign=false", "-c", "tag.gpgsign=false"]
            return subprocess.run(["git", *identity, *arguments], cwd=self.root, check=True, capture_output=True, text=True).stdout.strip()

        git("init", "--quiet")
        git("remote", "add", "origin", str(self.root))
        git("commit", "--quiet", "--allow-empty", "--message", "test")
        self.assertIsNone(release_files.tagged_commit("v0.2.0"))
        git("tag", "v0.2.0")
        git("tag", "--annotate", "v0.3.0", "--message", "test")
        self.assertEqual(release_files.tagged_commit("v0.2.0"), git("rev-parse", "HEAD"))
        self.assertEqual(release_files.tagged_commit("v0.3.0"), git("rev-parse", "HEAD"))

    def test_collect_refuses_builds_that_disagree(self):
        self.write("builds/extension-linux/extension/bin/linux.so", "linux")
        self.write("builds/extension-linux/extension/godot-cpp/gen/include/shared.h", "shared")
        self.write("builds/extension-windows/extension/godot-cpp/gen/include/shared.h", "shared")
        release_files.collect(self.root / "builds")
        self.assertEqual((self.root / "extension/bin/linux.so").read_text(), "linux")
        self.assertEqual((self.root / "extension/godot-cpp/gen/include/shared.h").read_text(), "shared")
        self.write("builds/extension-windows/extension/godot-cpp/gen/include/shared.h", "other")
        with self.assertRaisesRegex(SystemExit, "extension-windows and extension-linux built different versions of extension/godot-cpp/gen/include/shared.h"):
            release_files.collect(self.root / "builds")

    def test_check_accepts_complete_releases_and_previews(self):
        self.write_release()
        self.check("0.2.0")
        self.release = self.root / "preview"
        self.write_release("0.2.0-preview.g0123456789ab")
        self.check("0.2.0-preview.g0123456789ab")

    def test_check_refuses_another_version(self):
        self.write_release()
        with self.assertRaisesRegex(SystemExit, "Version 0.3.0 isn't package.json's 0.2.0"):
            release_files.check(self.release, "0.3.0")
        self.write("packages/godot-react-native/package.json", json.dumps({"version": "0.3.0"}))
        with self.assertRaisesRegex(SystemExit, "Version 0.2.0 isn't package.json's 0.3.0"):
            release_files.check(self.release, "0.2.0")

    def test_check_refuses_missing_and_foreign_files(self):
        self.write_release()
        (self.release / "react_native-0.2.0-windows.zip").rename(self.release / "react_native-0.1.0-windows.zip")
        self.assert_refused("lacks react_native-0.2.0-windows.zip")
        self.assert_refused("holds react_native-0.1.0-windows.zip, which version 0.2.0 doesn't have")

    def test_check_refuses_archives_without_their_notices(self):
        for archive, root in (("react_native-0.2.0.zip", "addons/react_native"), ("react_native-sdk-0.2.0-ios.zip", "react_native_sdk"), ("godot-react-native-0.2.0.tgz", "package")):
            for notice in package_addon.NOTICES:
                with self.subTest(archive=archive, notice=notice):
                    self.release = self.root / f"{archive}-{notice}"
                    self.write_release()
                    self.remove(archive, f"{root}/{notice}")
                    self.assert_refused(f"{archive} lacks this checkout's {notice}")

    def test_check_refuses_an_archive_without_a_library(self):
        for archive, file, missing in (
            ("react_native-0.2.0-windows.zip", "addons/react_native/bin/libc++.dll", "bin/libc++.dll"),
            ("react_native-0.2.0-ios.zip", f"addons/react_native/bin/{BINARIES['ios'][0]}", "bin/libreact_native.ios.template_debug.xcframework"),
            ("react_native-sdk-0.2.0-linux.zip", f"react_native_sdk/extension/bin/{BINARIES['linux'][0]}", f"bin/{BINARIES['linux'][0]}"),
        ):
            with self.subTest(archive=archive):
                self.release = self.root / archive
                self.write_release()
                self.remove(archive, file)
                self.assert_refused(f"{archive} lacks {missing}")

    def test_check_refuses_files_whose_content_is_another_version(self):
        self.write_release()
        self.write_addon("react_native-0.2.0-linux.zip", "0.1.0", release_files.named_lines(EXTENSION)["linux"], BINARIES["linux"])
        self.write_package("0.2.0", f"{release_files.DOWNLOADS}/v0.1.0")
        self.assert_refused("react_native-0.2.0-linux.zip has a react_native.gdextension that isn't version 0.2.0's")
        self.assert_refused("godot-react-native-0.2.0.tgz doesn't name this release's addon archives")

    def test_check_refuses_an_addon_of_another_build(self):
        self.write_release()
        self.write_addon("react_native-0.2.0-linux.zip", "0.2.0", release_files.named_lines(EXTENSION)["linux"], BINARIES["linux"], OTHER_COMMIT[:12])
        self.write_package("0.2.0", f"{release_files.DOWNLOADS}/v0.2.0")
        self.assert_refused("react_native-0.2.0-linux.zip has a react_native.gdextension that isn't version 0.2.0's, of build 0123456789ab")

    def test_check_refuses_files_that_changed_after_packaging(self):
        self.write_release()
        with (self.release / "react_native-0.2.0-linux.zip").open("ab") as archive:
            archive.write(b"changed")
        self.assert_refused("SHA512-SUMS.txt doesn't hold the sums")

    def test_a_candidates_rolling_files_name_the_commit_and_the_prerelease(self):
        self.write_release()
        rolling = self.root / "rolling"
        with self.assertRaisesRegex(SystemExit, "isn't a build of"):
            release_files.write_rolling(self.release, rolling, OTHER_COMMIT)
        release_files.write_rolling(self.release, rolling, COMMIT)
        names = {file.name for file in rolling.iterdir()}
        self.assertEqual(len(names), 2 * len(BINARIES) + 3)
        self.assertTrue(all(release_files.ROLLING_FILE.fullmatch(name) for name in names), names)
        package = release_files.read_archive(rolling / "godot-react-native-0.2.0-candidate.g0123456789ab.tgz")
        platform = json.loads(package["package/godot-platform.json"])
        url = f"{release_files.DOWNLOADS}/baseline-linux-latest"
        self.assertEqual(platform["package"], f"{url}/godot-react-native-0.2.0-candidate.g0123456789ab.tgz")
        for target, archive in platform["addon"].items():
            name = f"react_native-0.2.0-candidate.g0123456789ab-{target}.zip"
            self.assertEqual(archive, {"url": f"{url}/{name}", "sha512": release_files.sha512_of(rolling / name)})

    def test_a_previews_rolling_files_are_the_packaged_ones(self):
        self.write_release("0.2.0-preview.g0123456789ab")
        rolling = self.root / "rolling"
        with self.assertRaisesRegex(SystemExit, "isn't a build of"):
            release_files.write_rolling(self.release, rolling, OTHER_COMMIT)
        release_files.write_rolling(self.release, rolling, COMMIT)
        for file in rolling.glob("*[!t]"):
            self.assertEqual(file.read_bytes(), (self.release / file.name).read_bytes())

    def test_only_builds_before_the_last_five_expire(self):
        def assets(build: int) -> list[dict]:
            names = (f"react_native-0.2.0-preview.g{build:012x}-linux.zip", f"react_native-0.2.0-candidate.g{build:012x}.zip", f"godot-react-native-0.2.0-preview.g{build:012x}.tgz", f"SHA512-SUMS-0.2.0-preview.g{build:012x}.txt")
            return [{"name": name, "createdAt": f"2026-12-{build + 1:02}T00:00:00Z"} for name in names]

        others = [{"name": name, "createdAt": "2026-01-01T00:00:00Z"} for name in ("godot-react-native.tgz", "react-native-godot.tgz", "react-native-godot-linux-x86_64-08ef2fa52906.zip", "godot-react-native-linux-x86_64-08ef2fa52906.zip", "react-native-godot-templates-1686a8efbb40.tpz")]
        builds = [asset for build in (6, 0, 3, 1, 5, 2, 4) for asset in assets(build)]
        self.assertEqual(release_files.expired(others + builds), sorted(asset["name"] for build in (0, 1) for asset in assets(build)))
        self.assertEqual(release_files.expired(others + builds[:20]), [])

    def test_uploaded_compares_every_file(self):
        self.write("release/a.zip", "a")
        digest = "sha256:ca978112ca1bbdcafac231b39a23dc4da786eff8147c4e72b9807785afee48bb"
        release_files.check_uploaded(self.release, [{"name": "a.zip", "digest": digest}, {"name": "b.zip", "digest": ""}])
        with self.assertRaisesRegex(SystemExit, "The release lacks a.zip"):
            release_files.check_uploaded(self.release, [])
        with self.assertRaisesRegex(SystemExit, "The release holds another a.zip"):
            release_files.check_uploaded(self.release, [{"name": "a.zip", "digest": "sha256:0"}])

    def fetch(self, runs: list[dict], download: int = 0, tag: str = "v0.2.0") -> list[str]:
        commands = []

        def run(command: list[str], **_) -> subprocess.CompletedProcess:
            commands.append(" ".join(command))
            return subprocess.CompletedProcess(command, download if "download" in command else 0, stdout=json.dumps(runs))

        with mock.patch.object(release_files.subprocess, "run", run), contextlib.redirect_stdout(io.StringIO()):
            release_files.fetch(self.release, tag, COMMIT)
        return commands

    def test_fetch_takes_the_files_of_the_run_on_main(self):
        self.write_release()
        passed = {"databaseId": 2, "conclusion": "success", "url": "run 2"}
        failed = {"databaseId": 1, "conclusion": "failure", "url": "run 1"}
        listed, downloaded = self.fetch([failed, passed])
        self.assertIn(f"--branch main --event push --commit {COMMIT}", listed)
        self.assertIn("gh run download 2 --name release-files", downloaded)
        for arguments, message in (
            ({"runs": [passed], "tag": "v0.3.0"}, "The tag is v0.3.0, but package.json's version is 0.2.0"),
            ({"runs": []}, "release.yml hasn't run on main"),
            ({"runs": [failed]}, "hasn't passed: run 1"),
            ({"runs": [passed], "download": 1}, "missing or have expired"),
        ):
            with self.subTest(message=message), self.assertRaisesRegex(SystemExit, message):
                self.fetch(**arguments)


if __name__ == "__main__":
    unittest.main()
