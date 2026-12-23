#!/usr/bin/env python3
"""Checks what a screen reader reads from React Native's components on Linux.

Runs tests/view-text's accessibility gallery in the official Godot editor's
binary with the GDExtension, reads the tree that AccessKit publishes to AT-SPI,
presses buttons in it as a screen reader does, and compares the tree before and
after with tests/view-text/smoke/accessibility/expected_trees.json.
--update writes that file instead.

Needs the extension's editor library, tests/view-text's bundle and import, which
scripts/run_smoke_tests.py leaves behind, and the system Python with AT-SPI's
bindings (apt install at-spi2-core dbus gir1.2-atspi-2.0 python3-gi). It starts
Xvfb unless COMPONENT_DISPLAY_READY=1 says a display is ready, and always uses a
D-Bus session, runtime directory and settings of its own.
"""
import argparse
import difflib
import json
import os
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

from godot_release import release_editor

REPO_ROOT = Path(__file__).resolve().parents[1]
PROJECT = REPO_ROOT / "tests/view-text"
EXPECTED = PROJECT / "smoke/accessibility/expected_trees.json"
LOG = REPO_ROOT / "artifacts/smoke-logs/accessibility.log"
WAIT_SECONDS = 15
# How long an unknown tree has to stay the same before --update writes it.
SETTLED_SECONDS = 3
# States that depend on the window or that nearly every element has.
COMMON_STATES = {"active", "enabled", "focusable", "focused", "sensitive", "showing", "visible"}
# AT-SPI 2.53 renamed the role.
ROLE_NAMES = {"push button": "button"}
PRESSED = ["Update", "Amount", "Activating", "Ungroup", "Open"]
ANNOUNCING = "Announce"
ANNOUNCEMENT = "Saved"


# Only the accessibility bus starts on demand, not the desktop's portals, which
# Godot also asks for.
BUS_CONFIG = """<busconfig>
  <type>session</type>
  <listen>unix:dir={directory}</listen>
  <servicedir>{directory}/services</servicedir>
  <policy context="default">
    <allow send_destination="*" eavesdrop="true"/>
    <allow eavesdrop="true"/>
    <allow own="*"/>
  </policy>
</busconfig>
"""
ACCESSIBILITY_SERVICE = Path("/usr/share/dbus-1/services/org.a11y.Bus.service")


def start_session(arguments: list[str]) -> int:
    with tempfile.TemporaryDirectory(prefix="rn-a11y-") as directory:
        services = Path(directory, "services")
        services.mkdir()
        shutil.copy2(ACCESSIBILITY_SERVICE, services)
        bus_config = Path(directory, "bus.conf")
        bus_config.write_text(BUS_CONFIG.format(directory=directory), encoding="utf-8")
        command = ["dbus-run-session", "--config-file", str(bus_config), "--", sys.executable, __file__, "--in-session", *arguments]
        if os.environ.get("COMPONENT_DISPLAY_READY") != "1":
            command = ["xvfb-run", "-a", "-s", "-screen 0 1280x960x24 -nolisten tcp", *command]
        # The accessibility bus otherwise shares its socket with the desktop's
        # and saves the switch that turns it on in the user's settings.
        environment = {
            **os.environ,
            "LIBGL_ALWAYS_SOFTWARE": "1",
            "XDG_RUNTIME_DIR": directory,
            "XDG_CONFIG_HOME": directory,
            "GSETTINGS_BACKEND": "memory",
            "ATSPI_DBUS_IMPLEMENTATION": "dbus-daemon",
        }
        return subprocess.run(command, env=environment).returncode


class Tree:
    def __init__(self) -> None:
        import gi

        gi.require_version("Atspi", "2.0")
        from gi.repository import Atspi, Gio, GLib

        self.atspi = Atspi
        enable = GLib.Variant("(ssv)", ("org.a11y.Status", "IsEnabled", GLib.Variant("b", True)))
        bus = Gio.bus_get_sync(Gio.BusType.SESSION)
        bus.call_sync("org.a11y.Bus", "/org/a11y/bus", "org.freedesktop.DBus.Properties", "Set", enable, None, 0, 10000, None)
        self.announcements: list[str] = []
        self.listener = Atspi.EventListener.new(lambda event: self.announcements.append(event.any_data))
        self.listener.register("object:announcement")
        self.context = GLib.MainContext.default()

    def elements(self) -> list:
        """The outermost elements in the game's window."""
        desktop = self.atspi.get_desktop(0)
        for application in self.children(desktop):
            for window in self.children(application):
                return self.children(window)
        return []

    def children(self, element) -> list:
        element.clear_cache_single()
        found = [element.get_child_at_index(i) for i in range(element.get_child_count())]
        return [child for child in found if child]

    def describe(self, element) -> dict:
        # AccessKit answers for a described role only with its description.
        extended = element.get_role() == self.atspi.Role.EXTENDED
        role = element.get_localized_role_name() if extended else element.get_role_name()
        described = {"role": ROLE_NAMES.get(role, role), "name": element.get_name()}
        if element.get_description():
            described["description"] = element.get_description()
        states = {state.value_nick for state in element.get_state_set().get_states()}
        named = sorted(states - COMMON_STATES) + ([] if "sensitive" in states else ["disabled"])
        if named:
            described["states"] = named
        if value := element.get_value_iface():
            described["value"] = [value.get_minimum_value(), value.get_maximum_value(), value.get_current_value()]
        if text := element.get_text_iface():
            described["text"] = self.atspi.Text.get_text(text, 0, -1)
            if self.atspi.Text.get_n_selections(text):
                selection = self.atspi.Text.get_selection(text, 0)
                described["selected"] = described["text"][selection.start_offset : selection.end_offset]
        if element.get_action_iface():
            described["clickable"] = True
        if children := self.describe_all(self.children(element)):
            described["children"] = children
        return described

    def describe_all(self, elements: list) -> list[dict]:
        described = []
        for element in elements:
            # AccessKit leaves out containers without a role, except the focused one.
            if element.get_role() == self.atspi.Role.SECTION and not element.get_name():
                described += self.describe_all(self.children(element))
            else:
                described.append(self.describe(element))
        return described

    def read(self) -> list[dict]:
        from gi.repository import GLib

        while self.context.iteration(False):
            pass
        try:
            return self.describe_all(self.elements())
        except GLib.Error:  # An element left the tree while it was read.
            return []

    def press(self, name: str) -> None:
        pending = self.elements()
        while pending:
            element = pending.pop()
            if element.get_name() == name:
                element.get_action_iface().do_action(0)
                return
            pending += self.children(element)
        sys.exit(f"The tree has no element named {name}")


def wait_for_tree(tree: Tree, expected: list[dict] | None) -> list[dict]:
    """Reads the tree until it is the expected one, or stays the same when none is expected."""
    deadline = time.monotonic() + WAIT_SECONDS
    read: list[dict] = []
    changed = time.monotonic()
    while time.monotonic() < deadline:
        latest = tree.read()
        if latest != read:
            read = latest
            changed = time.monotonic()
        if read and (read == expected or (expected is None and time.monotonic() - changed > SETTLED_SECONDS)):
            break
        time.sleep(0.3)
    return read


def report_difference(name: str, expected: list[dict], read: list[dict]) -> bool:
    if read == expected:
        print(f"The tree {name} has what {EXPECTED.relative_to(REPO_ROOT)} expects.")
        return False
    lines = [json.dumps(tree, indent=1, ensure_ascii=False).splitlines() for tree in (expected, read)]
    print("\n".join(difflib.unified_diff(*lines, f"expected {name}", f"read {name}", lineterm="", n=6)))
    return True


def check(update: bool) -> int:
    expected = {} if update else json.loads(EXPECTED.read_text(encoding="utf-8"))
    LOG.parent.mkdir(parents=True, exist_ok=True)
    tree = Tree()
    command = [str(release_editor()), "--path", str(PROJECT), "--display-driver", "x11", "--rendering-method", "gl_compatibility", "--rendering-driver", "opengl3"]
    command += ["--audio-driver", "Dummy", "--max-fps", "30", "--accessibility", "always", "res://smoke/accessibility/Accessibility.tscn"]
    with LOG.open("w", encoding="utf-8") as log:
        game = subprocess.Popen(command, stdout=log, stderr=subprocess.STDOUT)
        try:
            read = {"before": wait_for_tree(tree, expected.get("before"))}
            for name in PRESSED:
                tree.press(name)
            read["after"] = wait_for_tree(tree, expected.get("after"))
            tree.press(ANNOUNCING)
            deadline = time.monotonic() + WAIT_SECONDS
            while ANNOUNCEMENT not in tree.announcements and time.monotonic() < deadline:
                tree.read()
        finally:
            game.kill()
            game.wait()
    if update:
        EXPECTED.write_text(json.dumps(read, indent=1, ensure_ascii=False) + "\n", encoding="utf-8")
        return 0
    failed = any([report_difference(name, expected[name], read[name]) for name in read])
    if ANNOUNCEMENT not in tree.announcements:
        print(f"announceForAccessibility sent {tree.announcements} instead of {ANNOUNCEMENT}")
        failed = True
    if errors := [line for line in LOG.read_text(encoding="utf-8").splitlines() if "ERROR:" in line]:
        print("\n".join(errors))
        failed = True
    return 1 if failed else 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--update", action="store_true", help="write the expected trees from what this run reads")
    parser.add_argument("--in-session", action="store_true", help=argparse.SUPPRESS)
    arguments = parser.parse_args()
    if arguments.in_session:
        return check(arguments.update)
    installer = ["node", str(REPO_ROOT / "scripts/install_extension.cjs"), str(PROJECT)]
    subprocess.run(installer, check=True)
    try:
        return start_session(["--update"] if arguments.update else [])
    finally:
        subprocess.run([*installer, "--uninstall"], check=True)


if __name__ == "__main__":
    sys.exit(main())
