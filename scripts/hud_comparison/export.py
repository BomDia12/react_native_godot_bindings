#!/usr/bin/env python3
"""Stages and exports the HUD comparison's arms with the optimized templates."""
import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPO_ROOT / "scripts"))
import godot_release  # noqa: E402
import install_extension  # noqa: E402

SAMPLE = REPO_ROOT / "samples/hud-comparison"
GAME = REPO_ROOT / "samples/game-ui/game"
OUTPUT = REPO_ROOT / "artifacts/hud-comparison"
TEMPLATES = OUTPUT / "templates"
STATE_SCRIPTS = ("enemy.gd", "inventory.gd", "schemas.gd")
JS_PROJECT_FILES = ("package.json", "package-lock.json", "metro.config.js", "babel.config.js", "hud.entry.js")
REACT_UI_FILES = ("arm_react_ui.gd", "ArmReactUi.tscn")
SCENES = {"A": "ArmBare.tscn", "B": "ArmGodot.tscn", "C": "ArmReact.tscn", "D": "ArmReactUi.tscn"}
GODOTJS_TEMPLATE = "godotjs_template_release.x86_64"
GODOTJS_EDITOR = OUTPUT / "editors/godotjs_editor.x86_64"
REACT_UI_BUNDLE = b"GodotJS/react_ui/hud.js"
REACT_UI_LIBRARY = "libgodot_react_ui.linux.x86_64.so"
REACT_UI_EXTENSION = "res://addons/godot-react-ui/react_ui.gdextension"
OFFICIAL_TEMPLATE = "official_template_release.x86_64"
EXTENSION_LIBRARY = "libreact_native.linux.template_release.x86_64.so"
# Each export: its arm, and the template it runs on.
EXPORTS = {
    "A": ("A", "module_template_release.x86_64"),
    "B": ("B", "module_template_release.x86_64"),
    "C": ("C", "module_template_release.x86_64"),
    "A-control": ("A", "control_template_release.x86_64"),
    "check": ("check", "module_template_release.x86_64"),
    "A-js": ("A", GODOTJS_TEMPLATE),
    "B-js": ("B", GODOTJS_TEMPLATE),
    "D": ("D", GODOTJS_TEMPLATE),
    "check-js": ("check", GODOTJS_TEMPLATE),
    "A-official": ("A", OFFICIAL_TEMPLATE),
    "B-official": ("B", OFFICIAL_TEMPLATE),
    "C-extension": ("C", OFFICIAL_TEMPLATE),
}
# The godot-react-ui comparison's exports need the GodotJS engine, so only --only makes them.
DEFAULT_EXPORTS = ["A", "B", "C", "A-control", "check"]
EXTENSION_EXPORTS = ["A-official", "B-official", "C-extension"]
PRESET = """[preset.0]

name="Linux"
platform="Linux"
runnable=true
export_filter="all_resources"
include_filter=""
exclude_filter=""
export_path=""

[preset.0.options]

custom_template/debug=""
custom_template/release="{template}"
binary_format/embed_pck=false
binary_format/architecture="x86_64"
debug/export_console_wrapper=0
"""


REGISTER_TYPES = REPO_ROOT / "modules/react_native_bindings/register_types.cpp"


def module_identifiers() -> set[str]:
    """The classes and singletons the module registers."""
    source = REGISTER_TYPES.read_text(encoding="utf-8")
    return set(re.findall(r"register_\w*class<(\w+)>", source)) | set(re.findall(r'Engine::Singleton\("(\w+)"', source))


def script_identifiers(script: Path) -> set[str]:
    """The identifiers a GDScript names, outside strings and comments."""
    text = script.read_text(encoding="utf-8")
    text = re.sub(r'"(?:\\.|[^"\\])*"', "", text)
    text = re.sub(r"#.*", "", text)
    return set(re.findall(r"[A-Za-z_]\w*", text))


def module_dependencies(directory: Path) -> dict[str, set[str]]:
    """The module classes each staged script names, by script."""
    identifiers = module_identifiers()
    found = {}
    for script in sorted(directory.rglob("*.gd")):
        names = script_identifiers(script) & identifiers
        if names:
            found[str(script.relative_to(directory))] = names
    return found


def find_editor() -> Path:
    candidates = sorted((REPO_ROOT / "godot/bin").glob("godot.linuxbsd.editor.dev.x86_64.react_native"))
    if not candidates:
        raise SystemExit("Build the development editor first: scripts/build_godot.sh")
    return candidates[0]


def exports_to_make(only: list[str] | None, extension: bool) -> list[str]:
    exports = only or (EXTENSION_EXPORTS if extension else DEFAULT_EXPORTS)
    if "C-extension" in exports and not extension:
        raise SystemExit("The C-extension export needs --extension <bin dir>.")
    return exports


def native_library(name: str) -> str | None:
    """The native library an export ships beside its binary, if any."""
    if name == "C-extension":
        return EXTENSION_LIBRARY
    return REACT_UI_LIBRARY if EXPORTS[name][0] == "D" else None


def editor_for(template_name: str, editor: Path | None) -> Path:
    if template_name == GODOTJS_TEMPLATE:
        return GODOTJS_EDITOR
    if template_name == OFFICIAL_TEMPLATE:
        return godot_release.release_editor()
    return (editor or find_editor()).resolve()


def stage(arm: str, destination: Path) -> None:
    """Copies the sample and the game's state scripts. Only C keeps the React
    Native project and only D the godot-react-ui one, so each export holds its
    own JavaScript alone."""
    if destination.exists():
        shutil.rmtree(destination)
    shutil.copytree(SAMPLE, destination, ignore=shutil.ignore_patterns("node_modules", ".godot", "dist", "*.uid"))
    game = destination / "game"
    game.mkdir()
    for script in STATE_SCRIPTS + (("bindings.gd",) if arm == "C" else ()):
        shutil.copy2(GAME / script, game / script)
    if arm != "C":
        for name in JS_PROJECT_FILES:
            (destination / name).unlink()
        (destination / "arm_react.gd").unlink()
        (destination / "ArmReact.tscn").unlink()
    if arm != "D":
        shutil.rmtree(destination / "react_ui")
        for name in REACT_UI_FILES:
            (destination / name).unlink()
    if arm != "C" and (dependencies := module_dependencies(destination)):
        raise SystemExit(f"The {arm} arm must run without the module, but names {dependencies}.")
    main_scene = "ProbeCheck.tscn" if arm == "check" else SCENES[arm]
    project = destination / "project.godot"
    project.write_text(
        project.read_text(encoding="utf-8").replace('run/main_scene="res://ArmBare.tscn"', f'run/main_scene="res://{main_scene}"'),
        encoding="utf-8",
    )
    if arm == "C":
        # The sample links the package by a path relative to the sample.
        package = os.path.relpath(REPO_ROOT / "packages/react-native-godot", destination)
        for name in ("package.json", "package-lock.json"):
            manifest = destination / name
            manifest.write_text(manifest.read_text(encoding="utf-8").replace("../../packages/react-native-godot", package), encoding="utf-8")
        subprocess.run(["npm", "ci", "--no-audit", "--no-fund"], cwd=destination, check=True, stdout=subprocess.DEVNULL)
    if arm == "D":
        stage_react_ui(destination / "react_ui")


def stage_react_ui(project: Path) -> None:
    """Installs godot-react-ui, whose postinstall adds its prebuilt addon to the
    Godot project above, and bundles the HUD where GodotJS loads hud.ts from."""
    subprocess.run(["npm", "ci", "--no-audit", "--no-fund"], cwd=project, check=True, stdout=subprocess.DEVNULL)
    # The postinstall hides only a node_modules beside project.godot from the editor.
    (project / "node_modules/.gdignore").touch()
    subprocess.run(["npm", "run", "build"], cwd=project, check=True, stdout=subprocess.DEVNULL)
    # An extension the editor first finds during a headless import crashes it on
    # exit, so the project starts with the extension registered, as an opened
    # project would.
    (project.parent / ".godot/extension_list.cfg").write_text(f"{REACT_UI_EXTENSION}\n", encoding="utf-8")


def export(editor: Path, staged: Path, template: Path, output: Path) -> None:
    (staged / "export_presets.cfg").write_text(PRESET.format(template=template), encoding="utf-8")
    log = output.parent / "export.log"
    output.parent.mkdir(parents=True, exist_ok=True)
    with log.open("w", encoding="utf-8") as handle:
        subprocess.run([str(editor), "--headless", "--path", str(staged), "--import"], stdout=handle, stderr=subprocess.STDOUT, check=True)
        subprocess.run([str(editor), "--headless", "--path", str(staged), "--export-release", "Linux", str(output)], stdout=handle, stderr=subprocess.STDOUT, check=True)
    if not output.with_suffix(".pck").is_file():
        raise SystemExit(f"The export of {staged.name} wrote no .pck; see {log}")


# Every bundle build ends with this mark, and nothing else in a pack carries it.
def holds_bundle(pck: Path) -> bool:
    return b"//# godotBundle=" in pck.read_bytes()


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def file_entry(path: Path) -> dict:
    return {"bytes": path.stat().st_size, "sha256": sha256(path)}


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--editor", type=Path, default=None)
    parser.add_argument("--only", nargs="*", choices=sorted(EXPORTS),
                        help=f"exports to make; {' '.join(DEFAULT_EXPORTS)} by default, or {' '.join(EXTENSION_EXPORTS)} with --extension")
    parser.add_argument("--extension", type=Path, metavar="BIN_DIR", help="the libreact_native binaries C-extension installs")
    arguments = parser.parse_args(argv)
    exports = exports_to_make(arguments.only, arguments.extension is not None)
    manifest_file = OUTPUT / "exports.json"
    manifest = json.loads(manifest_file.read_text(encoding="utf-8")) if manifest_file.is_file() else {"exports": {}}
    manifest.pop("editor", None)
    for name in exports:
        arm, template_name = EXPORTS[name]
        editor = editor_for(template_name, arguments.editor)
        if not editor.is_file():
            source = "fetch it with scripts/fetch_godot_release.sh" if template_name == OFFICIAL_TEMPLATE else "build it with scripts/hud_comparison/build_godotjs.sh"
            raise SystemExit(f"Missing editor {editor}; {source}.")
        template = TEMPLATES / template_name
        if not template.is_file():
            raise SystemExit(f"Missing template {template}; build it as documentation/performance/README.md describes.")
        staged = OUTPUT / "stage" / name
        stage(arm, staged)
        if name == "C-extension":
            try:
                install_extension.install(staged, arguments.extension)
            except ValueError as error:
                raise SystemExit(str(error)) from error
        binary = OUTPUT / "exports" / name / "game.x86_64"
        if binary.parent.exists():
            shutil.rmtree(binary.parent)
        export(editor, staged, template, binary)
        pck = binary.with_suffix(".pck")
        bundled = holds_bundle(pck)
        if bundled != (arm == "C"):
            raise SystemExit(f"The {name} export {'holds' if bundled else 'lacks'} the React Native bundle.")
        if (REACT_UI_BUNDLE in pck.read_bytes()) != (arm == "D"):
            raise SystemExit("Only D's export may hold, and it must hold, the godot-react-ui bundle.")
        library = native_library(name)
        for candidate in (REACT_UI_LIBRARY, EXTENSION_LIBRARY):
            if (binary.parent / candidate).is_file() != (candidate == library):
                raise SystemExit(f"The {name} export must {'ship' if candidate == library else 'not ship'} {candidate}.")
        manifest["exports"][name] = {
            "arm": arm,
            "editor": {"sha256": sha256(editor)},
            "template": {"file": template_name, "sha256": sha256(template)},
            "binary": file_entry(binary),
            "pck": file_entry(pck),
        }
        if library:
            manifest["exports"][name]["library"] = file_entry(binary.parent / library)
        print(f"Exported {name}: {binary}")
    manifest_file.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
