"""The projects that the Android and iOS checks export, and how they export them."""
import os
import shutil
import subprocess
import sys
from dataclasses import dataclass
from pathlib import Path

import run_extension_library_check as library_check
from smoke_manifest import SmokeManifest, load_manifest
from stage_game_demo import stage

REPO_ROOT = Path(__file__).resolve().parents[1]
TEMPLATES = REPO_ROOT / "artifacts/godot-release/templates"
NATIVE_LIBRARIES = ("rn_godot_example", "rn_provider", "rn_consumer", "rn_wrong_abi", "rn_missing_entry")


@dataclass(frozen=True)
class Export:
    check: str
    test_id: str
    project: Path
    bundle: str
    template: str
    settings: str
    libraries: tuple[str, ...] = ()
    include: str = ""
    allowlist: Path | None = None
    smoke: SmokeManifest | None = None

    @property
    def name(self) -> str:
        return f"{self.test_id}-{self.template}"


def main_loop(name: str) -> str:
    return f'[application]\n\nrun/main_loop_type.template="{name}"\n'


def main_scene(scene: str) -> str:
    return f'[application]\n\nrun/main_scene="{scene}"\n'


class Workspace:
    """Where a platform's check keeps its projects, exports and logs."""

    def __init__(self, platform: str, editor: str, native_builds: tuple[library_check.Build, ...]):
        self.work = REPO_ROOT / "artifacts" / platform
        self.logs = REPO_ROOT / "artifacts" / f"{platform}-logs"
        self.editor = editor
        self.native_builds = native_builds
        self.work.mkdir(parents=True, exist_ok=True)
        self.logs.mkdir(parents=True, exist_ok=True)

    def attempt(self, name: str, command: list[str], **options) -> subprocess.CompletedProcess[str]:
        with (self.logs / f"{name}.log").open("w", encoding="utf-8") as log:
            return subprocess.run(command, stdout=log, stderr=subprocess.STDOUT, timeout=1800, **options)

    def run(self, name: str, command: list[str], **options) -> None:
        if self.attempt(name, command, **options).returncode != 0:
            sys.exit(f"{name} failed; see {self.logs / name}.log")

    def import_project(self, name: str, project: Path) -> None:
        # Godot's documentation thread can crash an --import run as it quits.
        for _ in range(library_check.IMPORT_ATTEMPTS):
            if self.attempt(name, [self.editor, "--headless", "--editor", "--import", "--path", str(project)]).returncode == 0:
                return
        sys.exit(f"{name} failed; see {self.logs / name}.log")

    def prepare_game(self, by_hand: bool = False) -> list[Export]:
        project = self.work / "game"
        shutil.rmtree(project, ignore_errors=True)
        sample = REPO_ROOT / "samples/game-ui"
        self.run("game-install", ["npm", "--prefix", str(sample), "ci"])
        self.run("game-bundle", ["npm", "--prefix", str(sample), "run", "build:godot"], env=os.environ | {"GODOT_EDITOR": self.editor})
        stage(project)
        shutil.copy2(REPO_ROOT / "scripts/staged_game_check.gd", project)
        self.run("game-extension", ["node", str(REPO_ROOT / "scripts/install_extension.cjs"), str(project)])
        self.import_project("game-import", project)
        # The game names its bundle in a script, where the export doesn't see it.
        settings = "" if by_hand else main_loop("StagedGameCheck")
        return [Export("game", "game-staged", project, "dist/game.bundle.js", "release", settings, include="dist/game.bundle.js")]

    def prepare_consumer(self, release: Path | None) -> list[Export]:
        project = self.work / "consumer"
        shutil.rmtree(project, ignore_errors=True)
        project.mkdir()
        if release is None:
            release = REPO_ROOT / "artifacts/release"
            self.run("consumer-addon", [sys.executable, str(REPO_ROOT / "scripts/package_addon.py")])
            self.run("consumer-package", [str(REPO_ROOT / "scripts/package_npm.sh")])
        self.run("consumer-create", [str(REPO_ROOT / "scripts/run_consumer.sh"), str(release)], env=os.environ | {"GODOT_EDITOR": self.editor, "RN_CONSUMER_PROJECT": str(project)})
        warnings = REPO_ROOT / "scripts/consumer_expected_warnings.txt"
        return [Export("consumer", "consumer", project, "react_native/dist/index.bundle.js", template, main_loop("ConsumerCheck"), allowlist=allowlist) for template, allowlist in (("debug", warnings), ("release", None))]

    def prepare_library_project(self) -> dict:
        """Builds the project that links the native libraries, and returns what its exports share."""
        library_check.build_libraries(*self.native_builds)
        library_check.prepare_project(self.editor, *self.native_builds)
        return {"project": library_check.PROJECT, "bundle": "dist/godot.bundle.js", "template": "debug", "libraries": NATIVE_LIBRARIES}

    def library_exports(self, shared: dict) -> list[Export]:
        smokes = [load_manifest(REPO_ROOT, path) for path in library_check.SMOKES]
        return [Export("libraries", smoke.id, settings=main_scene(smoke.scene), smoke=smoke, **shared) for smoke in smokes]

    def export(self, export: Export, preset_name: str, preset: str, destination: Path, environment: dict[str, str], settings: str = "") -> None:
        project_settings = export.project / "project.godot"
        original = project_settings.read_text(encoding="utf-8")
        project_settings.write_text(f"{original}\n{export.settings}\n{settings}{library_check.ETC2_ASTC}", encoding="utf-8")
        (export.project / "export_presets.cfg").write_text(preset, encoding="utf-8")
        try:
            self.run(f"{export.name}-export", [self.editor, "--headless", "--path", str(export.project), f"--export-{export.template}", preset_name, str(destination)], env=environment)
        finally:
            project_settings.write_text(original, encoding="utf-8")
