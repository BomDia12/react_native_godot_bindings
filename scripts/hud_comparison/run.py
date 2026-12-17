#!/usr/bin/env python3
"""Runs the HUD comparison: parity, the probe self-check, the campaign and the
budget check. Every run is a fresh process of an exported game."""
import argparse
import glob
import json
import os
import statistics
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import analyze  # noqa: E402

REPO_ROOT = Path(__file__).resolve().parents[2]
OUTPUT = REPO_ROOT / "artifacts/hud-comparison"
EXPORTS = OUTPUT / "exports"
BUDGETS = REPO_ROOT / "documentation/performance/budgets.json"
RUN_TIMEOUT_SECONDS = 300
LANES = ("unlimited", "presented")
BASELINE_EXPORTS = ["A", "B", "C"]
# With --extension, the exports that run where the protocol names each arm, all
# on the official release template.
EXTENSION_EXPORTS = {"A": "A-official", "B": "B-official", "C": "C-extension"}


def export_binaries(names: list[str], extension: bool) -> dict[str, str]:
    """The export that runs for each name the protocol uses."""
    return {name: EXTENSION_EXPORTS.get(name, name) if extension else name for name in names}


def campaign_exports(manifest: dict, binaries: dict[str, str]) -> dict:
    """export.py's record of each export a campaign runs, by the name the
    protocol and the campaign's attempts use."""
    missing = sorted(binary for binary in binaries.values() if binary not in manifest["exports"])
    if missing:
        raise SystemExit(f"exports.json has no {', '.join(missing)}; export them with export.py.")
    return {"exports": {name: {"export": binary, **manifest["exports"][binary]} for name, binary in binaries.items()}}


def record_exports(campaign: Path, binaries: dict[str, str], resume: bool) -> None:
    """Writes the campaign's exports.json. A resumed campaign must run the
    exports it started with."""
    manifest_file = OUTPUT / "exports.json"
    manifest = json.loads(manifest_file.read_text(encoding="utf-8")) if manifest_file.is_file() else {"exports": {}}
    recorded = campaign_exports(manifest, binaries)
    record = campaign / "exports.json"
    if resume and record.is_file() and json.loads(record.read_text(encoding="utf-8")) != recorded:
        raise SystemExit(f"The exports changed since {campaign.name} started; see {record}.")
    record.write_text(json.dumps(recorded, indent=2) + "\n", encoding="utf-8")


def parity_directory(extension: bool) -> Path:
    return OUTPUT / ("parity-extension" if extension else "parity")


def host_readings() -> dict:
    readings = {"load": Path("/proc/loadavg").read_text(encoding="utf-8").split()[0]}
    governor = Path("/sys/devices/system/cpu/cpu0/cpufreq/scaling_governor")
    if governor.is_file():
        readings["governor"] = governor.read_text(encoding="utf-8").strip()
    temperatures = [int(Path(path).read_text(encoding="utf-8")) / 1000 for path in glob.glob("/sys/class/thermal/thermal_zone*/temp")]
    if temperatures:
        readings["temperatureC"] = max(temperatures)
    return readings


# The campaign presents on the reference machine's display, with V-Sync in the
# presented lane. Off-screen outputs have no display to sync to, so their
# presented lane limits frames to PRESENTED_FPS instead: gamescope's headless
# output renders on the GPU, and Xvfb serves CI's rehearsal.
OUTPUTS = {
    "display": [],
    "gamescope": ["gamescope", "--backend", "headless", "-W", "1280", "-H", "720", "-w", "1280", "-h", "720", "-r", "60", "--"],
    "xvfb": ["xvfb-run", "-a", "-s", "-screen 0 1280x720x24 -nolisten tcp"],
}
PRESENTED_FPS = 60


def run_game(export: str, lane: str, out: Path, output: str, arguments: list[str], parity: bool = False) -> dict:
    """Runs one export with the protocol's arguments and returns its exit code,
    wall time and host readings. The wrapper's own exit code is not the
    game's, so the game writes its own."""
    out.mkdir(parents=True, exist_ok=True)
    binary = EXPORTS / export / "game.x86_64"
    driver = "wayland" if output == "display" and os.environ.get("WAYLAND_DISPLAY") else "x11"
    game = [str(binary), "--display-driver", driver, "--audio-driver", "Dummy"]
    if lane == "unlimited":
        game += ["--disable-vsync"]
    elif output != "display":
        game += ["--disable-vsync", "--max-fps", str(PRESENTED_FPS)]
    game += ["--", f"--out={out}"] + arguments + (["--parity"] if parity else [])
    exit_file = out / "exit_code"
    exit_file.unlink(missing_ok=True)
    command = OUTPUTS[output] + ["sh", "-c", '"$@"; echo $? > "$EXIT_FILE"', "sh"] + game
    host = host_readings()
    started = time.monotonic()
    try:
        completed = subprocess.run(command, cwd=binary.parent, capture_output=True, text=True, timeout=RUN_TIMEOUT_SECONDS, env={**os.environ, "EXIT_FILE": str(exit_file)})
        log = completed.stdout + completed.stderr
    except subprocess.TimeoutExpired as error:
        log = f"timed out after {RUN_TIMEOUT_SECONDS}s\n{error.stdout or ''}{error.stderr or ''}"
    (out / "output.log").write_text(log if isinstance(log, str) else log.decode(errors="replace"), encoding="utf-8")
    exit_code = int(exit_file.read_text(encoding="utf-8")) if exit_file.is_file() else 124
    return {"exitCode": exit_code, "host": host, "seconds": time.monotonic() - started}


def validity(out: Path, result: dict, protocol: dict, reference_hash: str | None) -> str:
    """Why a run is invalid, or an empty string."""
    if result["exitCode"] != 0:
        return f"exit code {result['exitCode']}"
    run_file = out / "run.json"
    if not run_file.is_file():
        return "no run.json"
    run = json.loads(run_file.read_text(encoding="utf-8"))
    if reference_hash and run["stateHash"] != reference_hash:
        return "parity hash mismatch"
    frames, _ = analyze.read_frames(out, protocol)
    if len(frames) < protocol["windowFrames"]:
        return f"{len(frames)} of {protocol['windowFrames']} window frames"
    if run["arm"] != "A" and run["latencySamples"] and run["latencyTimeouts"] / run["latencySamples"] > 0.05:
        return f"{run['latencyTimeouts']} of {run['latencySamples']} latency timeouts"
    return ""


def frame_failures(directory: Path, exports: list[str], frames: list[int]) -> tuple[dict, list[str]]:
    """Each HUD's share of differing pixels against the first HUD's at every
    checkpoint, and the frames that differ or are missing."""
    shares: dict = {}
    failures = []
    for export in exports[1:]:
        shares[export] = {}
        for frame in frames:
            captures = [directory / name / f"checkpoint-{frame}.rgb" for name in (exports[0], export)]
            if not all(capture.is_file() for capture in captures):
                failures.append(f"{export} or {exports[0]} saved no frame at checkpoint {frame}")
                continue
            share = analyze.differing_share(captures[0].read_bytes(), captures[1].read_bytes())
            shares[export][frame] = share
            if share > analyze.FRAME_TOLERANCE:
                failures.append(f"{export}'s frame at checkpoint {frame} differs from {exports[0]}'s in {share:.1%} of its pixels")
    return shares, failures


def parity(output: str, exports: list[str], extension: bool, arguments: list[str]) -> int:
    directory = parity_directory(extension)
    binaries = export_binaries(exports, extension)
    runs = {}
    for export in exports:
        result = run_game(binaries[export], "presented", directory / export, output, arguments, parity=True)
        if result["exitCode"] != 0:
            print(f"Parity run {export} failed with exit code {result['exitCode']}; see {directory / export / 'output.log'}")
            return 1
        runs[export] = json.loads((directory / export / "run.json").read_text(encoding="utf-8"))
    failures = []
    hashes = {export: run["stateHash"] for export, run in runs.items()}
    if len(set(hashes.values())) != 1:
        failures.append(f"the world's state differs between arms: {hashes}")
    with_hud = [export for export in exports if runs[export]["arm"] != "A"]
    for export in with_hud:
        for checkpoint in runs[export]["checkpoints"]:
            if not checkpoint["matched"]:
                failures.append(f"{export} at frame {checkpoint['frame']} showed {checkpoint['shown']}, not {checkpoint['expected']}")
    states = {export: [checkpoint["stateHash"] for checkpoint in runs[export]["checkpoints"]] for export in exports}
    if len({tuple(value) for value in states.values()}) != 1:
        failures.append("the world's state differs between arms at a checkpoint")
    shown = {export: [checkpoint["shown"] for checkpoint in runs[export]["checkpoints"]] for export in with_hud}
    if len({json.dumps(value, sort_keys=True) for value in shown.values()}) > 1:
        failures.append(f"{', '.join(with_hud)} showed different content at the checkpoints")
    frames, frame_differences = frame_failures(directory, with_hud, [checkpoint["frame"] for checkpoint in runs[with_hud[0]]["checkpoints"]] if with_hud else [])
    failures += frame_differences
    result = {"stateHash": hashes[exports[0]], "exports": binaries, "differingPixels": frames, "failures": failures}
    (directory / "parity.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    for failure in failures:
        print("Parity failure: " + failure)
    print("Parity passed" if not failures else "Parity failed")
    return 1 if failures else 0


def self_check(output: str, export: str) -> int:
    out = OUTPUT / ("self-check" if export == "check" else f"self-check-{export}")
    result = run_game(export, "unlimited", out, output, [])
    if result["exitCode"] != 0:
        print(f"The self-check failed with exit code {result['exitCode']}")
        return 1
    failures = analyze.self_check(json.loads((out / "probe_check.json").read_text(encoding="utf-8")))
    for failure in failures:
        print("Self-check failure: " + failure)
    print("Self-check passed" if not failures else "Self-check failed")
    return 1 if failures else 0


def reference_hash(extension: bool) -> str:
    parity_file = parity_directory(extension) / "parity.json"
    if not parity_file.is_file():
        raise SystemExit(f"Run parity{' --extension' if extension else ''} first.")
    result = json.loads(parity_file.read_text(encoding="utf-8"))
    if result["failures"]:
        raise SystemExit("Parity failed; arms that fail parity are not measured.")
    return result["stateHash"]


def run_slots(campaign: Path, lanes: tuple[str, ...], slots: list[int], protocol: dict, output: str, control: bool, resume: bool, extension: bool) -> list[dict]:
    """Runs the slots, redoing invalid runs in place, and records every attempt.
    Attempts name each export as the protocol does."""
    attempts_file = campaign / "attempts.json"
    attempts = json.loads(attempts_file.read_text(encoding="utf-8")) if resume and attempts_file.is_file() else []
    done = {(attempt["lane"], attempt["slot"], attempt["export"]) for attempt in attempts if attempt["valid"] or attempt["attempt"] > protocol["redoPerRun"]}
    expected_hash = reference_hash(extension)
    exports = protocol.get("exports", BASELINE_EXPORTS)
    measured = exports + (["A-control"] if control else [])
    binaries = export_binaries(measured, extension)
    arguments = protocol.get("arguments", [])
    record_exports(campaign, binaries, resume)
    for lane in lanes:
        if not any((lane, slot, export) not in done for slot in slots for export in exports):
            continue
        for export in measured:
            for warmup in range(protocol["warmupRunsPerArm"]):
                run_game(binaries[export], lane, campaign / lane / "warmup" / f"{export}-{warmup}", output, arguments)
        for slot in slots:
            order = list(protocol["slots"][slot % len(protocol["slots"])]) + (["A-control"] if control else [])
            for export in order:
                if (lane, slot, export) in done:
                    continue
                for attempt in range(1, protocol["redoPerRun"] + 2):
                    directory = f"{lane}/slot{slot:02d}/{export}-attempt{attempt}"
                    result = run_game(binaries[export], lane, campaign / directory, output, arguments)
                    reason = validity(campaign / directory, result, protocol, expected_hash)
                    attempts.append({"lane": lane, "slot": slot, "export": export, "attempt": attempt, "dir": directory, "valid": not reason, "reason": reason, **result})
                    attempts_file.write_text(json.dumps(attempts, indent=2) + "\n", encoding="utf-8")
                    print(f"{lane} slot {slot} {export} attempt {attempt}: {'valid' if not reason else reason}", flush=True)
                    if not reason:
                        break
    return attempts


def campaign_command(arguments: argparse.Namespace, protocol: dict) -> int:
    campaign = OUTPUT / "campaigns" / arguments.name
    campaign.mkdir(parents=True, exist_ok=True)
    lanes = LANES if arguments.lane == "both" else (arguments.lane,)
    slots = list(range(arguments.slots if arguments.slots else len(protocol["slots"])))
    control = not arguments.no_control and not arguments.extension
    run_slots(campaign, lanes, slots, protocol, arguments.output, control, arguments.resume, arguments.extension)
    return 0


def check_budgets(arguments: argparse.Namespace, protocol: dict) -> int:
    budget = json.loads(BUDGETS.read_text(encoding="utf-8"))
    slots_per_check = budget["slotsPerCheck"]
    failing: set[str] | None = None
    for round_index in range(2):
        check = OUTPUT / "checks" / f"{time.strftime('%Y%m%d-%H%M%S')}-{round_index + 1}"
        check.mkdir(parents=True)
        slots = list(range(round_index * slots_per_check, (round_index + 1) * slots_per_check))
        run_slots(check, LANES, slots, protocol, arguments.output, False, False, arguments.extension)
        campaign = analyze.load_campaign(check, protocol)
        quantities = analyze.budget_quantities(campaign["measures"]["unlimited"], campaign["measures"]["presented"])
        exceeded = analyze.check_against(quantities, budget)
        medians = {name: (max(values.values()) if name == "M13" else statistics.median(values.values())) for name, values in quantities.items() if values}
        print(json.dumps({"round": round_index + 1, "medians": medians, "budgets": budget["budgets"], "exceeded": exceeded}, indent=2))
        verdict, failing = analyze.check_round(quantities, budget, failing)
        if verdict == "passed":
            print("Budget check passed")
            return 0
        if verdict != "repeat":
            print(f"Budget check failed: {verdict}: " + ", ".join(sorted(failing)))
            return 1
    print("Budget check failed: over budget in both rounds: " + ", ".join(sorted(failing)))
    return 1


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", choices=sorted(OUTPUTS), default="display", help="where games render")
    parser.add_argument("--protocol", type=Path, default=analyze.PROTOCOL)
    parser.add_argument("--extension", action="store_true",
                        help=f"run {', '.join(EXTENSION_EXPORTS.values())} where the protocol names {', '.join(EXTENSION_EXPORTS)}, with no control")
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("parity", help="run every arm once with --parity in the presented lane")
    self_check_command = commands.add_parser("self-check", help="check that the probe measures main-thread work")
    self_check_command.add_argument("--export", default="check", help="the self-check export to run")
    campaign = commands.add_parser("campaign", help="run the protocol's slots")
    campaign.add_argument("name")
    campaign.add_argument("--lane", choices=LANES + ("both",), default="both")
    campaign.add_argument("--resume", action="store_true")
    campaign.add_argument("--no-control", action="store_true", help="skip arm A on the control template, as --extension does")
    campaign.add_argument("--slots", type=int, help="run only the first N slots, as CI's rehearsal does")
    commands.add_parser("check-budgets", help="run four slots of both lanes against the budgets")
    arguments = parser.parse_args(argv)
    protocol = json.loads(arguments.protocol.read_text(encoding="utf-8"))
    if arguments.command == "parity":
        return parity(arguments.output, protocol.get("exports", BASELINE_EXPORTS), arguments.extension, protocol.get("arguments", []))
    if arguments.command == "self-check":
        return self_check(arguments.output, arguments.export)
    if arguments.command == "campaign":
        return campaign_command(arguments, protocol)
    return check_budgets(arguments, protocol)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
