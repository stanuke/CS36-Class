#!/usr/bin/env python3
"""Scale2x (EPX) upscaler for 4-bit hex-grid Sprite4 (.txt) files."""

from __future__ import annotations

import argparse
from pathlib import Path
from typing import List, Optional, Tuple


def scale2x_grid(grid: List[str]) -> List[str]:
    """Upscale a WxH character grid to (2W)x(2H) using the Scale2x/EPX algorithm."""
    h = len(grid)
    if h == 0:
        return []
    w = len(grid[0])

    def at(x: int, y: int) -> str:
        if 0 <= x < w and 0 <= y < h:
            return grid[y][x]
        return "0"

    out: List[str] = []
    for y in range(h):
        row_top: List[str] = []
        row_bot: List[str] = []
        for x in range(w):
            p = grid[y][x]
            a = at(x, y - 1)
            b = at(x + 1, y)
            c = at(x - 1, y)
            d = at(x, y + 1)

            p0 = a if (c == a and c != d and a != b) else p
            p1 = b if (a == b and a != c and b != d) else p
            p2 = c if (d == c and d != b and c != a) else p
            p3 = d if (b == d and b != a and d != c) else p

            row_top.extend((p0, p1))
            row_bot.extend((p2, p3))
        out.append("".join(row_top))
        out.append("".join(row_bot))
    return out


def parse_sprite4(text: str) -> Tuple[int, int, List[str], Optional[Tuple[int, int]], List[str], List[str]]:
    """Parse a Sprite4 .txt file into (w, h, pal, anchor, comments, rows)."""
    w = h = 0
    pal: List[str] = []
    anchor: Optional[Tuple[int, int]] = None
    comments: List[str] = []
    rows: List[str] = []

    for lineno, raw in enumerate(text.splitlines(), 1):
        line = raw.strip()
        if not line:
            continue
        if line.startswith("#"):
            if not rows:
                comments.append(line)
            continue
        if line.startswith("size "):
            parts = line.split()
            w, h = int(parts[1]), int(parts[2])
        elif line.startswith("pal "):
            pal = line.split()[1:]
        elif line.startswith("anchor "):
            parts = line.split()
            anchor = (int(parts[1]), int(parts[2]))
        else:
            rows.append(line.upper())

    if len(rows) != h or (h > 0 and any(len(r) != w for r in rows)):
        raise ValueError(f"Grid dimensions mismatch: expected {w}x{h}, got {len(rows)} rows")
    return w, h, pal, anchor, comments, rows


def format_sprite4(
    w: int,
    h: int,
    pal: List[str],
    anchor: Optional[Tuple[int, int]],
    rows: List[str],
    comments: Optional[List[str]] = None,
) -> str:
    """Format a Sprite4 .txt file with canonical header order."""
    lines: List[str] = []
    if comments:
        lines.extend(comments)
    lines.append(f"size {w} {h}")
    lines.append("pal " + " ".join(pal))
    if anchor is not None:
        lines.append(f"anchor {anchor[0]} {anchor[1]}")
    lines.extend(r.upper() for r in rows)
    return "\n".join(lines) + "\n"


def scale2x_file(src: Path, dst: Path) -> None:
    """Read a Sprite4 file, apply Scale2x, and write the upscaled Sprite4 file."""
    w, h, pal, anchor, comments, rows = parse_sprite4(src.read_text())
    up_rows = scale2x_grid(rows)
    up_w, up_h = w * 2, h * 2
    up_anchor: Optional[Tuple[int, int]] = None
    if anchor is not None:
        ax, ay = anchor
        up_ax = min(ax * 2, up_w - 1)
        up_ay = (up_h - 1) if ay == h - 1 else min(ay * 2, up_h - 1)
        up_anchor = (up_ax, up_ay)
    dst.parent.mkdir(parents=True, exist_ok=True)
    dst.write_text(format_sprite4(up_w, up_h, pal, up_anchor, up_rows, comments))


def main() -> int:
    parser = argparse.ArgumentParser(description="Upscale a Sprite4 .txt file 2x using Scale2x/EPX.")
    parser.add_argument("input", type=Path, help="Input half-size Sprite4 .txt file")
    parser.add_argument("-o", "--output", type=Path, help="Output 2x Sprite4 .txt file (default: overwrite input)")
    args = parser.parse_args()
    dst = args.output or args.input
    scale2x_file(args.input, dst)
    print(f"Upscaled {args.input} -> {dst}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
