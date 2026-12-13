#!/usr/bin/env python3
"""Unit tests for .github/scripts/update_changes.py."""

from __future__ import annotations

import json
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import update_changes as uc  # noqa: E402

SAMPLE_CHANGES = """\
# CHANGES.md: work tracker

Custom preamble line.

## Active version

| Version | Issue | Branch | PR |
|---|---|---|---|
| **v5.1.0** (in progress; newest folder on `main` is `v5.0.0`) | [#32](https://github.com/stanuke/CS36-Class/issues/32) | `feat/32-learnable-skills` | [#42](https://github.com/stanuke/CS36-Class/pull/42) (open) |

## Releases

| Version | Release | Date | PRs in it |
|---|---|---|---|
| v5.0.0 | [v5.0.0](https://github.com/stanuke/CS36-Class/releases/tag/v5.0.0) | 2026-12-13 | [#39](https://github.com/stanuke/CS36-Class/pull/39) |

Versions before v3.0.0 have no release (see CHANGELOG.md).

## Changes (newest first)

"Release" is the release that contains the change; "—" means none.

| Date | Release | Branch | Issue | PR | Status | Summary |
|---|---|---|---|---|---|---|
| 2026-12-13 | v5.1.0 (on merge) | `feat/32-learnable-skills` | [#32](https://github.com/stanuke/CS36-Class/issues/32) | [#42](https://github.com/stanuke/CS36-Class/pull/42) | open | Curated summary for skills |
| 2026-12-13 | — | `docs/notes` | none | [#41](https://github.com/stanuke/CS36-Class/pull/41) | open | Curated notes summary |
| 2026-12-13 | v5.0.0 | `feat/31-turn-based-combat` | [#31](https://github.com/stanuke/CS36-Class/issues/31) | [#39](https://github.com/stanuke/CS36-Class/pull/39) | merged | Curated summary for v5.0.0 |

## Open issues

All are sub-issues of epic [#36](https://github.com/stanuke/CS36-Class/issues/36), done in this order.
Versions are planned (MAJOR for #31, MINOR for the rest, per each issue), not final.

| Issue | Title | Depends on | Planned version |
|---|---|---|---|
| [#32](https://github.com/stanuke/CS36-Class/issues/32) | Learnable skills | #31 | v5.1.0 |
| [#33](https://github.com/stanuke/CS36-Class/issues/33) | XP bar and profiles | #32 | v5.2.0 |
"""


class UpdateChangesTests(unittest.TestCase):
    def test_semver_ordering(self) -> None:
        versions = ["v5.1.0", "v3.2.0", "v3.2.0-chaos", "v3.0.0", "v10.0.0"]
        ordered = sorted(versions, key=uc.parse_version)
        self.assertEqual(
            ordered, ["v3.0.0", "v3.2.0-chaos", "v3.2.0", "v5.1.0", "v10.0.0"]
        )

    def test_split_md_row_preserves_escaped_pipes(self) -> None:
        row = r"| 2026-12-13 | — | `fix/1` | none | [#1](url) | open | a \| b |"
        cells = uc.split_md_row(row)
        self.assertEqual(len(cells), 7)
        self.assertEqual(cells[6], r"a \| b")

    def test_updates_statuses_releases_issues_and_preserves_summaries(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            tmp_path = Path(tmp)
            changes_path = tmp_path / "CHANGES.md"
            changes_path.write_text(SAMPLE_CHANGES, encoding="utf-8")

            fixture = {
                "version_folders": ["v5.0.0", "v5.1.0"],
                "releases": [
                    {
                        "tag_name": "v5.0.0",
                        "published_at": "2026-12-13T20:00:00Z",
                        "created_at": "2026-12-13T20:00:00Z",
                        "prerelease": False,
                        "draft": False,
                        "html_url": "https://github.com/stanuke/CS36-Class/releases/tag/v5.0.0",
                    },
                    {
                        "tag_name": "v5.1.0",
                        "published_at": "2026-12-14T12:00:00Z",
                        "created_at": "2026-12-14T12:00:00Z",
                        "prerelease": False,
                        "draft": False,
                        "html_url": "https://github.com/stanuke/CS36-Class/releases/tag/v5.1.0",
                    },
                ],
                "issues": [
                    {
                        "number": 31,
                        "title": "Turn-based combat",
                        "state": "CLOSED",
                        "url": "https://github.com/stanuke/CS36-Class/issues/31",
                        "body": "",
                    },
                    {
                        "number": 32,
                        "title": "Learnable skills",
                        "state": "CLOSED",
                        "url": "https://github.com/stanuke/CS36-Class/issues/32",
                        "body": "",
                    },
                    {
                        "number": 33,
                        "title": "XP bar, levels and saved character profiles",
                        "state": "OPEN",
                        "url": "https://github.com/stanuke/CS36-Class/issues/33",
                        "body": "Depends on #32. Proposed version: next MINOR.",
                    },
                    {
                        "number": 36,
                        "title": "Epic: game UI overhaul",
                        "state": "OPEN",
                        "url": "https://github.com/stanuke/CS36-Class/issues/36",
                        "body": "",
                    },
                    {
                        "number": 44,
                        "title": "Fix pipe | crash in log parser",
                        "state": "OPEN",
                        "url": "https://github.com/stanuke/CS36-Class/issues/44",
                        "body": "Depends on #33. Proposed version: PATCH.",
                    },
                ],
                "prs": [
                    {
                        "number": 39,
                        "title": "v5.0.0: turn-based combat",
                        "state": "MERGED",
                        "headRefName": "feat/31-turn-based-combat",
                        "createdAt": "2026-12-13T19:00:00Z",
                        "mergedAt": "2026-12-13T19:50:00Z",
                        "closedAt": "2026-12-13T19:50:00Z",
                        "url": "https://github.com/stanuke/CS36-Class/pull/39",
                        "body": "Closes #31 (part of #36)",
                    },
                    {
                        "number": 41,
                        "title": "Docs update",
                        "state": "CLOSED",
                        "headRefName": "docs/notes",
                        "createdAt": "2026-12-13T21:00:00Z",
                        "mergedAt": None,
                        "closedAt": "2026-12-14T09:00:00Z",
                        "url": "https://github.com/stanuke/CS36-Class/pull/41",
                        "body": "No issue",
                    },
                    {
                        "number": 42,
                        "title": "v5.1.0: learnable skills",
                        "state": "MERGED",
                        "headRefName": "feat/32-learnable-skills",
                        "createdAt": "2026-12-13T22:00:00Z",
                        "mergedAt": "2026-12-14T11:55:00Z",
                        "closedAt": "2026-12-14T11:55:00Z",
                        "url": "https://github.com/stanuke/CS36-Class/pull/42",
                        "body": "Closes #32",
                    },
                    {
                        "number": 43,
                        "title": "Add XP bar and level profiles (#33)",
                        "state": "OPEN",
                        "headRefName": "feat/33-xp-bar",
                        "createdAt": "2026-12-14T13:00:00Z",
                        "mergedAt": None,
                        "closedAt": None,
                        "url": "https://github.com/stanuke/CS36-Class/pull/43",
                        "body": "Closes #33 (part of #36)",
                    },
                ],
            }

            fixture_path = tmp_path / "fixture.json"
            fixture_path.write_text(json.dumps(fixture), encoding="utf-8")

            # First --check should return 1 (stale)
            self.assertEqual(
                uc.main(
                    [
                        "--changes-file",
                        str(changes_path),
                        "--input-json",
                        str(fixture_path),
                        "--repo",
                        "stanuke/CS36-Class",
                        "--check",
                    ]
                ),
                1,
            )

            # Apply update
            self.assertEqual(
                uc.main(
                    [
                        "--changes-file",
                        str(changes_path),
                        "--input-json",
                        str(fixture_path),
                        "--repo",
                        "stanuke/CS36-Class",
                    ]
                ),
                0,
            )

            updated = changes_path.read_text(encoding="utf-8")

            # Preamble preserved
            self.assertIn("Custom preamble line.", updated)

            # Active version switched to v5.2.0 (in progress via #43 linked to #33)
            self.assertIn(
                "| **v5.2.0** (in progress; newest folder on `main` is `v5.1.0`) | "
                "[#33](https://github.com/stanuke/CS36-Class/issues/33) | "
                "`feat/33-xp-bar` | [#43](https://github.com/stanuke/CS36-Class/pull/43) (open) |",
                updated,
            )

            # Release v5.1.0 added
            self.assertIn(
                "| v5.1.0 | [v5.1.0](https://github.com/stanuke/CS36-Class/releases/tag/v5.1.0) | "
                "2026-12-14 | [#42](https://github.com/stanuke/CS36-Class/pull/42) |",
                updated,
            )

            # Curated summaries preserved; statuses updated
            self.assertIn("| open | Add XP bar and level profiles |", updated)
            self.assertIn("| v5.1.0 | `feat/32-learnable-skills` | [#32](https://github.com/stanuke/CS36-Class/issues/32) | [#42](https://github.com/stanuke/CS36-Class/pull/42) | merged | Curated summary for skills |", updated)
            self.assertIn("| 2026-12-14 | — | `docs/notes` | none | [#41](https://github.com/stanuke/CS36-Class/pull/41) | closed unmerged | Curated notes summary |", updated)

            # Closed #32 removed; #33 preserved; #36 skipped; new #44 added with escaped pipe
            self.assertNotIn("| [#32](", updated.split("## Open issues")[1])
            self.assertNotIn("| [#36](", updated.split("## Open issues")[1])
            self.assertIn(
                "| [#33](https://github.com/stanuke/CS36-Class/issues/33) | "
                "XP bar, levels and saved character profiles | #32 | v5.2.0 |",
                updated,
            )
            self.assertIn(
                r"| [#44](https://github.com/stanuke/CS36-Class/issues/44) | Fix pipe \| crash in log parser | #33 | next PATCH |",
                updated,
            )

            # Second --check must return 0 (idempotent)
            self.assertEqual(
                uc.main(
                    [
                        "--changes-file",
                        str(changes_path),
                        "--input-json",
                        str(fixture_path),
                        "--repo",
                        "stanuke/CS36-Class",
                        "--check",
                    ]
                ),
                0,
            )

    def test_active_version_when_no_open_version_pr(self) -> None:
        parsed = uc.parse_existing_changes(Path("/nonexistent/CHANGES.md"))
        data = {
            "releases": [
                {
                    "tag_name": "v5.2.0-chaos",
                    "published_at": "2026-12-15T10:00:00Z",
                    "created_at": "2026-12-15T10:00:00Z",
                    "prerelease": True,
                    "draft": False,
                    "html_url": "https://github.com/stanuke/CS36-Class/releases/tag/v5.2.0-chaos",
                }
            ],
            "issues": [],
            "prs": [
                {
                    "number": 50,
                    "title": "v5.2.0-chaos: chaotic mode",
                    "state": "MERGED",
                    "headRefName": "feat/chaos",
                    "createdAt": "2026-12-15T08:00:00Z",
                    "mergedAt": "2026-12-15T09:50:00Z",
                    "closedAt": "2026-12-15T09:50:00Z",
                    "url": "https://github.com/stanuke/CS36-Class/pull/50",
                    "body": "",
                }
            ],
        }
        md = uc.generate_changes_md(parsed, data, "stanuke/CS36-Class", ["v5.2.0-chaos"], None)
        self.assertIn(
            "| **v5.2.0-chaos** (current on `main`) | — | `feat/chaos` | [#50](https://github.com/stanuke/CS36-Class/pull/50) (merged) |",
            md,
        )
        self.assertIn("v5.2.0-chaos (pre-release)", md)
        self.assertIn("| — | _None open_ | — | — |", md)


if __name__ == "__main__":
    unittest.main()
