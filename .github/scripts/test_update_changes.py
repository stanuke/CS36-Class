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

            # Closed #32 removed; stale intro (names closed #31) replaced; #44 added with escaped pipe
            open_section = updated.split("## Open issues")[1]
            self.assertNotIn("| [#32](", open_section)
            self.assertIn(uc.GENERATED_OPEN_INTRO, open_section)
            self.assertNotIn("MAJOR for #31", open_section)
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
            "| **v5.2.0-chaos** (newest folder on `main`) | — | `feat/chaos` | [#50](https://github.com/stanuke/CS36-Class/pull/50) (merged) |",
            md,
        )
        self.assertIn("v5.2.0-chaos (pre-release)", md)
        self.assertTrue(md.endswith("## Open issues\n\nNone open.\n"))


# --- Curated-content rules (fixture mirrors the real v5.4.0 tracker) ---------

URL = "https://github.com/stanuke/CS36-Class"

CURATED = f"""\
# CHANGES.md: work tracker

Preamble.

## Active version

| Version | Issue | Branch | PR |
|---|---|---|---|
| **v5.4.0** (newest folder on `main`; released, Latest) | [#35]({URL}/issues/35) | `feat/35-gear-slots` | [#48]({URL}/pull/48) (merged) |
| next version | none planned: no open issues; epic [#36]({URL}/issues/36) closed | — | — |

## Releases

| Version | Release | Date | PRs in it |
|---|---|---|---|
| v5.4.0 | [v5.4.0]({URL}/releases/tag/v5.4.0) | 2026-12-13 | [#48]({URL}/pull/48) |

Versions before v3.0.0 have no release (see CHANGELOG.md).

## Changes (newest first)

Hand note about #50.

"Release" is the release that contains the change; "—" means none.

| Date | Release | Branch | Issue | PR | Status | Summary |
|---|---|---|---|---|---|---|
| 2026-12-13 | — | `ci/auto-changes-tracker` | none | [#44]({URL}/pull/44) | open (awaiting user review) | Curated #44 summary |
| 2026-12-13 | v5.4.0 | `feat/35-gear-slots` | [#35]({URL}/issues/35) | [#48]({URL}/pull/48) | merged | Curated gear summary |
| 2026-12-13 | — | `docs/changes-tracker` | none | [#38]({URL}/pull/38) | merged | Curated #38 |
| 2026-12-13 | — | `feat/31-turn-based-combat` | none | [#39]({URL}/pull/39) | merged | Curated #39 |

## Open issues

None. Epic [#36]({URL}/issues/36) and its sub-issues are closed.

## Notes

Keep me.
"""


def pr(num, title, state, branch, at, body=""):
    """Minimal gh-style PR record."""
    return {
        "number": num, "title": title, "state": state, "headRefName": branch,
        "createdAt": at, "mergedAt": at if state == "MERGED" else None,
        "closedAt": at if state != "OPEN" else None, "url": f"{URL}/pull/{num}", "body": body,
    }


def issue(num, state, title="t", body=""):
    return {"number": num, "title": title, "state": state, "url": f"{URL}/issues/{num}", "body": body}


def live_data(**extra):
    data = {
        "version_folders": ["v5.4.0"],
        "pr_release_map": {"48": "v5.4.0"},
        "releases": [{"tag_name": "v5.4.0", "published_at": "2026-12-13T23:40:00Z",
                      "html_url": f"{URL}/releases/tag/v5.4.0"}],
        "issues": [issue(35, "CLOSED"), issue(36, "CLOSED")],
        "prs": [
            pr(38, "Add tracker", "MERGED", "docs/changes-tracker", "2026-12-13T19:00:00Z"),  # listed above #39 on purpose
            pr(39, "v5.0.0: combat", "MERGED", "feat/31-turn-based-combat", "2026-12-13T20:00:00Z"),
            pr(44, "CI: automate tracker", "OPEN", "ci/auto-changes-tracker", "2026-12-13T10:00:00Z"),
            pr(48, "v5.4.0: gear slots (#35)", "MERGED", "feat/35-gear-slots", "2026-12-13T23:39:00Z",
               "Closes #35"),
        ],
    }
    for key, value in extra.items():
        data[key] = data[key] + value if isinstance(value, list) else value
    return data


def gen(text, data):
    return uc.generate_changes_md(uc.parse_changes_text(text), data, "stanuke/CS36-Class",
                                  data["version_folders"], None)


class CuratedContentTests(unittest.TestCase):
    def test_unchanged_facts_keep_curated_text_exactly(self) -> None:
        self.assertEqual(gen(CURATED, live_data()), CURATED)

    def test_new_pr_row_uses_title_without_issue_tag(self) -> None:
        out = gen(CURATED, live_data(prs=[pr(50, "Credit agents (#12)", "MERGED", "docs/x",
                                             "2026-12-14T01:00:00Z")]))
        self.assertIn(f"| [#50]({URL}/pull/50) | merged | Credit agents |", out)
        rows = [l for l in out.splitlines() if l.startswith("| 2026")]
        self.assertIn("[#50]", rows[0])  # newest date on top
        self.assertEqual(gen(out, live_data(prs=[pr(50, "Credit agents (#12)", "MERGED", "docs/x",
                                                    "2026-12-14T01:00:00Z")])), out)

    def test_status_note_dropped_only_when_state_changes(self) -> None:
        data = live_data()
        data["prs"][2] = pr(44, "CI: automate tracker", "MERGED", "ci/auto-changes-tracker",
                            "2026-12-13T23:50:00Z")
        out = gen(CURATED, data)
        self.assertIn(f"| [#44]({URL}/pull/44) | merged | Curated #44 summary |", out)
        self.assertNotIn("awaiting user review", out)

    def test_bot_prs_are_excluded(self) -> None:
        out = gen(CURATED, live_data(prs=[pr(60, "maintain(changes-tracker): x", "MERGED",
                                             "maintain/changes-tracker", "2026-12-14T00:00:00Z")]),)
        self.assertNotIn("[#60]", out)

    def test_new_version_replaces_active_row_and_drops_stale_extra(self) -> None:
        data = live_data(version_folders=["v5.4.0", "v5.5.0"])
        data["prs"].append(pr(53, "v5.5.0: pets (#54)", "MERGED", "feat/54-pets", "2026-12-15T00:00:00Z",
                              "Closes #54"))
        data["issues"].append(issue(54, "CLOSED"))
        out = gen(CURATED, data)
        self.assertIn(f"| **v5.5.0** (newest folder on `main`) | [#54]({URL}/issues/54) | "
                      f"`feat/54-pets` | [#53]({URL}/pull/53) (merged) |", out)
        self.assertNotIn("next version", out)  # it names closed epic #36

    def test_open_issues_table_with_generated_intro(self) -> None:
        data = live_data(issues=[issue(70, "OPEN", "Pets", "Depends on #54. Planned version: v5.5.0")])
        out = gen(CURATED, data)
        section = out.split("## Open issues")[1]
        self.assertIn(uc.GENERATED_OPEN_INTRO, section)
        self.assertIn(f"| [#70]({URL}/issues/70) | Pets | #54 | v5.5.0 |", section)
        self.assertNotIn("None.", section)
        self.assertEqual(gen(out, data), out)  # idempotent

    def test_all_closed_gives_none_open(self) -> None:
        stale = CURATED.replace(
            f"None. Epic [#36]({URL}/issues/36) and its sub-issues are closed.",
            "Sub-issues of #36 (#31 is closed).\n\n| Issue | Title | Depends on | Planned version |\n"
            f"|---|---|---|---|\n| [#35]({URL}/issues/35) | Gear | #33 | v5.4.0 |",
        )
        out = gen(stale, live_data())
        self.assertIn("## Open issues\n\nNone open.\n\n## Notes", out)
        self.assertEqual(gen(out, live_data()), out)

    def test_pr_notes_in_intro_fold_into_rows(self) -> None:
        noted = CURATED.replace(
            "Hand note about #50.",
            f"2026-12-14 · [#50]({URL}/pull/50) (`docs/x`) · Credit the AI collaborators.\n\n"
            f"2026-12-14 · [#99]({URL}/pull/99) · Unknown PR stays.")
        data = live_data(prs=[pr(50, "Credit agents (#12)", "MERGED", "docs/x", "2026-12-14T01:00:00Z")])
        out = gen(noted, data)
        intro = out.split("## Changes (newest first)")[1].split("| Date |")[0]
        self.assertNotIn("[#50]", intro)                      # no duplicate above the table
        self.assertIn("[#99]", intro)
        self.assertIn('"Release" is the release', intro)
        self.assertIn(f"| [#50]({URL}/pull/50) | merged | Credit the AI collaborators |", out)
        self.assertEqual(gen(out, data), out)

    def test_open_issues_intro_is_always_generated(self) -> None:
        listed = CURATED.replace(
            f"None. Epic [#36]({URL}/issues/36) and its sub-issues are closed.",
            f"Only [#70]({URL}/issues/70) is left.\n\n| Issue | Title | Depends on | Planned version |\n"
            f"|---|---|---|---|\n| [#70]({URL}/issues/70) | Pets | — | v5.5.0 |")
        out = gen(listed, live_data(issues=[issue(70, "OPEN", "Pets"), issue(71, "OPEN", "Mounts")]))
        section = out.split("## Open issues")[1]
        self.assertNotIn("Only", section)
        self.assertIn(uc.GENERATED_OPEN_INTRO, section)
        self.assertIn("[#71]", section)

    def test_no_open_issues_claim_dropped_when_an_issue_opens(self) -> None:
        out = gen(CURATED, live_data(issues=[issue(53, "OPEN", "Pets", "Planned version: v5.5.0")]))
        active = out.split("## Active version")[1].split("## Releases")[0]
        self.assertNotIn("next version", active)
        self.assertIn("(newest folder on `main`; released, Latest)", active)  # curated first row kept

    def test_hand_update_note_in_preamble_becomes_automated(self) -> None:
        manual = CURATED.replace("Preamble.", "Preamble.\n\n**How to update:** every agent updates this file\n"
                                              "in the same PR as its change.")
        out = gen(manual, live_data())
        self.assertNotIn("every agent", out)
        self.assertIn("updated automatically by", out)
        self.assertIn("Preamble.", out)
        self.assertEqual(gen(out, live_data()), out)


if __name__ == "__main__":
    unittest.main()
