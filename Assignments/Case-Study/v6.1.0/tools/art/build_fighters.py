#!/usr/bin/env python3
"""Generate and refine the 4 fighter idle_0 sprites (Mage & Warrior, back & front).

Workflow per pixel-ui-plan.md §7:
1. Draw half-size base (64x64 back, 48x48 front) with silhouette + 3-tone top-left shading.
2. Upscale 2x with Scale2x/EPX (`scale2x.scale2x_grid`) to 128x128 / 96x96.
3. Hand-refine details at full resolution: 1px ink outline, inner dark lines,
   cloth folds, armor rivets, gem glints, facial features, and orphan-pixel cleanup.
"""

from __future__ import annotations

import math
from pathlib import Path
from typing import Dict, List, Optional, Tuple

from scale2x import format_sprite4, scale2x_grid

ROOT = Path(__file__).resolve().parents[2]

# Master palette indices:
# Mage: 0=trans, 1=ink(0), 2=navy(8), 3=royal(9), 4=sky(10), 5=ice(11),
#       6=gold-dark(16), 7=gold(17), 8=butter(18), 9=skin-dark(19),
#       A=skin(20), B=skin-light(21), C=leather-dark(22), D=leather(23),
#       E=wood(24), F=white(5)
MAGE_PAL = ["0", "0", "8", "9", "10", "11", "16", "17", "18", "19", "20", "21", "22", "23", "24", "5"]

# Warrior: 0=trans, 1=ink(0), 2=charcoal(1), 3=slate(2), 4=steel(3), 5=silver(4),
#          6=white(5), 7=blood(12), 8=crimson(13), 9=red(14), A=gold-dark(16),
#          B=gold(17), C=butter(18), D=skin-dark(19), E=skin(20), F=leather(23)
WARRIOR_PAL = ["0", "0", "1", "2", "3", "4", "5", "12", "13", "14", "16", "17", "18", "19", "20", "23"]


class Canvas:
    """Mutable 2D pixel grid using single-char hex palette codes."""

    def __init__(self, w: int, h: int, fill: str = "0") -> None:
        self.w = w
        self.h = h
        self.px: List[List[str]] = [[fill] * w for _ in range(h)]

    def set(self, x: int, y: int, c: str) -> None:
        if 0 <= x < self.w and 0 <= y < self.h:
            self.px[y][x] = c

    def get(self, x: int, y: int) -> str:
        if 0 <= x < self.w and 0 <= y < self.h:
            return self.px[y][x]
        return "0"

    def rect(self, x0: int, y0: int, x1: int, y1: int, c: str) -> None:
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                self.set(x, y, c)

    def ellipse(self, cx: float, cy: float, rx: float, ry: float, c: str) -> None:
        if rx <= 0 or ry <= 0:
            return
        for y in range(int(math.floor(cy - ry)) - 1, int(math.ceil(cy + ry)) + 2):
            for x in range(int(math.floor(cx - rx)) - 1, int(math.ceil(cx + rx)) + 2):
                dx = (x + 0.5 - cx) / rx
                dy = (y + 0.5 - cy) / ry
                if dx * dx + dy * dy <= 1.0:
                    self.set(x, y, c)

    def shaded_ellipse(
        self,
        cx: float,
        cy: float,
        rx: float,
        ry: float,
        shadow: str,
        base: str,
        hi: str,
    ) -> None:
        """Fill ellipse with top-left directional 3-tone shading."""
        if rx <= 0 or ry <= 0:
            return
        for y in range(int(math.floor(cy - ry)) - 1, int(math.ceil(cy + ry)) + 2):
            for x in range(int(math.floor(cx - rx)) - 1, int(math.ceil(cx + rx)) + 2):
                dx = (x + 0.5 - cx) / rx
                dy = (y + 0.5 - cy) / ry
                if dx * dx + dy * dy <= 1.0:
                    # Top-left light vector (-0.65, -0.75)
                    light = -0.65 * dx - 0.75 * dy
                    if light > 0.35:
                        self.set(x, y, hi)
                    elif light < -0.22:
                        self.set(x, y, shadow)
                    else:
                        self.set(x, y, base)

    def line(self, x0: int, y0: int, x1: int, y1: int, c: str, thickness: int = 1) -> None:
        steps = max(abs(x1 - x0), abs(y1 - y0), 1)
        for i in range(steps + 1):
            t = i / steps
            x = round(x0 + (x1 - x0) * t)
            y = round(y0 + (y1 - y0) * t)
            if thickness <= 1:
                self.set(x, y, c)
            else:
                r = thickness // 2
                for oy in range(-r, r + 1):
                    for ox in range(-r, r + 1):
                        if ox * ox + oy * oy <= r * r + 0.5:
                            self.set(x + ox, y + oy, c)

    def poly(self, pts: List[Tuple[float, float]], c: str) -> None:
        """Scanline fill a polygon."""
        if not pts:
            return
        min_y = max(0, int(math.floor(min(p[1] for p in pts))))
        max_y = min(self.h - 1, int(math.ceil(max(p[1] for p in pts))))
        n = len(pts)
        for y in range(min_y, max_y + 1):
            py = y + 0.5
            xs: List[float] = []
            for i in range(n):
                x1, y1 = pts[i]
                x2, y2 = pts[(i + 1) % n]
                if (y1 <= py < y2) or (y2 <= py < y1):
                    xs.append(x1 + (py - y1) * (x2 - x1) / (y2 - y1))
            xs.sort()
            for i in range(0, len(xs) - 1, 2):
                x_start = max(0, int(math.floor(xs[i])))
                x_end = min(self.w - 1, int(math.ceil(xs[i + 1])))
                for x in range(x_start, x_end + 1):
                    self.set(x, y, c)

    def to_rows(self) -> List[str]:
        return ["".join(row) for row in self.px]

    @classmethod
    def from_rows(cls, rows: List[str]) -> "Canvas":
        h = len(rows)
        w = len(rows[0]) if h else 0
        c = cls(w, h)
        for y, r in enumerate(rows):
            c.px[y] = list(r)
        return c


def apply_ink_outline(c: Canvas, ink: str = "1", preserve: Optional[set[str]] = None) -> None:
    """Add a crisp 1px outer ink outline around all non-transparent pixels."""
    preserve = preserve or set()
    to_outline: List[Tuple[int, int]] = []
    for y in range(c.h):
        for x in range(c.w):
            if c.px[y][x] == "0":
                for dx, dy in ((-1, 0), (1, 0), (0, -1), (0, 1)):
                    nx, ny = x + dx, y + dy
                    if 0 <= nx < c.w and 0 <= ny < c.h:
                        nc = c.px[ny][nx]
                        if nc != "0" and nc != ink and nc not in preserve:
                            to_outline.append((x, y))
                            break
    for x, y in to_outline:
        c.px[y][x] = ink


def strip_outer_ink(c: Canvas, ink: str = "1") -> None:
    """Remove ink pixels that touch transparency so we can re-outline cleanly at 1px."""
    to_clear: List[Tuple[int, int]] = []
    for y in range(c.h):
        for x in range(c.w):
            if c.px[y][x] == ink:
                touches_bg = False
                for dx, dy in ((-1, 0), (1, 0), (0, -1), (0, 1)):
                    nx, ny = x + dx, y + dy
                    if not (0 <= nx < c.w and 0 <= ny < c.h) or c.px[ny][nx] == "0":
                        touches_bg = True
                        break
                if touches_bg:
                    to_clear.append((x, y))
    for x, y in to_clear:
        c.px[y][x] = "0"


def remove_orphan_pixels(c: Canvas, exempt: Optional[set[str]] = None) -> None:
    """Replace isolated 1x1 pixels (no 4-neighbor of same color) with majority neighbor."""
    exempt = exempt or set()
    for y in range(1, c.h - 1):
        for x in range(1, c.w - 1):
            cur = c.px[y][x]
            if cur == "0" or cur in exempt:
                continue
            nbrs = [c.px[y - 1][x], c.px[y + 1][x], c.px[y][x - 1], c.px[y][x + 1]]
            if cur not in nbrs:
                counts: Dict[str, int] = {}
                for n in nbrs:
                    if n != "0":
                        counts[n] = counts.get(n, 0) + 1
                if counts:
                    c.px[y][x] = max(counts, key=lambda k: counts[k])


def upscale_and_clean(half: Canvas, outline_ink: str = "1") -> Canvas:
    """Run Scale2x on half-size canvas, then re-apply crisp 1px outer ink outline."""
    up_rows = scale2x_grid(half.to_rows())
    up = Canvas.from_rows(up_rows)
    strip_outer_ink(up, outline_ink)
    apply_ink_outline(up, outline_ink)
    return up


# ---------------------------------------------------------------------------
# MAGE BACK (64x64 -> 128x128)
# ---------------------------------------------------------------------------
def build_mage_back() -> Canvas:
    c = Canvas(64, 64)

    # Flowing royal blue robe (lower body, cropped cleanly at bottom y=62..63)
    robe_pts = [(16, 62), (19, 40), (23, 28), (38, 28), (43, 40), (47, 62)]
    c.poly(robe_pts, "3")
    # Top-left lighting on robe + deep folds on right
    for y in range(28, 63):
        for x in range(15, 49):
            if c.get(x, y) == "3":
                if x < 26:
                    c.set(x, y, "4")
                elif x > 37:
                    c.set(x, y, "2")
    # Vertical robe fold lines (navy shadow)
    for y in range(38, 62):
        c.set(27, y, "2")
        c.set(34, y, "2")
        c.set(26, y, "4")
        c.set(33, y, "4")

    # Gold robe hem & vertical back trim
    c.rect(17, 60, 46, 62, "7")
    c.rect(17, 60, 26, 60, "8")
    c.rect(36, 61, 46, 62, "6")

    # Leather belt & gold back clasp
    c.rect(21, 40, 41, 42, "D")
    c.rect(21, 40, 27, 40, "E")
    c.rect(37, 41, 41, 42, "C")
    c.rect(29, 39, 33, 43, "7")
    c.set(30, 40, "8")
    c.set(32, 42, "6")

    # Shoulders & capelet/mantle
    c.shaded_ellipse(31, 30, 12, 6, "2", "3", "4")
    # Gold mantle trim
    c.line(20, 33, 31, 36, "7", 1)
    c.line(31, 36, 42, 33, "6", 1)

    # Left arm (open casting hand on left side, x~14..21)
    c.shaded_ellipse(18, 35, 4.5, 6, "2", "3", "4")
    c.shaded_ellipse(14, 40, 2.5, 2.5, "9", "A", "B")

    # Right arm holding staff (on right side, x~42..50)
    c.shaded_ellipse(44, 34, 4.5, 5.5, "2", "3", "4")
    c.shaded_ellipse(49, 36, 2.5, 2.5, "9", "A", "B")

    # Wooden staff on right side (x~49..52, angled slightly outward toward top-right)
    c.line(47, 62, 52, 16, "D", 2)
    c.line(47, 62, 51, 16, "E", 1)
    # Staff gold ferrule & cradle
    c.rect(49, 14, 54, 17, "7")
    c.set(50, 14, "8")
    c.set(53, 17, "6")
    # Glowing crystal gem at staff tip
    c.shaded_ellipse(52, 10, 4.0, 4.5, "3", "4", "5")
    c.ellipse(51, 9, 1.8, 2.0, "F")

    # White hair peeking under hat back
    c.shaded_ellipse(31, 24, 7.0, 3.0, "5", "F", "F")

    # Pointed wizard hat (back view: wide brim + curved pointed crown)
    c.shaded_ellipse(31, 21, 14.5, 4.5, "2", "3", "4")
    # Gold hat band
    c.ellipse(31, 19, 8.5, 2.5, "7")
    c.rect(24, 18, 30, 19, "8")
    # Hat cone curving slightly left-upward
    hat_pts = [(22, 19), (26, 9), (33, 4), (37, 6), (34, 12), (40, 19)]
    c.poly(hat_pts, "3")
    for y in range(4, 20):
        for x in range(21, 41):
            if c.get(x, y) == "3":
                if x < 29 or y < 9:
                    c.set(x, y, "4")
                elif x > 34:
                    c.set(x, y, "2")

    apply_ink_outline(c, "1")
    up = upscale_and_clean(c, "1")

    # --- Hand-refine at 128x128 ---
    # Crisp gold diamond/star emblem on back of hat
    for dx, dy in ((0, -4), (0, -3), (0, 3), (0, 4), (-4, 0), (-3, 0), (3, 0), (4, 0)):
        up.set(62 + dx, 24 + dy, "8" if dy <= 0 else "7")
    for dx in range(-2, 3):
        for dy in range(-2, 3):
            if abs(dx) + abs(dy) <= 2:
                up.set(62 + dx, 24 + dy, "8" if dy <= 0 else "7")
    # Inner navy hat brim crease
    up.line(38, 43, 86, 43, "2", 1)
    # Robe cloth folds
    for y in range(86, 120):
        up.set(54, y, "2")
        up.set(68, y, "2")
    # Staff gem core & magic sparkles (2px cross sparkles)
    up.ellipse(102, 17, 3, 3, "F")
    for sx, sy, sc in ((94, 11, "5"), (113, 14, "8"), (104, 6, "F")):
        up.set(sx, sy, sc)
        up.set(sx + 1, sy, sc)
    remove_orphan_pixels(up)
    return up


# ---------------------------------------------------------------------------
# MAGE FRONT (48x48 -> 96x96)
# ---------------------------------------------------------------------------
def build_mage_front() -> Canvas:
    c = Canvas(48, 48)

    # Boots peeking at bottom
    c.shaded_ellipse(19, 44, 3.2, 2.2, "C", "D", "E")
    c.shaded_ellipse(29, 44, 3.2, 2.2, "C", "D", "E")

    # Flowing royal blue robe
    robe_pts = [(14, 43), (17, 26), (31, 26), (34, 43)]
    c.poly(robe_pts, "3")
    for y in range(26, 44):
        for x in range(13, 35):
            if c.get(x, y) == "3":
                if x < 21:
                    c.set(x, y, "4")
                elif x > 28:
                    c.set(x, y, "2")
    # Gold center stole & hem
    c.rect(22, 27, 25, 42, "7")
    c.rect(22, 27, 23, 34, "8")
    c.rect(14, 42, 34, 43, "7")
    c.rect(14, 42, 20, 42, "8")

    # Belt
    c.rect(17, 31, 31, 32, "D")
    c.rect(22, 30, 26, 33, "7")
    c.set(23, 31, "8")

    # Left arm (on right side of image, casting gesture)
    c.shaded_ellipse(33, 29, 3.5, 4.5, "2", "3", "4")
    c.shaded_ellipse(36, 31, 2.0, 2.0, "9", "A", "B")

    # Right arm holding staff (on left side of image)
    c.shaded_ellipse(15, 29, 3.5, 4.5, "2", "3", "4")
    c.shaded_ellipse(11, 30, 2.0, 2.0, "9", "A", "B")

    # Staff on left side (x~9..11)
    c.line(10, 45, 9, 13, "D", 1)
    c.line(9, 45, 8, 13, "E", 1)
    c.rect(7, 11, 11, 13, "7")
    c.shaded_ellipse(9, 8, 3.0, 3.5, "3", "4", "5")
    c.ellipse(8, 7, 1.2, 1.4, "F")

    # Face & white beard
    c.shaded_ellipse(24, 20, 5.0, 5.0, "9", "A", "B")
    # White beard
    c.poly([(19, 22), (24, 29), (29, 22)], "F")
    c.line(26, 23, 24, 28, "5", 1)
    # Eyes
    c.set(22, 19, "1")
    c.set(26, 19, "1")

    # Pointed wizard hat
    c.shaded_ellipse(24, 15, 11.5, 3.5, "2", "3", "4")
    c.rect(18, 13, 30, 14, "7")
    c.rect(18, 13, 22, 13, "8")
    hat_pts = [(17, 13), (21, 5), (27, 2), (29, 4), (27, 8), (31, 13)]
    c.poly(hat_pts, "3")
    for y in range(2, 14):
        for x in range(17, 32):
            if c.get(x, y) == "3":
                if x < 23 or y < 6:
                    c.set(x, y, "4")
                elif x > 27:
                    c.set(x, y, "2")

    apply_ink_outline(c, "1")
    up = upscale_and_clean(c, "1")

    # --- Hand-refine at 96x96 ---
    # Crisp eyes with white glint
    up.rect(43, 38, 44, 40, "1")
    up.set(43, 38, "F")
    up.rect(51, 38, 52, 40, "1")
    up.set(51, 38, "F")
    # Soft cool beard shading (ice = 5)
    up.line(45, 48, 47, 56, "5", 1)
    up.line(50, 48, 49, 55, "5", 1)
    # Stole inner gold-dark border
    up.line(43, 56, 43, 83, "6", 1)
    up.line(52, 56, 52, 83, "6", 1)
    # Hat buckle
    up.rect(46, 25, 49, 28, "8")
    # Staff gem sparkle
    up.set(16, 14, "F")
    up.set(17, 14, "F")
    remove_orphan_pixels(up)
    return up


# ---------------------------------------------------------------------------
# WARRIOR BACK (64x64 -> 128x128)
# ---------------------------------------------------------------------------
def build_warrior_back() -> Canvas:
    c = Canvas(64, 64)

    # Crimson flowing cape (behind back)
    cape_pts = [(19, 61), (22, 27), (42, 27), (46, 61)]
    c.poly(cape_pts, "8")
    for y in range(27, 62):
        for x in range(19, 47):
            if c.get(x, y) == "8":
                if x < 28:
                    c.set(x, y, "9")
                elif x > 38:
                    c.set(x, y, "7")
    # Cape vertical folds
    for y in range(34, 61):
        c.set(29, y, "7")
        c.set(36, y, "7")

    # Plate pauldrons (shoulders)
    c.shaded_ellipse(20, 29, 7.0, 5.5, "3", "4", "5")
    c.shaded_ellipse(44, 29, 7.0, 5.5, "3", "4", "5")
    # Gold pauldron trim
    c.line(14, 31, 25, 33, "B", 1)
    c.line(39, 33, 50, 31, "A", 1)

    # Round shield on left arm (x~6..24, y~28..48)
    c.shaded_ellipse(16, 39, 9.5, 11.0, "3", "4", "5")
    # Gold shield rim & center boss
    for y in range(28, 51):
        for x in range(6, 26):
            dx = (x + 0.5 - 16) / 9.5
            dy = (y + 0.5 - 39) / 11.0
            d = dx * dx + dy * dy
            if 0.72 <= d <= 1.0:
                c.set(x, y, "C" if dx + dy < 0 else ("A" if dx + dy > 0.5 else "B"))
    c.shaded_ellipse(16, 39, 2.8, 3.2, "A", "B", "C")

    # Right arm & broadsword on right side (x~46..58)
    c.shaded_ellipse(48, 36, 3.5, 4.5, "3", "4", "5")
    c.shaded_ellipse(50, 39, 2.5, 2.5, "D", "E", "E")
    # Sword blade extending up-right
    c.line(51, 36, 58, 9, "4", 3)
    c.line(50, 36, 57, 9, "5", 1)
    c.line(52, 36, 59, 10, "3", 1)
    # Crossguard & hilt
    c.line(47, 36, 55, 39, "B", 2)
    c.line(48, 41, 50, 38, "F", 2)
    c.set(47, 43, "B")

    # Horned / crested steel helm (back view)
    c.shaded_ellipse(32, 20, 8.5, 8.5, "3", "4", "5")
    # Neck guard
    c.rect(25, 25, 39, 28, "3")
    c.rect(25, 25, 30, 27, "4")
    # Gold horns curving smoothly out & up to a point
    c.poly([(24, 17), (18, 14), (15, 7), (19, 11), (25, 14)], "B")
    c.poly([(40, 17), (46, 14), (49, 7), (45, 11), (39, 14)], "B")
    c.set(15, 7, "C")
    c.set(16, 8, "C")
    c.set(49, 7, "C")
    c.set(48, 8, "C")
    # Crimson helm plume
    c.shaded_ellipse(32, 10, 3.0, 5.0, "7", "8", "9")
    c.rect(31, 13, 33, 21, "B")

    apply_ink_outline(c, "1")
    up = upscale_and_clean(c, "1")

    # --- Hand-refine at 128x128 ---
    # Sword blade bright edge
    up.line(101, 70, 114, 18, "6", 1)
    # Shield 2x2 rivets
    for rx, ry in ((20, 78), (44, 78), (32, 60), (32, 96)):
        up.rect(rx, ry, rx + 1, ry + 1, "6")
    # Cape bottom hem shadow
    up.line(38, 121, 91, 121, "7", 2)
    remove_orphan_pixels(up)
    return up


# ---------------------------------------------------------------------------
# WARRIOR FRONT (48x48 -> 96x96)
# ---------------------------------------------------------------------------
def build_warrior_front() -> Canvas:
    c = Canvas(48, 48)

    # Crimson cape behind legs
    c.poly([(14, 42), (17, 24), (31, 24), (34, 42)], "7")

    # Armored greaves & leather boots
    c.rect(17, 34, 21, 41, "3")
    c.rect(17, 34, 19, 40, "4")
    c.rect(27, 34, 31, 41, "3")
    c.rect(27, 34, 29, 40, "4")
    c.shaded_ellipse(18, 43, 3.2, 2.2, "A", "F", "F")
    c.shaded_ellipse(30, 43, 3.2, 2.2, "A", "F", "F")

    # Steel breastplate & crimson tabard
    c.shaded_ellipse(24, 27, 7.5, 6.5, "3", "4", "5")
    c.rect(21, 29, 27, 38, "8")
    c.rect(21, 29, 23, 36, "9")
    # Leather belt & gold buckle
    c.rect(17, 31, 31, 32, "F")
    c.rect(22, 30, 26, 33, "B")
    c.set(23, 31, "C")

    # Plate pauldrons
    c.shaded_ellipse(15, 23, 4.5, 3.8, "3", "4", "5")
    c.shaded_ellipse(33, 23, 4.5, 3.8, "3", "4", "5")
    c.line(12, 25, 18, 25, "B", 1)
    c.line(30, 25, 36, 25, "A", 1)

    # Sword in right hand (left side of image, x~7..13)
    c.shaded_ellipse(11, 29, 2.2, 2.2, "D", "E", "E")
    c.line(10, 27, 6, 8, "4", 2)
    c.line(9, 27, 5, 8, "5", 1)
    c.line(8, 28, 13, 29, "B", 1)
    c.line(11, 30, 11, 33, "F", 1)

    # Round shield on left arm (right side of image, x~31..43)
    c.shaded_ellipse(37, 29, 6.5, 7.5, "3", "4", "5")
    for y in range(21, 38):
        for x in range(30, 44):
            dx = (x + 0.5 - 37) / 6.5
            dy = (y + 0.5 - 29) / 7.5
            d = dx * dx + dy * dy
            if 0.68 <= d <= 1.0:
                c.set(x, y, "C" if dx + dy < 0 else ("A" if dx + dy > 0.5 else "B"))
    c.shaded_ellipse(37, 29, 2.0, 2.2, "A", "B", "C")

    # Horned / crested steel helm (front view with T-visor)
    c.shaded_ellipse(24, 15, 6.5, 6.5, "3", "4", "5")
    # Face / visor opening
    c.rect(20, 14, 28, 18, "2")
    c.rect(21, 15, 27, 17, "E")
    c.set(22, 16, "1")
    c.set(26, 16, "1")
    # Nose guard
    c.rect(23, 12, 25, 17, "5")
    # Gold horns curving smoothly
    c.poly([(18, 13), (13, 10), (11, 5), (14, 8), (19, 11)], "B")
    c.poly([(30, 13), (35, 10), (37, 5), (34, 8), (29, 11)], "B")
    c.set(11, 5, "C")
    c.set(37, 5, "C")
    # Crimson plume
    c.shaded_ellipse(24, 7, 2.5, 3.5, "7", "8", "9")

    apply_ink_outline(c, "1")
    up = upscale_and_clean(c, "1")

    # --- Hand-refine at 96x96 ---
    # Eyes inside visor
    up.rect(43, 32, 44, 33, "1")
    up.rect(52, 32, 53, 33, "1")
    # Sword bright edge
    up.line(18, 53, 10, 16, "6", 1)
    # Shield boss glint & 2x2 rivets
    up.rect(72, 56, 73, 57, "6")
    for rx, ry in ((74, 46), (74, 70), (64, 58), (84, 58)):
        up.rect(rx, ry, rx + 1, ry + 1, "6")
    # Breastplate glint
    up.line(40, 48, 45, 52, "6", 1)
    remove_orphan_pixels(up)
    return up


def main() -> int:
    specs = [
        (
            ROOT / "sprites/mage/back/idle_0.txt",
            MAGE_PAL,
            (64, 127),
            "# mage back view, idle frame 0",
            build_mage_back,
        ),
        (
            ROOT / "sprites/mage/front/idle_0.txt",
            MAGE_PAL,
            (48, 95),
            "# mage front view, idle frame 0",
            build_mage_front,
        ),
        (
            ROOT / "sprites/warrior/back/idle_0.txt",
            WARRIOR_PAL,
            (64, 127),
            "# warrior back view, idle frame 0",
            build_warrior_back,
        ),
        (
            ROOT / "sprites/warrior/front/idle_0.txt",
            WARRIOR_PAL,
            (48, 95),
            "# warrior front view, idle frame 0",
            build_warrior_front,
        ),
    ]

    for path, pal, anchor, comment, builder in specs:
        canvas = builder()
        path.parent.mkdir(parents=True, exist_ok=True)
        text = format_sprite4(canvas.w, canvas.h, pal, anchor, canvas.to_rows(), [comment])
        path.write_text(text)
        print(f"Wrote {path} ({canvas.w}x{canvas.h})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
