#!/usr/bin/env python3
"""Stdlib-only PNG renderer and format validator for v6.x hex-grid pixel art.

Supports:
- Validation of sprites/palette.txt and sprite .txt files (§4.1, §4.2)
- Rendering single sprites, directories (contact sheets), anim.txt, and font .txt files
- Nearest-neighbor integer scaling and checkerboard/solid/transparent backgrounds
- Reusable Python API for building composite verification previews
"""

from __future__ import annotations

import argparse
from dataclasses import dataclass
from pathlib import Path
import struct
import sys
import zlib
from typing import Iterable, Sequence

# Built-in fallback copy of the §4.1 32-color master palette (used only when
# no sprites/palette.txt is supplied or found on disk).
DEFAULT_PALETTE: list[tuple[int, int, int, str]] = [
    (0x18, 0x1C, 0x26, "ink"),           # 0
    (0x2E, 0x32, 0x40, "charcoal"),      # 1
    (0x4A, 0x50, 0x64, "slate"),         # 2
    (0x7A, 0x82, 0x99, "steel"),         # 3
    (0xB4, 0xBC, 0xCC, "silver"),        # 4
    (0xF4, 0xF4, 0xF0, "white"),         # 5
    (0xEC, 0xE8, 0xD6, "cream"),         # 6
    (0xCF, 0xC6, 0xA4, "parchment"),     # 7
    (0x1E, 0x2A, 0x5C, "navy"),          # 8
    (0x34, 0x54, 0xB4, "royal"),         # 9
    (0x5C, 0x94, 0xE8, "sky"),           # 10
    (0xA8, 0xD4, 0xF8, "ice"),           # 11
    (0x6C, 0x1C, 0x24, "blood"),         # 12
    (0xB4, 0x2C, 0x34, "crimson"),       # 13
    (0xE8, 0x50, 0x4C, "red"),           # 14
    (0xF0, 0x8C, 0x30, "orange"),        # 15
    (0xA0, 0x6C, 0x1C, "gold-dark"),     # 16
    (0xE8, 0xB4, 0x3C, "gold"),          # 17
    (0xF8, 0xE0, 0x7C, "butter"),        # 18
    (0xA8, 0x68, 0x4C, "skin-dark"),     # 19
    (0xE0, 0xA0, 0x7C, "skin"),          # 20
    (0xF4, 0xCC, 0xA8, "skin-light"),    # 21
    (0x4C, 0x30, 0x24, "leather-dark"),  # 22
    (0x7C, 0x50, 0x34, "leather"),       # 23
    (0xA8, 0x78, 0x50, "wood"),          # 24
    (0x1C, 0x4C, 0x34, "forest"),        # 25
    (0x3C, 0x8C, 0x4C, "green"),         # 26
    (0x74, 0xC0, 0x5C, "leaf"),          # 27
    (0xB4, 0xE0, 0x7C, "lime"),          # 28
    (0x3C, 0x24, 0x60, "plum"),          # 29
    (0x7C, 0x48, 0xB4, "violet"),        # 30
    (0xC0, 0x8C, 0xE8, "orchid"),        # 31
]

# Tiny 3x5 bitmap glyphs for optional contact-sheet labels.
_TINY_FONT: dict[str, tuple[str, ...]] = {
    "A": ("010", "101", "111", "101", "101"),
    "B": ("110", "101", "110", "101", "110"),
    "C": ("011", "100", "100", "100", "011"),
    "D": ("110", "101", "101", "101", "110"),
    "E": ("111", "100", "110", "100", "111"),
    "F": ("111", "100", "110", "100", "100"),
    "G": ("011", "100", "101", "101", "011"),
    "H": ("101", "101", "111", "101", "101"),
    "I": ("111", "010", "010", "010", "111"),
    "J": ("001", "001", "001", "101", "010"),
    "K": ("101", "101", "110", "101", "101"),
    "L": ("100", "100", "100", "100", "111"),
    "M": ("101", "111", "111", "101", "101"),
    "N": ("101", "111", "111", "111", "101"),
    "O": ("010", "101", "101", "101", "010"),
    "P": ("110", "101", "110", "100", "100"),
    "Q": ("010", "101", "101", "111", "011"),
    "R": ("110", "101", "110", "101", "101"),
    "S": ("011", "100", "010", "001", "110"),
    "T": ("111", "010", "010", "010", "010"),
    "U": ("101", "101", "101", "101", "111"),
    "V": ("101", "101", "101", "101", "010"),
    "W": ("101", "101", "111", "111", "101"),
    "X": ("101", "101", "010", "101", "101"),
    "Y": ("101", "101", "010", "010", "010"),
    "Z": ("111", "001", "010", "100", "111"),
    "0": ("111", "101", "101", "101", "111"),
    "1": ("010", "110", "010", "010", "111"),
    "2": ("110", "001", "010", "100", "111"),
    "3": ("110", "001", "010", "001", "110"),
    "4": ("101", "101", "111", "001", "001"),
    "5": ("111", "100", "110", "001", "110"),
    "6": ("011", "100", "111", "101", "111"),
    "7": ("111", "001", "010", "010", "010"),
    "8": ("111", "101", "111", "101", "111"),
    "9": ("111", "101", "111", "001", "110"),
    "_": ("000", "000", "000", "000", "111"),
    "-": ("000", "000", "111", "000", "000"),
    ".": ("000", "000", "000", "000", "010"),
    ":": ("000", "010", "000", "010", "000"),
    "/": ("001", "001", "010", "100", "100"),
    "+": ("000", "010", "111", "010", "000"),
    " ": ("000", "000", "000", "000", "000"),
}

RGBA = tuple[int, int, int, int]
Palette = list[tuple[int, int, int]]


class FormatError(ValueError):
    """Raised when a palette, sprite, anim, or font file breaks §4.1-§4.5."""


@dataclass
class Sprite:
    path: Path
    width: int
    height: int
    pal: list[int]
    anchor: tuple[int, int]
    rows: list[list[int]]


def _parse_hex_rgb(text: str, ctx: str) -> tuple[int, int, int]:
    if len(text) != 6:
        raise FormatError(f"{ctx}: expected 6-digit RRGGBB hex, got {text!r}")
    try:
        val = int(text, 16)
    except ValueError as exc:
        raise FormatError(f"{ctx}: invalid hex color {text!r}") from exc
    return ((val >> 16) & 0xFF, (val >> 8) & 0xFF, val & 0xFF)


def load_palette(path: Path) -> tuple[Palette, list[str]]:
    """Load and strictly validate a 32-color master palette file (§4.1)."""
    if not path.is_file():
        raise FormatError(f"{path}: palette file not found")
    entries: dict[int, tuple[tuple[int, int, int], str]] = {}
    for lineno, raw in enumerate(path.read_text(encoding="utf-8").splitlines(), start=1):
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        parts = line.split()
        if len(parts) < 3:
            raise FormatError(f"{path}:{lineno}: expected 'index RRGGBB name', got {raw!r}")
        try:
            idx = int(parts[0], 10)
        except ValueError as exc:
            raise FormatError(f"{path}:{lineno}: invalid palette index {parts[0]!r}") from exc
        if not (0 <= idx <= 31):
            raise FormatError(f"{path}:{lineno}: palette index {idx} out of range 0..31")
        if idx in entries:
            raise FormatError(f"{path}:{lineno}: duplicate palette index {idx}")
        rgb = _parse_hex_rgb(parts[1], f"{path}:{lineno}")
        name = parts[2]
        entries[idx] = (rgb, name)

    missing = [i for i in range(32) if i not in entries]
    if missing:
        raise FormatError(f"{path}: missing palette indices {missing}")

    colors = [entries[i][0] for i in range(32)]
    names = [entries[i][1] for i in range(32)]
    return colors, names


def find_palette(start: Path | None = None) -> Path | None:
    """Locate sprites/palette.txt relative to start or script path."""
    candidates: list[Path] = []
    if start is not None:
        cur = start.resolve()
        if cur.is_file():
            cur = cur.parent
        for parent in [cur, *cur.parents]:
            candidates.append(parent / "sprites" / "palette.txt")
            candidates.append(parent / "palette.txt")
    script_root = Path(__file__).resolve().parent.parent
    candidates.append(script_root / "sprites" / "palette.txt")
    for cand in candidates:
        if cand.is_file():
            return cand
    return None


def load_sprite(path: Path) -> Sprite:
    """Parse and strictly validate a §4.2 hex-grid sprite file."""
    if not path.is_file():
        raise FormatError(f"{path}: file not found")

    width: int | None = None
    height: int | None = None
    pal: list[int] | None = None
    anchor: tuple[int, int] | None = None
    rows: list[list[int]] = []

    for lineno, raw in enumerate(path.read_text(encoding="utf-8").splitlines(), start=1):
        line = raw.strip()
        if not line or line.startswith("#"):
            continue

        tokens = line.split()
        head = tokens[0]

        if head == "size":
            if rows:
                raise FormatError(f"{path}:{lineno}: 'size' must appear before pixel rows")
            if width is not None:
                raise FormatError(f"{path}:{lineno}: duplicate 'size' directive")
            if len(tokens) != 3:
                raise FormatError(f"{path}:{lineno}: expected 'size W H', got {raw!r}")
            try:
                width = int(tokens[1], 10)
                height = int(tokens[2], 10)
            except ValueError as exc:
                raise FormatError(f"{path}:{lineno}: invalid integer in 'size': {raw!r}") from exc
            if not (1 <= width <= 256 and 1 <= height <= 256):
                raise FormatError(f"{path}:{lineno}: size {width}x{height} out of 1..256 bounds")
            continue

        if head == "pal":
            if rows:
                raise FormatError(f"{path}:{lineno}: 'pal' must appear before pixel rows")
            if pal is not None:
                raise FormatError(f"{path}:{lineno}: duplicate 'pal' directive")
            if len(tokens) != 17:
                raise FormatError(
                    f"{path}:{lineno}: 'pal' must have exactly 16 indices, got {len(tokens) - 1}"
                )
            parsed_pal: list[int] = []
            for tok in tokens[1:]:
                try:
                    idx = int(tok, 10)
                except ValueError as exc:
                    raise FormatError(f"{path}:{lineno}: invalid palette index {tok!r}") from exc
                if not (0 <= idx <= 31):
                    raise FormatError(f"{path}:{lineno}: palette index {idx} out of range 0..31")
                parsed_pal.append(idx)
            pal = parsed_pal
            continue

        if head == "anchor":
            if rows:
                raise FormatError(f"{path}:{lineno}: 'anchor' must appear before pixel rows")
            if anchor is not None:
                raise FormatError(f"{path}:{lineno}: duplicate 'anchor' directive")
            if len(tokens) != 3:
                raise FormatError(f"{path}:{lineno}: expected 'anchor X Y', got {raw!r}")
            try:
                ax = int(tokens[1], 10)
                ay = int(tokens[2], 10)
            except ValueError as exc:
                raise FormatError(f"{path}:{lineno}: invalid integer in 'anchor': {raw!r}") from exc
            anchor = (ax, ay)
            continue

        # Otherwise must be a pixel row (no spaces, pure hex digits 0-F)
        if len(tokens) != 1:
            raise FormatError(f"{path}:{lineno}: malformed directive or row: {raw!r}")
        if width is None or height is None:
            raise FormatError(f"{path}:{lineno}: pixel row before 'size W H'")
        if pal is None:
            raise FormatError(f"{path}:{lineno}: pixel row before 'pal ...'")

        row_str = tokens[0]
        if len(row_str) != width:
            raise FormatError(
                f"{path}:{lineno}: row {len(rows)} has length {len(row_str)}, expected {width}"
            )
        row_vals: list[int] = []
        for col, ch in enumerate(row_str):
            if ch not in "0123456789ABCDEFabcdef":
                raise FormatError(
                    f"{path}:{lineno}: invalid hex digit {ch!r} at column {col + 1}"
                )
            row_vals.append(int(ch, 16))
        rows.append(row_vals)

    if width is None or height is None:
        raise FormatError(f"{path}: missing 'size W H' directive")
    if pal is None:
        raise FormatError(f"{path}: missing 'pal' directive")
    if anchor is None:
        anchor = (0, 0)
    if not (0 <= anchor[0] < width and 0 <= anchor[1] < height):
        raise FormatError(
            f"{path}: anchor {anchor} out of bounds for {width}x{height} sprite"
        )
    if len(rows) != height:
        raise FormatError(f"{path}: expected {height} pixel rows, got {len(rows)}")

    return Sprite(path=path, width=width, height=height, pal=pal, anchor=anchor, rows=rows)


class Canvas:
    """Simple RGBA pixel buffer with integer nearest-neighbor scaling and PNG export."""

    def __init__(self, width: int, height: int, fill: RGBA = (0, 0, 0, 0)) -> None:
        self.width = width
        self.height = height
        self.pixels = bytearray(fill) * (width * height)

    @classmethod
    def checkerboard(
        cls,
        width: int,
        height: int,
        cell: int = 4,
        c1: RGBA = (46, 50, 64, 255),
        c2: RGBA = (58, 62, 78, 255),
    ) -> "Canvas":
        canvas = cls(width, height)
        buf = canvas.pixels
        for y in range(height):
            cy = (y // cell) & 1
            row_off = y * width * 4
            for x in range(width):
                color = c1 if ((x // cell) & 1) == cy else c2
                off = row_off + x * 4
                buf[off : off + 4] = bytes(color)
        return canvas

    def set_px(self, x: int, y: int, color: RGBA) -> None:
        if 0 <= x < self.width and 0 <= y < self.height:
            off = (y * self.width + x) * 4
            self.pixels[off : off + 4] = bytes(color)

    def fill_rect(self, x: int, y: int, w: int, h: int, color: RGBA) -> None:
        x0 = max(0, x)
        y0 = max(0, y)
        x1 = min(self.width, x + w)
        y1 = min(self.height, y + h)
        row_bytes = bytes(color) * max(0, x1 - x0)
        for py in range(y0, y1):
            off = (py * self.width + x0) * 4
            self.pixels[off : off + len(row_bytes)] = row_bytes

    def draw_rect_outline(self, x: int, y: int, w: int, h: int, color: RGBA) -> None:
        if w <= 0 or h <= 0:
            return
        self.fill_rect(x, y, w, 1, color)
        self.fill_rect(x, y + h - 1, w, 1, color)
        self.fill_rect(x, y, 1, h, color)
        self.fill_rect(x + w - 1, y, 1, h, color)

    def blit_sprite(
        self,
        sprite: Sprite,
        palette: Palette,
        x: int,
        y: int,
        *,
        use_anchor: bool = False,
        flip_x: bool = False,
        src_rect: tuple[int, int, int, int] | None = None,
    ) -> None:
        """Blit sprite (or sub-rectangle sx,sy,sw,sh) onto canvas; local 0 is transparent."""
        ox = x - (sprite.anchor[0] if use_anchor else 0)
        oy = y - (sprite.anchor[1] if use_anchor else 0)
        if src_rect is None:
            sx, sy, sw, sh = 0, 0, sprite.width, sprite.height
        else:
            sx, sy, sw, sh = src_rect

        for ry in range(sh):
            py = oy + ry
            if not (0 <= py < self.height):
                continue
            src_row = sprite.rows[sy + ry]
            for rx in range(sw):
                px = ox + rx
                if not (0 <= px < self.width):
                    continue
                col_idx = sx + (sw - 1 - rx if flip_x else rx)
                local_idx = src_row[col_idx]
                if local_idx == 0:
                    continue
                r, g, b = palette[sprite.pal[local_idx]]
                off = (py * self.width + px) * 4
                self.pixels[off] = r
                self.pixels[off + 1] = g
                self.pixels[off + 2] = b
                self.pixels[off + 3] = 255

    def blit_9slice(
        self,
        sprite: Sprite,
        palette: Palette,
        x: int,
        y: int,
        w: int,
        h: int,
    ) -> None:
        """Draw a 3x3 9-slice sprite (e.g. 48x48 -> 16x16 tiles) stretched/tiled to w x h."""
        tw = sprite.width // 3
        th = sprite.height // 3
        # Corners
        self.blit_sprite(sprite, palette, x, y, src_rect=(0, 0, tw, th))
        self.blit_sprite(sprite, palette, x + w - tw, y, src_rect=(2 * tw, 0, tw, th))
        self.blit_sprite(sprite, palette, x, y + h - th, src_rect=(0, 2 * th, tw, th))
        self.blit_sprite(sprite, palette, x + w - tw, y + h - th, src_rect=(2 * tw, 2 * th, tw, th))

        # Top & bottom edges
        for cx in range(x + tw, x + w - tw, tw):
            seg_w = min(tw, (x + w - tw) - cx)
            self.blit_sprite(sprite, palette, cx, y, src_rect=(tw, 0, seg_w, th))
            self.blit_sprite(sprite, palette, cx, y + h - th, src_rect=(tw, 2 * th, seg_w, th))

        # Left & right edges
        for cy in range(y + th, y + h - th, th):
            seg_h = min(th, (y + h - th) - cy)
            self.blit_sprite(sprite, palette, x, cy, src_rect=(0, th, tw, seg_h))
            self.blit_sprite(sprite, palette, x + w - tw, cy, src_rect=(2 * tw, th, tw, seg_h))

        # Center fill
        for cy in range(y + th, y + h - th, th):
            seg_h = min(th, (y + h - th) - cy)
            for cx in range(x + tw, x + w - tw, tw):
                seg_w = min(tw, (x + w - tw) - cx)
                self.blit_sprite(sprite, palette, cx, cy, src_rect=(tw, th, seg_w, seg_h))

    def draw_text(
        self,
        x: int,
        y: int,
        text: str,
        color: RGBA = (244, 244, 240, 255),
        shadow: RGBA | None = (24, 28, 38, 255),
    ) -> None:
        """Render tiny 3x5 uppercase bitmap text for sheet/preview labels."""
        cx = x
        for ch in text.upper():
            glyph = _TINY_FONT.get(ch, _TINY_FONT[" "])
            for gy, row in enumerate(glyph):
                for gx, bit in enumerate(row):
                    if bit == "1":
                        if shadow is not None:
                            self.set_px(cx + gx + 1, y + gy + 1, shadow)
                        self.set_px(cx + gx, y + gy, color)
            cx += 4

    def scale(self, factor: int) -> "Canvas":
        if factor <= 1:
            return self
        sw, sh = self.width * factor, self.height * factor
        out = Canvas(sw, sh)
        src = self.pixels
        dst = out.pixels
        for y in range(self.height):
            row_scaled = bytearray()
            row_off = y * self.width * 4
            for x in range(self.width):
                px = src[row_off + x * 4 : row_off + x * 4 + 4]
                row_scaled.extend(px * factor)
            for dy in range(factor):
                dst_off = (y * factor + dy) * sw * 4
                dst[dst_off : dst_off + len(row_scaled)] = row_scaled
        return out

    def write_png(self, path: Path, scale: int = 1) -> None:
        canvas = self.scale(scale) if scale > 1 else self
        raw = bytearray()
        stride = canvas.width * 4
        for y in range(canvas.height):
            raw.append(0)  # PNG filter type 0 (None)
            off = y * stride
            raw.extend(canvas.pixels[off : off + stride])

        def chunk(tag: bytes, data: bytes) -> bytes:
            crc = zlib.crc32(tag + data) & 0xFFFFFFFF
            return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", crc)

        ihdr = struct.pack(">IIBBBBB", canvas.width, canvas.height, 8, 6, 0, 0, 0)
        idat = zlib.compress(bytes(raw), level=6)
        png_bytes = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", idat) + chunk(b"IEND", b"")
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(png_bytes)


def make_contact_sheet(
    sprites: Sequence[Sprite],
    palette: Palette,
    *,
    cols: int = 4,
    pad: int = 8,
    label_height: int = 8,
    bg_mode: str = "checker",
) -> Canvas:
    """Arrange sprites into a labeled grid contact sheet."""
    if not sprites:
        raise ValueError("No sprites to render")
    cell_w = max(s.width for s in sprites)
    cell_h = max(s.height for s in sprites) + label_height
    cols = max(1, min(cols, len(sprites)))
    rows = (len(sprites) + cols - 1) // cols
    total_w = pad + cols * (cell_w + pad)
    total_h = pad + rows * (cell_h + pad)

    if bg_mode == "checker":
        canvas = Canvas.checkerboard(total_w, total_h, cell=4)
    elif bg_mode == "transparent":
        canvas = Canvas(total_w, total_h, (0, 0, 0, 0))
    else:
        rgb = _parse_hex_rgb(bg_mode, "--bg")
        canvas = Canvas(total_w, total_h, (*rgb, 255))

    for i, sp in enumerate(sprites):
        c = i % cols
        r = i // cols
        x = pad + c * (cell_w + pad)
        y = pad + r * (cell_h + pad)
        canvas.draw_text(x, y, sp.path.stem)
        canvas.blit_sprite(sp, palette, x, y + label_height)
    return canvas


def render_single_sprite(sprite: Sprite, palette: Palette, bg_mode: str = "checker") -> Canvas:
    if bg_mode == "checker":
        canvas = Canvas.checkerboard(sprite.width, sprite.height, cell=4)
    elif bg_mode == "transparent":
        canvas = Canvas(sprite.width, sprite.height, (0, 0, 0, 0))
    else:
        rgb = _parse_hex_rgb(bg_mode, "--bg")
        canvas = Canvas(sprite.width, sprite.height, (*rgb, 255))
    canvas.blit_sprite(sprite, palette, 0, 0)
    return canvas


def _collect_sprites_from_path(target: Path) -> list[Path]:
    if target.is_file():
        if target.name == "anim.txt":
            # Parse anim.txt and return referenced frames
            frames: list[Path] = []
            for raw in target.read_text(encoding="utf-8").splitlines():
                line = raw.strip()
                if not line or line.startswith("#"):
                    continue
                parts = line.split()
                if len(parts) >= 2:
                    name, count = parts[0], int(parts[1])
                    for idx in range(count):
                        frames.append(target.parent / f"{name}_{idx}.txt")
            return frames
        return [target]
    if target.is_dir():
        return sorted(
            p for p in target.rglob("*.txt")
            if p.name not in {"palette.txt", "anim.txt", "arena.txt"}
        )
    raise FormatError(f"{target}: path does not exist")


def load_font(path: Path) -> Sprite:
    sizes = {"small5x7": (5, 7), "body6x10": (6, 10), "title12x12": (12, 12)}
    w, h = sizes[path.stem]
    rows = [[0] * (16 * (w + 2)) for _ in range(6 * (h + 2))]
    seen = set()
    lines = iter(path.read_text().splitlines())
    for header in lines:
        if not header or header.startswith("#"):
            continue
        if header == "char SPACE":
            header = "char  "
        if len(header) != 6 or not header.startswith("char ") or header in seen:
            raise FormatError(f"{path}: bad or repeated glyph {header!r}")
        seen.add(header)
        i = ord(header[-1]) - 32
        if not 0 <= i < 95:
            raise FormatError(f"{path}: non-ASCII glyph")
        for y in range(h):
            row = next(lines, "")
            if len(row) != w or set(row) - set(".#"):
                raise FormatError(f"{path}: malformed {header} row {y}")
            for x, bit in enumerate(row):
                rows[i // 16 * (h + 2) + y][i % 16 * (w + 2) + x] = int(bit == "#")
    if len(seen) != 95:
        raise FormatError(f"{path}: missing glyphs")
    return Sprite(path, len(rows[0]), len(rows), [0, 6], (0, 0), rows)


def load_map(path: Path) -> Sprite:
    lines = [s.strip() for s in path.read_text().splitlines()
             if s.strip() and not s.lstrip().startswith("#")]
    if len(lines) == 1 and lines[0].startswith("gradient "):
        _, top, bottom, mode = lines[0].split()
        if mode != "dither" or not all(0 <= int(n) < 32 for n in (top, bottom)):
            raise FormatError(f"{path}: invalid gradient")
        rows = [[1 + int(y * 8 > ((x * 5 + y * 3) % 8) * 360)
                 for x in range(640)] for y in range(360)]
        return Sprite(path, 640, 360, [0, int(top), int(bottom)], (0, 0), rows)
    if not lines or lines[0].split() != ["size", "20", "12"] or len(lines) != 13:
        raise FormatError(f"{path}: expected 20x12 map")
    tiles = load_sprite(path.with_name("tiles.txt"))
    if tiles.width % 32 or tiles.height % 32:
        raise FormatError(f"{path}: incomplete tiles")
    rows = [[0] * 640 for _ in range(384)]
    for j, line in enumerate(lines[1:]):
        line = "".join(line.split())
        if len(line) != 40:
            raise FormatError(f"{path}: expected 20 tiles on row {j}")
        for i in range(20):
            token = line[i*2:i*2+2]
            if token == "..":
                continue
            y, x = divmod(int(token, 16), tiles.width // 32)
            if y < 0 or y >= tiles.height // 32:
                raise FormatError(f"{path}: bad tile {token}")
            for k in range(32):
                rows[32*j+k][32*i:32*i+32] = tiles.rows[32*y+k][32*x:32*x+32]
    return Sprite(path, 640, 384, tiles.pal, (0, 0), rows)


def preview(path: Path) -> Sprite:
    if path.suffix == ".map":
        return load_map(path)
    if path.stem in {"small5x7", "body6x10", "title12x12"}:
        return load_font(path)
    return load_sprite(path)


def validate_paths(paths: Iterable[Path], palette_path: Path | None = None) -> tuple[int, list[str]]:
    """Validate palette (if found/specified) and all sprite paths. Returns (ok_count, errors)."""
    errors: list[str] = []
    ok_count = 0

    if palette_path is not None:
        try:
            load_palette(palette_path)
            ok_count += 1
        except FormatError as exc:
            errors.append(str(exc))

    for p in paths:
        try:
            if p.name == "palette.txt":
                load_palette(p)
            else:
                preview(p)
            ok_count += 1
        except FormatError as exc:
            errors.append(str(exc))
    return ok_count, errors


def default_output(target: Path) -> Path:
    """build/pixview/<path>.png in the version folder, never next to the art:
    tests/test_assets.c rejects any file under sprites/ or arenas/ that is
    not an asset, so a preview left there would fail the build."""
    root = Path(__file__).resolve().parent.parent
    resolved = target.resolve()
    try:
        parts = resolved.relative_to(root).parts
    except ValueError:
        parts = (resolved.name,)
    name = "_".join(parts) or "preview"
    return root / "build" / "pixview" / Path(name).with_suffix(".png").name


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Render and validate hex-grid pixel art sprites.")
    parser.add_argument("inputs", nargs="+", type=Path, help="Sprite .txt files, anim.txt, or directories")
    parser.add_argument("-o", "--output", type=Path, help="Output PNG path (default: build/pixview/<input>.png)")
    parser.add_argument("-p", "--palette", type=Path, default=None, help="Path to sprites/palette.txt")
    parser.add_argument("-s", "--scale", type=int, default=4, help="Integer PNG scale factor (default: 4)")
    parser.add_argument("--cols", type=int, default=4, help="Contact sheet columns (default: 4)")
    parser.add_argument("--bg", default="checker", help="Background: checker, transparent, or RRGGBB")
    parser.add_argument("--validate", action="store_true", help="Validate format only (exit non-zero on error)")
    args = parser.parse_args(argv)

    pal_path = args.palette or find_palette(args.inputs[0])
    sprite_files: list[Path] = []
    for inp in args.inputs:
        if inp.is_file() and inp.name == "palette.txt":
            pal_path = inp
        else:
            sprite_files.extend(_collect_sprites_from_path(inp))

    if not args.validate and args.output is None:
        args.output = default_output(args.inputs[0])
    if args.validate:
        ok_count, errors = validate_paths(sprite_files, pal_path)
        for err in errors:
            print(f"ERROR: {err}", file=sys.stderr)
        if errors:
            print(f"Validation FAILED: {len(errors)} error(s), {ok_count} valid file(s).", file=sys.stderr)
            return 1
        print(f"Validation OK: {ok_count} file(s) valid.")
        if args.output is None:
            return 0

    if pal_path is not None:
        palette, _ = load_palette(pal_path)
    else:
        palette = [(r, g, b) for r, g, b, _ in DEFAULT_PALETTE]

    sprites = [preview(p) for p in sprite_files]
    if not sprites and pal_path:
        canvas = Canvas(128, 64)
        for i, rgb in enumerate(palette):
            for y in range(16):
                start = ((i // 8 * 16 + y) * 128 + i % 8 * 16) * 4
                canvas.pixels[start:start+64] = bytes((*rgb, 255)) * 16
    elif len(sprites) == 1:
        canvas = render_single_sprite(sprites[0], palette, bg_mode=args.bg)
    else:
        canvas = make_contact_sheet(sprites, palette, cols=args.cols, bg_mode=args.bg)

    assert args.output is not None
    canvas.write_png(args.output, scale=args.scale)
    print(f"Wrote {args.output} ({canvas.width * args.scale}x{canvas.height * args.scale})")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError) as error:
        sys.exit(str(error))
