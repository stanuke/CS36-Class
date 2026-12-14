#!/usr/bin/env python3
"""Unit tests for .github/scripts/tracker_pr.py (pure parts only)."""

from __future__ import annotations

import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import tracker_pr as tp  # noqa: E402

B1, B2, B3, B4 = (tp.branch_name(i) for i in (1, 2, 3, 4))


def never(*_: str) -> bool:
    return False


def always(*_: str) -> bool:
    return True


class PlanStackTests(unittest.TestCase):
    def test_branch_names_and_allowlist(self) -> None:
        self.assertEqual((B1, B2), ("maintain/changes-tracker", "maintain/changes-tracker-2"))
        for ok in (B1, B2, "maintain/changes-tracker-12"):
            self.assertTrue(tp.BRANCH_RE.match(ok), ok)
        for bad in ("main", "maintain/changes-tracker-1", "maintain/changes-tracker-x",
                    "maintain/other", "maintain/changes-tracker-2/x"):
            self.assertFalse(tp.BRANCH_RE.match(bad), bad)

    def test_first_pr_goes_on_main(self) -> None:
        plan = tp.plan_stack([], set(), never)
        self.assertEqual((plan.action, plan.branch, plan.start, plan.pr_base, plan.stacked_on),
                         ("new", B1, "main", "main", None))

    def test_reuses_merged_branch_and_skips_unmerged(self) -> None:
        plan = tp.plan_stack([], {B1, B2}, lambda name, start: name == B2)
        self.assertEqual(plan.branch, B2)  # B1 has unmerged commits and no PR
        plan = tp.plan_stack([], {B1}, always)
        self.assertEqual(plan.branch, B1)

    def test_stacks_on_top_open_pr(self) -> None:
        open_prs = [tp.BotPR(60, B1, "main"), tp.BotPR(61, B2, B1)]
        plan = tp.plan_stack(open_prs, {B1, B2}, never)
        self.assertEqual((plan.action, plan.branch, plan.start, plan.pr_base, plan.stacked_on, plan.depth),
                         ("new", B3, B2, B2, 61, 3))

    def test_full_stack_appends_to_top(self) -> None:
        open_prs = [tp.BotPR(62, B3, B2), tp.BotPR(60, B1, "main"), tp.BotPR(61, B2, B1)]
        plan = tp.plan_stack(open_prs, {B1, B2, B3}, never)
        self.assertEqual((plan.action, plan.branch, plan.start, plan.append_to), ("append", B3, B3, 62))

    def test_retarget_after_base_pr_merged(self) -> None:
        # #60 (B1) merged; #61 still points at B1; #62 sits on open #61.
        open_prs = [tp.BotPR(61, B2, B1), tp.BotPR(62, B3, B2)]
        moved = tp.plan_retargets(open_prs, {B1}, never)
        self.assertEqual([p.number for p in moved], [61])
        # Branch fully merged into main also counts, even without a merged PR record.
        self.assertEqual([p.number for p in tp.plan_retargets(open_prs, set(), lambda b: b == B1)], [61])
        # A reused branch with an open PR is not "merged".
        open_prs.append(tp.BotPR(70, B1, "main"))
        self.assertEqual(tp.plan_retargets(open_prs, {B1}, always), [])


OLD = """\
# T

## Active version

| Version | Issue | Branch | PR |
|---|---|---|---|
| **v5.3.0** (newest) | — | `x` | [#47](u) (merged) |

## Releases

| Version | Release | Date | PRs in it |
|---|---|---|---|
| v5.3.0 | [v5.3.0](u) | d | — |

## Changes (newest first)

| Date | Release | Branch | Issue | PR | Status | Summary |
|---|---|---|---|---|---|---|
| d | — | `a` | none | [#48](u) | open (awaiting review) | s |
| d | — | `b` | none | [#46](u) | merged | s |

## Open issues

| Issue | Title | Depends on | Planned version |
|---|---|---|---|
| [#35](u) | Gear | #33 | v5.4.0 |
"""

NEW = """\
# T

## Active version

| Version | Issue | Branch | PR |
|---|---|---|---|
| **v5.4.0** (newest) | — | `a` | [#48](u) (merged) |

## Releases

| Version | Release | Date | PRs in it |
|---|---|---|---|
| v5.4.0 | [v5.4.0](u) | d | [#48](u) |
| v5.3.0 | [v5.3.0](u) | d | — |

## Changes (newest first)

| Date | Release | Branch | Issue | PR | Status | Summary |
|---|---|---|---|---|---|---|
| d | — | `c` | none | [#50](u) | open | s |
| d | v5.4.0 | `a` | none | [#48](u) | merged | s |
| d | v5.3.0 | `b` | none | [#46](u) | merged | s |

## Open issues

None open.
"""


class SummaryTests(unittest.TestCase):
    def test_semantic_bullets(self) -> None:
        self.assertEqual(tp.summarize_changes(OLD, NEW), [
            "active v5.3.0 → v5.4.0", "+ release v5.4.0", "#46 in v5.3.0",
            "#48 open → merged", "+ #50 open", "#35 closed",
        ])

    def test_no_semantic_change_still_has_a_bullet(self) -> None:
        self.assertEqual(tp.summarize_changes(OLD, OLD + "\n"), ["CHANGES.md refreshed"])

    def test_title_body_and_comment_are_short(self) -> None:
        bullets = tp.summarize_changes(OLD, NEW)
        self.assertEqual(tp.pr_title(bullets), "maintain(changes-tracker): active v5.3.0 → v5.4.0 (+5 more)")
        body = tp.pr_body(bullets, 61)
        lines = body.strip().splitlines()
        self.assertEqual(lines[0], "Automated CHANGES.md update (6 changes).")
        self.assertEqual(sum(1 for l in lines if l.startswith("- ")), 6)  # 5 bullets + "+1 more"
        self.assertIn("- +1 more", lines)
        self.assertEqual(lines[-2:], ["Stacked on #61 — merge it first.", "Only CHANGES.md changed."])
        self.assertNotIn("Stacked", tp.pr_body(bullets, None))
        self.assertNotIn("\n", tp.append_comment(bullets))
        for text in (tp.pr_title(bullets), body, tp.commit_message(bullets), tp.append_comment(bullets)):
            self.assertNotIn("chore", text.lower())


if __name__ == "__main__":
    unittest.main()
