#!/usr/bin/env python3
"""Writes THIRD_PARTY_NOTICES.txt from the license files of the code React Native for Godot ships.

scripts/verify_provenance.py fails when the committed file is out of date.
"""
import os
import re
import sys
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[1]
NOTICES = REPO_ROOT / "THIRD_PARTY_NOTICES.txt"
THIRDPARTY = "modules/react_native_bindings/thirdparty"
HERMES = "modules/react_native_bindings/engines/hermes"
LLVH_SUPPORT = f"{HERMES}/external/llvh/lib/Support"
# Copies, since only Windows builds download the toolchain. scripts/fetch_llvm_mingw.sh compares them.
LLVM_MINGW = "extension/licenses/llvm-mingw"

HEADER = """React Native for Godot includes the third-party software below. Each entry names the
version it ships, the targets that ship it, its license and the license text with the copyright
notices of its authors.

The editor and export templates built with the engine module contain the Godot Engine, whose own
third-party components are listed in Godot's COPYRIGHT.txt, in the editor's About dialog and by
Engine.get_copyright_info(). The GDExtension contains godot-cpp instead and runs in an official
Godot build.
"""

# Name, baseline.env key or fixed version, license, license files. A license file under
# GODOT_SOURCE_DIR starts with "godot/"; a C or C++ source gives the comment that holds its
# copyright notice.
DEPENDENCIES = (
    ("Godot Engine", "GODOT_RELEASE_VERSION", "MIT", "godot/LICENSE.txt"),
    ("godot-cpp", "GODOT_CPP_COMMIT", "MIT", "extension/godot-cpp/LICENSE.md"),
    ("Hermes", "HERMES_VERSION", "MIT", f"{HERMES}/LICENSE"),
    ("Hermes: dtoa and g_fmt by David M. Gay", "HERMES_VERSION", "dtoa", (f"{HERMES}/external/dtoa/dtoa.c", f"{HERMES}/external/dtoa/g_fmt.c")),
    ("Hermes: regular expressions derived from libc++", "HERMES_VERSION", "NCSA or MIT", f"{HERMES}/include/hermes/Regex/LICENSE.TXT"),
    ("Hermes: LLVM Support library (llvh)", "HERMES_VERSION", "Apache-2.0 WITH LLVM-exception, formerly NCSA", f"{HERMES}/external/llvh/LICENSE.txt"),
    ("Hermes: llvh regular expressions by Henry Spencer", "HERMES_VERSION", "BSD-3-Clause", f"{LLVH_SUPPORT}/regcomp.c"),
    ("Hermes: llvh strlcpy by Todd C. Miller", "HERMES_VERSION", "ISC", f"{LLVH_SUPPORT}/regstrlcpy.c"),
    ("Hermes: llvh ConvertUTF by Unicode, Inc.", "HERMES_VERSION", "Unicode, Inc. notice", f"{LLVH_SUPPORT}/ConvertUTF.cpp"),
    ("React Native (ReactCommon, ReactCxxPlatform, Yoga, JSI)", "REACT_NATIVE_VERSION", "MIT", f"{THIRDPARTY}/react-native/LICENSE"),
    ("folly", "FOLLY_VERSION", "Apache-2.0", f"{THIRDPARTY}/folly/LICENSE"),
    ("glog", "GLOG_VERSION", "BSD-3-Clause", f"{THIRDPARTY}/glog/COPYING"),
    ("fmt", "FMT_VERSION", "MIT", f"{THIRDPARTY}/fmt/LICENSE"),
    ("double-conversion", "DOUBLE_CONVERSION_VERSION", "BSD-3-Clause", f"{THIRDPARTY}/double-conversion/LICENSE"),
    ("fast_float", "FAST_FLOAT_VERSION", "MIT (also available under Apache-2.0 or BSL-1.0)", f"{THIRDPARTY}/fast_float/LICENSE-MIT"),
    ("nlohmann/json", "NLOHMANN_JSON_VERSION", "MIT", f"{THIRDPARTY}/nlohmann_json/LICENSE.MIT"),
    ("Boost", "BOOST_VERSION", "BSL-1.0", f"{THIRDPARTY}/boost/LICENSE_1_0.txt"),
    ("ICU", "ICU_VERSION", "Unicode-3.0", f"{THIRDPARTY}/icu/LICENSE"),
    ("LLVM libc++ and libunwind of llvm-mingw", "LLVM_MINGW_VERSION", "Apache-2.0 WITH LLVM-exception, formerly NCSA", f"{LLVM_MINGW}/LICENSE.TXT"),
    ("winpthreads of llvm-mingw", "LLVM_MINGW_VERSION", "MIT and BSD-3-Clause", f"{LLVM_MINGW}/COPYING.winpthreads.txt"),
    ("MinGW-w64 runtime of llvm-mingw", "LLVM_MINGW_VERSION", "MinGW-w64 runtime license", f"{LLVM_MINGW}/COPYING.MinGW-w64-runtime.txt"),
)

# Every target ships the other dependencies.
SHIPPED_FOR = {
    "Godot Engine": "the editor and export templates built with the engine module",
    "ICU": "Linux",
    "LLVM libc++ and libunwind of llvm-mingw": "Windows",
    "winpthreads of llvm-mingw": "Windows",
    "MinGW-w64 runtime of llvm-mingw": "Windows",
}


def load_baseline() -> dict[str, str]:
    lines = (REPO_ROOT / "baseline.env").read_text(encoding="utf-8").splitlines()
    return dict(line.split("=", 1) for line in lines if "=" in line and not line.startswith("#"))


def license_path(relative: str, godot_dir: Path) -> Path:
    if relative.startswith("godot/"):
        return godot_dir / relative.removeprefix("godot/")
    return REPO_ROOT / relative


def source_notice(path: Path) -> str:
    for comment in re.findall(r"/\*(.*?)\*/", path.read_text(encoding="utf-8"), re.S):
        if "Copyright" in comment:
            lines = (re.sub(r"^\s*\*? ?", "", line).rstrip() for line in comment.splitlines())
            return "\n".join(lines).strip("*-\n ")
    raise ValueError(f"{path} has no copyright notice")


def license_text(relative: str, godot_dir: Path) -> str:
    path = license_path(relative, godot_dir)
    if path.suffix in (".c", ".cpp"):
        return source_notice(path)
    return path.read_text(encoding="utf-8").strip()


def render(godot_dir: Path) -> str:
    baseline = load_baseline()
    sections = [HEADER]
    for name, version_key, license_name, files in DEPENDENCIES:
        files = (files,) if isinstance(files, str) else files
        text = "\n\n".join(license_text(relative, godot_dir) for relative in files)
        sections.append(f"{'=' * 80}\n{name} {baseline[version_key].replace('_', '.')}\nShipped for: {SHIPPED_FOR.get(name, 'every target')}\nLicense: {license_name}\n\n{text}\n")
    return "\n".join(sections)


def main() -> int:
    godot_dir = Path(os.environ.get("GODOT_SOURCE_DIR", REPO_ROOT / "godot")).resolve()
    try:
        notices = render(godot_dir)
    except FileNotFoundError as error:
        sys.exit(f"Missing license file {error.filename}. Run scripts/bootstrap.sh.")
    NOTICES.write_text(notices, encoding="utf-8")
    print(f"Wrote {NOTICES}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
