#!/usr/bin/env python3
import re
import sys
from collections import Counter
from dataclasses import dataclass
from pathlib import Path


REPO_ROOT = Path(__file__).resolve().parents[1]
TEST_IDS = "test-coverage.md"
LIMITATIONS = "../limitations.md"
INDEX = "README.md"
TESTED = ("supported", "adapted for Godot")
STATUSES = (*TESTED, "unsupported by design", "pending")
LINK = re.compile(r"\[([^\]]+)\]\(([^)\s]+)\)")


@dataclass(frozen=True)
class Row:
    file: str
    line: int
    cells: dict[str, str]

    def __str__(self) -> str:
        return f"{self.file}:{self.line}: {self.cells['ID']}"


def read_rows(directory: Path, name: str) -> list[Row]:
    """The rows of every table that has an ID column."""
    rows = []
    header: list[str] = []
    for number, line in enumerate((directory / name).read_text(encoding="utf-8").splitlines(), 1):
        if not line.startswith("|"):
            header = []
            continue
        cells = [cell.strip() for cell in re.split(r"(?<!\\)\|", line)[1:-1]]
        if not header:
            header = cells
        elif "ID" in header and set(line) - set("|-: "):
            rows.append(Row(name, number, dict(zip(header, cells))))
    return rows


def anchor(heading: str) -> str:
    return re.sub(r"[^\w\- ]", "", heading.lower()).strip().replace(" ", "-")


def anchors(page: Path) -> set[str]:
    return {anchor(line.lstrip("#")) for line in page.read_text(encoding="utf-8").splitlines() if re.match(r"#{2,} ", line)}


def check_row(directory: Path, row: Row, test_ids: set[str], limitations: set[str]) -> list[str]:
    status = row.cells["Status"]
    if status not in STATUSES:
        return [f"{row}: the status {status!r} is not one of {', '.join(STATUSES)}"]
    problems = []
    if status == "pending" and not any(target in limitations for _, target in LINK.findall(row.cells["Behavior / limitations"])):
        problems.append(f"{row}: pending without a link to an entry of {LIMITATIONS}")
    evidence = LINK.findall(row.cells["Test evidence"])
    if status in TESTED and not evidence:
        problems.append(f"{row}: {status} without a link to its test evidence")
    for label, target in evidence:
        if target == TEST_IDS and label not in test_ids:
            problems.append(f"{row}: {label} is not a test ID of {TEST_IDS}")
    return problems


def missing_links(directory: Path, row: Row) -> list[str]:
    targets = [target for cell in row.cells.values() for _, target in LINK.findall(cell)]
    return [f"{row}: {target} does not exist" for target in targets if "://" not in target and not (directory / target.split("#")[0]).exists()]


def matrices(directory: Path) -> list[str]:
    return sorted(page.name for page in directory.glob("*.md") if page.name not in (TEST_IDS, INDEX))


def totals_table(rows: list[Row]) -> str:
    counts = {name: Counter(row.cells["Status"] for row in rows if row.file == name) for name in dict.fromkeys(row.file for row in rows)}
    lines = [f"| Matrix | {' | '.join(STATUSES)} |", "|---" * (len(STATUSES) + 1) + "|"]
    for name, count in counts.items():
        lines.append(f"| [{name.removesuffix('.md')}]({name}) | {' | '.join(str(count[status]) for status in STATUSES)} |")
    return "\n".join(lines)


def check(directory: Path) -> tuple[list[str], str]:
    rows = [row for name in matrices(directory) for row in read_rows(directory, name)]
    tests = read_rows(directory, TEST_IDS)
    test_ids = {row.cells["ID"] for row in tests}
    limitations = {f"{LIMITATIONS}#{entry}" for entry in anchors(directory / LIMITATIONS)}
    problems = [problem for row in rows for problem in check_row(directory, row, test_ids, limitations)]
    problems += [problem for row in rows + tests for problem in missing_links(directory, row)]
    ids = Counter(row.cells["ID"] for row in rows)
    problems += [f"{row}: the ID is used more than once" for row in rows if ids[row.cells["ID"]] > 1]
    totals = totals_table(rows)
    if totals not in (directory / INDEX).read_text(encoding="utf-8"):
        problems.append(f"{INDEX}: the totals differ from the matrices; replace them with the table printed here")
    return problems, totals


def main() -> int:
    problems, totals = check(REPO_ROOT / "documentation/compatibility")
    print(totals)
    for problem in problems:
        print(problem, file=sys.stderr)
    return 1 if problems else 0


if __name__ == "__main__":
    raise SystemExit(main())
