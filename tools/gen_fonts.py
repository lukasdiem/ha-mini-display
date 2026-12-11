#!/usr/bin/env python3
"""Generate the LVGL fonts in firmware/components/ui/fonts from Inter.

The text fonts contain printable ASCII plus every character used in i18n/*.yml,
so a new language gets its letters (ä, é, ł, ...) by re-running this script.
The big clock fonts only contain digits.

Usage:
  tools/gen_fonts.py generate   download Inter (pinned), run lv_font_conv (needs node/npx)
  tools/gen_fonts.py check      offline: fail if a character used in i18n/*.yml is
                                missing from the committed fonts
"""

from __future__ import annotations

import hashlib
import io
import pathlib
import re
import subprocess
import sys
import urllib.request
import zipfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
OUT = ROOT / "firmware/components/ui/fonts"
CACHE = ROOT / "build/font-cache"

INTER_URL = "https://github.com/rsms/inter/releases/download/v4.1/Inter-4.1.zip"
INTER_SHA256 = "9883fdd4a49d4fb66bd8177ba6625ef9a64aa45899767dde3d36aa425756b11e"
LV_FONT_CONV = "lv_font_conv@1.5.3"

ASCII = "".join(chr(c) for c in range(0x20, 0x7F))
EXTRA = "°€–·…"  # degree, euro, en dash, middle dot, ellipsis
DIGITS = "0123456789:-"

# name, ttf inside the zip, size px, glyph set ("text" or "digits")
FONTS = [
    ("inter_11_semibold", "extras/ttf/Inter-SemiBold.ttf", 11, "text"),
    ("inter_13_medium", "extras/ttf/Inter-Medium.ttf", 13, "text"),
    ("inter_15_bold", "extras/ttf/Inter-Bold.ttf", 15, "text"),
    ("inter_17_semibold", "extras/ttf/Inter-SemiBold.ttf", 17, "text"),
    ("inter_22_bold", "extras/ttf/Inter-Bold.ttf", 22, "text"),
    ("inter_display_40_bold", "extras/ttf/InterDisplay-Bold.ttf", 40, "digits"),
    ("inter_display_104_bold", "extras/ttf/InterDisplay-Bold.ttf", 104, "digits"),
    ("inter_display_104_light", "extras/ttf/InterDisplay-Light.ttf", 104, "digits"),
]


def i18n_glyphs() -> str:
    files = sorted(str(p) for p in (ROOT / "i18n").glob("*.yml"))
    out = subprocess.run(
        [sys.executable, str(ROOT / "tools/i18n_gen.py"), "glyphs", *files],
        check=True, capture_output=True, text=True, encoding="utf-8",
    )
    return out.stdout


def text_glyphs() -> str:
    return "".join(sorted(set(ASCII + EXTRA + i18n_glyphs())))


def fetch_inter() -> pathlib.Path:
    CACHE.mkdir(parents=True, exist_ok=True)
    marker = CACHE / "inter" / INTER_SHA256
    if not marker.exists():
        with urllib.request.urlopen(INTER_URL, timeout=60) as resp:  # noqa: S310 (fixed https URL)
            data = resp.read()
        digest = hashlib.sha256(data).hexdigest()
        if digest != INTER_SHA256:
            sys.exit(f"Inter download hash mismatch: {digest}")
        zipfile.ZipFile(io.BytesIO(data)).extractall(CACHE / "inter")
        marker.touch()
    return CACHE / "inter"


def generate() -> None:
    inter = fetch_inter()
    text = text_glyphs()
    for name, ttf, size, kind in FONTS:
        symbols = text if kind == "text" else DIGITS
        cmd = [
            "npx", "--yes", LV_FONT_CONV,
            "--font", str(inter / ttf), "--symbols", symbols,
            "--size", str(size), "--bpp", "4", "--format", "lvgl", "--no-compress",
            "--lv-include", "lvgl.h", "--lv-font-name", name,
            "-o", str(OUT / f"{name}.c"),
        ]
        print(f"{name}: {len(symbols)} glyphs")
        subprocess.run(cmd, check=True)
        # lv_font_conv writes the absolute font path into the header; keep the
        # output identical on every machine.
        path = OUT / f"{name}.c"
        text_out = path.read_text(encoding="utf-8").replace(str(inter) + "/", "").replace(str(ROOT) + "/", "")
        path.write_text(text_out, encoding="utf-8")


def committed_symbols(path: pathlib.Path) -> str:
    m = re.search(r"--symbols (.*?) --size", path.read_text(encoding="utf-8"))
    return m.group(1) if m else ""


def check() -> int:
    need = set(text_glyphs())
    failed = False
    for name, _ttf, _size, kind in FONTS:
        path = OUT / f"{name}.c"
        if not path.exists():
            print(f"fonts: {path} is missing; run `make fonts`")
            failed = True
            continue
        if kind != "text":
            continue
        missing = need - set(committed_symbols(path))
        if missing:
            print(f"fonts: {name} lacks {''.join(sorted(missing))!r}; run `make fonts`")
            failed = True
    if not failed:
        print("fonts: all i18n characters are covered")
    return 1 if failed else 0


if __name__ == "__main__":
    if len(sys.argv) != 2 or sys.argv[1] not in ("generate", "check"):
        sys.exit(__doc__)
    if sys.argv[1] == "generate":
        generate()
    else:
        sys.exit(check())
