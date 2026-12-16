#!/usr/bin/env python3
import json
import re
from dataclasses import dataclass
from pathlib import Path


# A smoke test lives in tests/<project>/smoke/tests/<case>/, beside the
# expected-warnings.txt that lists the diagnostics it may print, if it prints any.
MANIFEST_PATTERN = "tests/*/smoke/tests/*/smoke_test.json"
ALLOWLIST_NAME = "expected-warnings.txt"
REQUIRED_FIELDS = {"id", "scene", "timeout_seconds"}
OPTIONAL_FIELDS = {"bundle", "fixture", "editor", "cpus", "extension_skip"}
CPUS_PATTERN = re.compile(r"[0-9]+(?:[,-][0-9]+)*")
FIXTURE_KINDS = {"local_network", "metro"}
ID_PATTERN = re.compile(r"[a-z0-9]+(?:-[a-z0-9]+)*")
SCRIPT_PATTERN = re.compile(r"[A-Za-z0-9][A-Za-z0-9_.:-]*")


class ManifestError(ValueError):
    pass


@dataclass(frozen=True)
class Fixture:
    kind: str
    config: Path


@dataclass(frozen=True)
class SmokeManifest:
    id: str
    manifest_path: Path
    project_dir: Path
    scene: str
    timeout_seconds: int
    # The npm script that builds the project's bundle for the test.
    bundle: str
    allowlist: Path | None
    fixture: Fixture | None = None
    editor: bool = False
    # The CPUs the test runs on, as taskset -c names them.
    cpus: str | None = None
    # Why the test can't run on the GDExtension build, which skips it.
    extension_skip: str | None = None


@dataclass(frozen=True)
class BundleGroup:
    project_dir: Path
    script: str
    test_ids: tuple[str, ...]


def _project_file(project_dir: Path, value: object, field: str) -> Path:
    if not isinstance(value, str) or not value or value.startswith("/") or ".." in Path(value).parts:
        raise ManifestError(f"{field} must be a path inside the project")
    return project_dir / value


def load_manifest(repo_root: Path, manifest_path: Path) -> SmokeManifest:
    relative_manifest = manifest_path.resolve().relative_to(repo_root.resolve())
    if not relative_manifest.match(MANIFEST_PATTERN):
        raise ManifestError(f"{relative_manifest.as_posix()} is outside {MANIFEST_PATTERN}")
    project_dir = relative_manifest.parents[3]
    try:
        data = json.loads((repo_root / relative_manifest).read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        raise ManifestError(f"cannot read {relative_manifest.as_posix()}: {error}") from error
    if not isinstance(data, dict):
        raise ManifestError(f"{relative_manifest.as_posix()} must hold an object")
    missing = sorted(REQUIRED_FIELDS - set(data))
    unknown = sorted(set(data) - REQUIRED_FIELDS - OPTIONAL_FIELDS)
    if missing or unknown:
        raise ManifestError(f"{relative_manifest.as_posix()}: missing {missing}, unknown {unknown}")

    test_id = data["id"]
    if not isinstance(test_id, str) or ID_PATTERN.fullmatch(test_id) is None:
        raise ManifestError("id must contain lowercase words separated by hyphens")
    timeout = data["timeout_seconds"]
    if isinstance(timeout, bool) or not isinstance(timeout, int) or not 1 <= timeout <= 600:
        raise ManifestError(f"{test_id}: timeout_seconds must be an integer from 1 to 600")
    scene = data["scene"]
    if not isinstance(scene, str) or not scene.startswith("res://"):
        raise ManifestError(f"{test_id}: scene must start with res://")
    if not (repo_root / _project_file(project_dir, scene.removeprefix("res://"), "scene")).is_file():
        raise ManifestError(f"{test_id}: {scene} doesn't exist")
    editor = data.get("editor", False)
    if not isinstance(editor, bool) or (editor and not scene.endswith(".gd")):
        raise ManifestError(f"{test_id}: an editor smoke's scene must be a .gd script")
    bundle = data.get("bundle", "build:godot")
    if not isinstance(bundle, str) or SCRIPT_PATTERN.fullmatch(bundle) is None:
        raise ManifestError(f"{test_id}: bundle must be an npm script name")
    cpus = data.get("cpus")
    if cpus is not None and (not isinstance(cpus, str) or CPUS_PATTERN.fullmatch(cpus) is None):
        raise ManifestError(f"{test_id}: cpus must be a CPU list such as 0,1 or 0-3")
    extension_skip = data.get("extension_skip")
    if extension_skip is not None and (not isinstance(extension_skip, str) or not extension_skip.strip()):
        raise ManifestError(f"{test_id}: extension_skip must be a non-empty reason")

    fixture = None
    if "fixture" in data:
        fixture_data = data["fixture"]
        if not isinstance(fixture_data, dict) or set(fixture_data) != {"kind", "config"} or fixture_data["kind"] not in FIXTURE_KINDS:
            raise ManifestError(f"{test_id}: fixture must name a known kind and its config")
        config = _project_file(project_dir, fixture_data["config"], "fixture.config")
        if not (repo_root / config).is_file():
            raise ManifestError(f"{test_id}: {config.as_posix()} doesn't exist")
        fixture = Fixture(kind=fixture_data["kind"], config=config)

    allowlist = relative_manifest.parent / ALLOWLIST_NAME
    return SmokeManifest(
        id=test_id,
        manifest_path=relative_manifest,
        project_dir=project_dir,
        scene=scene,
        timeout_seconds=timeout,
        bundle=bundle,
        allowlist=allowlist if (repo_root / allowlist).is_file() else None,
        fixture=fixture,
        editor=editor,
        cpus=cpus,
        extension_skip=extension_skip,
    )


def group_bundles(manifests: list[SmokeManifest]) -> list[BundleGroup]:
    groups: dict[tuple[Path, str], list[str]] = {}
    for manifest in manifests:
        groups.setdefault((manifest.project_dir, manifest.bundle), []).append(manifest.id)
    return [BundleGroup(project_dir=project_dir, script=script, test_ids=tuple(ids)) for (project_dir, script), ids in sorted(groups.items())]


def discover_manifests(repo_root: Path) -> list[SmokeManifest]:
    manifests = [load_manifest(repo_root, path) for path in sorted(repo_root.glob(MANIFEST_PATTERN))]
    if not manifests:
        raise ManifestError(f"no smoke manifests found at {MANIFEST_PATTERN}")
    ids = [manifest.id for manifest in manifests]
    duplicate_ids = sorted({test_id for test_id in ids if ids.count(test_id) > 1})
    if duplicate_ids:
        raise ManifestError(f"duplicate smoke test IDs: {', '.join(duplicate_ids)}")
    return manifests
