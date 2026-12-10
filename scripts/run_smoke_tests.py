#!/usr/bin/env python3
import argparse
import os
from contextlib import nullcontext
from network_fixture import FIXTURES
import resource
import signal
import subprocess
import sys
import threading
import time
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor, as_completed
from dataclasses import dataclass
from pathlib import Path

from check_baseline_log import validate_log
from install_extension import install, uninstall
from smoke_manifest import BundleGroup, ManifestError, SmokeManifest, discover_manifests, group_bundles


REPO_ROOT = Path(__file__).resolve().parents[1]
IMPORT_TIMEOUT_SECONDS = 300
# Godot's documentation thread can still be starting when --import quits, and
# then reads the editor singleton after it is gone.
IMPORT_QUIT_RACE = 'Parameter "singleton" is null.\n   at: is_cmdline_mode'
IMPORT_ATTEMPTS = 3
LOG_TAIL_LINES = 30


@dataclass(frozen=True)
class SmokeResult:
    test_id: str
    duration: float
    exit_code: int
    log_path: Path
    failures: tuple[str, ...]


def find_godot_binary(godot_source_dir: Path) -> Path:
    candidates = sorted(
        path
        for path in (godot_source_dir / "bin").glob("godot.linuxbsd.editor.*.react_native")
        if path.is_file() and os.access(path, os.X_OK)
    )
    dev_candidates = [path for path in candidates if ".editor.dev." in path.name]
    if len(dev_candidates) == 1:
        return dev_candidates[0]
    if len(candidates) == 1:
        return candidates[0]
    raise RuntimeError(
        f"expected one Godot dev editor executable, found {len(dev_candidates)} "
        f"among {len(candidates)} editor binaries"
    )


# The official release editor that the GDExtension build runs on: GODOT_EDITOR, or
# the one scripts/fetch_godot_release.sh downloads.
def release_editor() -> Path:
    if "GODOT_EDITOR" in os.environ:
        return Path(os.environ["GODOT_EDITOR"]).resolve()
    fetched = subprocess.run([str(REPO_ROOT / "scripts/fetch_godot_release.sh")], check=True, capture_output=True, text=True)
    return Path(fetched.stdout.splitlines()[-1])


# Godot's crash handler starts addr2line, which keeps the output pipes open after
# Godot dies, so a timeout has to end the whole process group or it never returns.
def run_captured(command: list[str], timeout: float, env: dict[str, str] | None = None) -> subprocess.CompletedProcess[str]:
    process = subprocess.Popen(
        command,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
        errors="replace",
        env=env,
        start_new_session=True,
    )
    try:
        stdout, stderr = process.communicate(timeout=timeout)
    except subprocess.TimeoutExpired as error:
        os.killpg(process.pid, signal.SIGKILL)
        error.stdout, error.stderr = process.communicate()
        raise
    return subprocess.CompletedProcess(command, process.returncode, stdout, stderr)


# Reported as each test ends, so results reach the CI log even if the runner dies.
def report_finished(result: SmokeResult) -> None:
    outcome = "FAIL" if result.failures else "PASS"
    print(f"Finished {result.test_id}: {outcome}, {result.duration:.1f}s, exit {result.exit_code}", flush=True)
    if result.failures:
        log = (REPO_ROOT / result.log_path).read_text(encoding="utf-8", errors="replace")
        print("\n".join(log.splitlines()[-LOG_TAIL_LINES:]), flush=True)


def run_bundle_command(command: list[str], cwd: Path) -> tuple[float, float]:
    started = time.monotonic()
    subprocess.run(command, cwd=cwd, check=True)
    duration = time.monotonic() - started
    peak_rss_mib = resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss / 1024
    return duration, peak_rss_mib


def build_bundles(repo_root: Path, groups: list[BundleGroup]) -> None:
    installed: set[Path] = set()
    for group in groups:
        bundle = group.bundle
        package_dir = repo_root / bundle.package_dir
        if bundle.package_dir not in installed:
            duration, peak_rss_mib = run_bundle_command(["npm", "ci"], package_dir)
            installed.add(bundle.package_dir)
            print(
                f"Installed {bundle.package_dir.as_posix()} in {duration:.1f}s "
                f"(peak child RSS so far: {peak_rss_mib:.0f} MiB)"
            )

        output = repo_root / bundle.output
        if output.exists():
            if not output.is_file():
                raise RuntimeError(f"bundle output is not a file: {bundle.output.as_posix()}")
            output.unlink()

        duration, peak_rss_mib = run_bundle_command(["npm", "run", bundle.script], package_dir)
        if not output.is_file():
            raise RuntimeError(f"bundle build did not create {bundle.output.as_posix()}")
        print(
            f"Built {bundle.output.as_posix()} for {', '.join(group.test_ids)} in {duration:.1f}s "
            f"(peak child RSS so far: {peak_rss_mib:.0f} MiB)"
        )


def prepare_project_imports(
    repo_root: Path,
    godot_binary: Path,
    manifests: list[SmokeManifest],
    log_dir: Path,
) -> None:
    for project_dir in sorted({manifest.project_dir for manifest in manifests}):
        command = [
            str(godot_binary),
            "--headless",
            "--editor",
            "--path",
            str(repo_root / project_dir),
            "--import",
            "--quit",
        ]
        safe_name = project_dir.as_posix().replace("/", "-")
        log_path = log_dir / f"import-{safe_name}.log"
        for _ in range(IMPORT_ATTEMPTS):
            try:
                completed = run_captured(command, IMPORT_TIMEOUT_SECONDS)
            except subprocess.TimeoutExpired as error:
                log_path.write_text((error.stdout or "") + (error.stderr or ""), encoding="utf-8")
                raise RuntimeError(f"Godot import timed out for {project_dir.as_posix()}; see {log_path}") from error
            log = completed.stdout + completed.stderr
            log_path.write_text(log, encoding="utf-8")
            if IMPORT_QUIT_RACE not in log:
                break
        import_errors = [
            line
            for line in log.splitlines()
            if "SCRIPT ERROR:" in line or "ERROR:" in line or "Import failed" in line
        ]
        if completed.returncode != 0 or import_errors:
            detail = import_errors[0] if import_errors else f"exit status {completed.returncode}"
            raise RuntimeError(f"Godot import failed for {project_dir.as_posix()}: {detail}; see {log_path}")
        print(f"Imported {project_dir.as_posix()} (log: {log_path.relative_to(repo_root).as_posix()})")


def godot_command(repo_root: Path, godot_binary: Path, manifest: SmokeManifest) -> list[str]:
    project = str(repo_root / manifest.project_dir)
    pinning = ["taskset", "-c", manifest.cpus] if manifest.cpus else []
    if manifest.editor:
        # The project's editor_smoke addon runs the script inside the editor.
        return pinning + [str(godot_binary), "--headless", "--editor", "--path", project, "--", f"--editor-smoke={manifest.scene}"]
    return pinning + [str(godot_binary), "--headless", "--path", project, manifest.scene]


# Sanitizer builds run several times slower, so their jobs scale every timeout.
def timeout_scale() -> float:
    scale = float(os.environ.get("RN_SMOKE_TIMEOUT_SCALE", "1"))
    if scale < 1:
        raise ValueError("RN_SMOKE_TIMEOUT_SCALE must be at least 1")
    return scale


def run_test(
    repo_root: Path,
    godot_binary: Path,
    manifest: SmokeManifest,
    log_dir: Path,
    project_lock: threading.Lock,
) -> SmokeResult:
    log_path = log_dir / f"{manifest.id}.log"
    command = godot_command(repo_root, godot_binary, manifest)
    timed_out = False
    # Two Godot processes in one project directory would race on its shared .godot import
    # cache, so tests are parallel across projects and serial within one.
    with project_lock:
        print(f"Starting {manifest.id}", flush=True)
        started = time.monotonic()
        try:
            fixture = FIXTURES[manifest.fixture.kind](repo_root, manifest.fixture.config, log_dir / (manifest.id + "-fixture")) if manifest.fixture else nullcontext()
            with fixture as server:
                environment = os.environ.copy()
                if server:
                    environment["GODOT_SMOKE_NETWORK_FIXTURE"] = str(server.readiness_path)
                completed = run_captured(command, manifest.timeout_seconds * timeout_scale(), environment)
            exit_code = completed.returncode
            log = completed.stdout + completed.stderr
        except subprocess.TimeoutExpired as error:
            timed_out = True
            exit_code = 124
            log = (error.stdout or "") + (error.stderr or "")

    duration = time.monotonic() - started
    log_path.write_text(log, encoding="utf-8")
    failures = validate_log(
        log=log,
        allowlist_path=repo_root / manifest.allowlist,
        exit_code=exit_code,
        test_id=manifest.id,
    )
    if timed_out:
        failures.insert(0, f"runtime exceeded {manifest.timeout_seconds * timeout_scale():g}s timeout")
    return SmokeResult(
        test_id=manifest.id,
        duration=duration,
        exit_code=exit_code,
        log_path=log_path.relative_to(repo_root),
        failures=tuple(failures),
    )


# Runs a test until it fails or has passed p_repeat times, which catches a failure
# that only some runs show.
def run_repeated(
    repo_root: Path,
    godot_binary: Path,
    manifest: SmokeManifest,
    log_dir: Path,
    project_lock: threading.Lock,
    repeat: int,
) -> SmokeResult:
    for attempt in range(1, repeat + 1):
        result = run_test(repo_root, godot_binary, manifest, log_dir, project_lock)
        if result.failures:
            if repeat > 1:
                return SmokeResult(**{**result.__dict__, "failures": (f"failed on run {attempt} of {repeat}",) + result.failures})
            return result
    return result


def parse_arguments(argv: list[str]) -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="Builds the smoke bundles and runs the headless smoke tests.")
    parser.add_argument("ids", nargs="*", help="test ids to run; all tests when none are given")
    parser.add_argument("--repeat", type=int, default=1, help="run each test this many times, failing on the first failure")
    parser.add_argument("--extension", type=Path, metavar="BIN_DIR", help="run on the official Godot editor with React Native's GDExtension from this directory")
    arguments = parser.parse_args(argv)
    if arguments.repeat < 1:
        parser.error("--repeat must be at least 1")
    return arguments


def select_manifests(manifests: list[SmokeManifest], ids: list[str]) -> list[SmokeManifest]:
    if not ids:
        return manifests
    known = {manifest.id for manifest in manifests}
    unknown = sorted(set(ids) - known)
    if unknown:
        raise ValueError(f"unknown smoke test ids: {', '.join(unknown)}")
    return [manifest for manifest in manifests if manifest.id in ids]


def skipped_on_extension(manifests: list[SmokeManifest]) -> list[SmokeManifest]:
    skipped = [manifest for manifest in manifests if manifest.extension_skip]
    for manifest in skipped:
        print(f"Skipped {manifest.id} on the extension: {manifest.extension_skip}")
    return skipped


def summarize(results: list[SmokeResult]) -> bool:
    print("\nSmoke test summary:")
    failed = False
    for result in sorted(results, key=lambda item: item.test_id):
        status = "PASS" if not result.failures else "FAIL"
        print(
            f"- {result.test_id}: {status}, {result.duration:.1f}s, "
            f"exit {result.exit_code}, {result.log_path.as_posix()}"
        )
        for failure in result.failures:
            print(f"  - {failure}")
        failed = failed or bool(result.failures)
    return not failed


def main(argv: list[str] | None = None) -> int:
    arguments = parse_arguments(sys.argv[1:] if argv is None else argv)
    projects: list[Path] = []
    try:
        manifests = select_manifests(discover_manifests(REPO_ROOT), arguments.ids)
        if arguments.extension:
            skipped = skipped_on_extension(manifests)
            manifests = [manifest for manifest in manifests if manifest not in skipped]
            if not manifests:
                print("No smoke tests left to run on the extension.")
                return 0
        timeout_scale()
        groups = group_bundles(manifests)
        jobs = int(os.environ.get("SMOKE_JOBS", "2"))
        if jobs < 1:
            raise ValueError("SMOKE_JOBS must be at least 1")
        if arguments.extension:
            godot_binary = release_editor()
        else:
            godot_dir = Path(os.environ.get("GODOT_SOURCE_DIR", REPO_ROOT / "godot")).resolve()
            godot_binary = find_godot_binary(godot_dir)
        log_dir = Path(os.environ.get("SMOKE_LOG_DIR", REPO_ROOT / "artifacts/smoke-logs")).resolve()
        log_dir.mkdir(parents=True, exist_ok=True)
        # Bundles of projects with component contracts regenerate them with the editor.
        os.environ.setdefault("GODOT_EDITOR", str(godot_binary))
        if arguments.extension:
            for project_dir in sorted({manifest.project_dir for manifest in manifests}):
                projects.append(REPO_ROOT / project_dir)
                install(REPO_ROOT / project_dir, arguments.extension.resolve())
        build_bundles(REPO_ROOT, groups)
        prepare_project_imports(REPO_ROOT, godot_binary, manifests, log_dir)
        return 0 if summarize(run_all(manifests, godot_binary, log_dir, jobs, arguments.repeat)) else 1
    except (ManifestError, OSError, RuntimeError, subprocess.CalledProcessError, ValueError) as error:
        print(f"Smoke setup failed: {error}", file=sys.stderr)
        return 1
    finally:
        for project in projects:
            uninstall(project)


def run_all(manifests: list[SmokeManifest], godot_binary: Path, log_dir: Path, jobs: int, repeat: int) -> list[SmokeResult]:
    results: list[SmokeResult] = []
    project_locks: dict[Path, threading.Lock] = defaultdict(threading.Lock)
    with ThreadPoolExecutor(max_workers=min(jobs, len(manifests))) as executor:
        futures = {
            executor.submit(
                run_repeated,
                REPO_ROOT,
                godot_binary,
                manifest,
                log_dir,
                project_locks[manifest.project_dir],
                repeat,
            ): manifest.id
            for manifest in manifests
        }
        for future in as_completed(futures):
            try:
                result = future.result()
                results.append(result)
                report_finished(result)
            except Exception as error:
                test_id = futures[future]
                results.append(
                    SmokeResult(
                        test_id=test_id,
                        duration=0.0,
                        exit_code=1,
                        log_path=(log_dir / f"{test_id}.log").relative_to(REPO_ROOT),
                        failures=(f"runner error: {error}",),
                    )
                )
    return results


if __name__ == "__main__":
    raise SystemExit(main())
