#!/usr/bin/env python3
"""Compile i18n/*.yml into C++ string tables.

Adding a language is adding one YAML file: this script derives the language
enum, the string tables and the glyph list for the font generator from the
files that exist. English (en.yml) is the base; every key must exist there.

Usage:
  i18n_gen.py generate --out DIR i18n/*.yml   write i18n_strings.hpp/.cpp
  i18n_gen.py check i18n/*.yml                coverage report, exit 1 on errors
  i18n_gen.py glyphs i18n/*.yml               print every character used
"""

from __future__ import annotations

import argparse
import pathlib
import re
import sys

import yaml

BASE = "en"

# Enum values are fixed by this list so existing values never shift when a
# language is added (the value is stored in NVS and written by Home Assistant).
# Append new codes at the end; never reorder.
CODES = ["en", "de", "fr", "es", "it", "nl", "pl", "pt", "sv", "da", "nb", "fi", "cs", "hu"]

# Plural rule per language: C++ expression on `n` that selects the "one" form.
# Languages with more than two forms (pl, cs) need a richer rule before use.
PLURAL_ONE = {
    "en": "n == 1", "de": "n == 1", "nl": "n == 1", "sv": "n == 1", "da": "n == 1",
    "nb": "n == 1", "fi": "n == 1", "it": "n == 1", "es": "n == 1", "pt": "n == 1",
    "hu": "n == 1", "fr": "n <= 1",
}

KEY_RE = re.compile(r"^[a-z][a-z0-9_]*$")


class I18nError(Exception):
    pass


def flatten(node: dict, prefix: str = "") -> dict[str, object]:
    out: dict[str, object] = {}
    for key, value in node.items():
        if not isinstance(key, str) or not KEY_RE.match(key):
            raise I18nError(f"invalid key {prefix}{key!r}: use lower_snake_case")
        full = f"{prefix}{key}"
        if isinstance(value, dict) and set(value) <= {"one", "other"} and "other" in value:
            out[full] = {"one": str(value.get("one", value["other"])), "other": str(value["other"])}
        elif isinstance(value, dict):
            out.update(flatten(value, full + "."))
        elif isinstance(value, list):
            out[full] = [str(v) for v in value]
        elif value is None:
            raise I18nError(f"{full}: empty value")
        else:
            out[full] = str(value)
    return out


class Language:
    def __init__(self, path: pathlib.Path):
        with path.open(encoding="utf-8") as f:
            data = yaml.safe_load(f) or {}
        meta = data.pop("_meta", None)
        if not isinstance(meta, dict):
            raise I18nError(f"{path}: missing _meta block")
        self.path = path
        self.code = str(meta.get("code", path.stem))
        if self.code != path.stem:
            raise I18nError(f"{path}: _meta.code '{self.code}' must match the file name")
        if self.code not in CODES:
            raise I18nError(f"{path}: unknown code '{self.code}'; append it to CODES in {__file__}")
        if self.code not in PLURAL_ONE:
            raise I18nError(f"{path}: no plural rule for '{self.code}'; add one to PLURAL_ONE")
        self.name = str(meta.get("name", self.code))
        self.complete = bool(meta.get("complete", False))
        self.hour24 = bool(meta.get("hour24", True))
        self.strings = flatten(data)


def load(paths: list[str]) -> list[Language]:
    langs = [Language(pathlib.Path(p)) for p in paths]
    if not any(lang.code == BASE for lang in langs):
        raise I18nError(f"{BASE}.yml is required")
    langs.sort(key=lambda lang: CODES.index(lang.code))
    return langs


def kind(value: object) -> str:
    if isinstance(value, list):
        return "list"
    if isinstance(value, dict):
        return "plural"
    return "str"


def validate(langs: list[Language]) -> tuple[list[str], list[str]]:
    """Returns (errors, warnings)."""
    base = langs[0].strings
    errors: list[str] = []
    warnings: list[str] = []
    for lang in langs[1:]:
        for key, value in lang.strings.items():
            if key not in base:
                errors.append(f"{lang.code}: '{key}' is not in {BASE}.yml (stale or typo)")
                continue
            if kind(value) != kind(base[key]):
                errors.append(f"{lang.code}: '{key}' is a {kind(value)}, {BASE}.yml has a {kind(base[key])}")
            elif isinstance(value, list) and len(value) != len(base[key]):  # type: ignore[arg-type]
                errors.append(f"{lang.code}: '{key}' has {len(value)} items, {BASE}.yml has {len(base[key])}")  # type: ignore[arg-type]
            else:
                missing = set(re.findall(r"{\w+}", str(base[key]))) - set(re.findall(r"{\w+}", str(value)))
                if missing:
                    warnings.append(f"{lang.code}: '{key}' does not use {', '.join(sorted(missing))}")
        missing_keys = [k for k in base if k not in lang.strings]
        if missing_keys:
            msg = f"{lang.code}: {len(missing_keys)} missing key(s): {', '.join(missing_keys)}"
            (errors if lang.complete else warnings).append(msg)
    return errors, warnings


def ident(key: str) -> str:
    return key.replace(".", "_")


def cstr(text: str) -> str:
    out = []
    for ch in text:
        if ch in '"\\':
            out.append("\\" + ch)
        elif ch == "\n":
            out.append("\\n")
        elif ord(ch) < 0x20:
            raise I18nError(f"control character in {text!r}")
        else:
            out.append(ch)
    return '"' + "".join(out) + '"'


def generate(langs: list[Language], out: pathlib.Path) -> None:
    base = langs[0].strings
    strs = [k for k, v in base.items() if kind(v) == "str"]
    lists = [k for k, v in base.items() if kind(v) == "list"]
    plurals = [k for k, v in base.items() if kind(v) == "plural"]

    hpp = [
        "// Generated by tools/i18n_gen.py from i18n/*.yml. Do not edit.",
        "#pragma once",
        "",
        "#include <array>",
        "#include <cstdint>",
        "",
        "namespace hamd::i18n {",
        "",
        "enum class Lang : uint8_t {",
        *[f"    {lang.code} = {CODES.index(lang.code)}," for lang in langs],
        "};",
        "",
        "enum class Str : uint16_t {",
        *[f"    {ident(k)}," for k in strs],
        "    Count",
        "};",
        "",
        "enum class StrList : uint16_t {",
        *[f"    {ident(k)}," for k in lists],
        "    Count",
        "};",
        "",
        "enum class Plural : uint16_t {",
        *[f"    {ident(k)}," for k in plurals],
        "    Count",
        "};",
        "",
        "struct LangInfo {",
        "    Lang lang;",
        "    const char* code;",
        "    const char* name;",
        "    bool hour24;",
        "};",
        "",
        f"inline constexpr std::array<LangInfo, {len(langs)}> kLanguages = {{{{",
        *[f'    {{Lang::{lang.code}, "{lang.code}", {cstr(lang.name)}, {str(lang.hour24).lower()}}},' for lang in langs],
        "}};",
        "",
        "namespace detail {",
        "struct ListRef {",
        "    const char* const* items;",
        "    uint8_t size;",
        "};",
        "struct PluralRef {",
        "    const char* one;",
        "    const char* other;",
        "};",
        "struct Table {",
        "    const char* const* strs;",
        "    const ListRef* lists;",
        "    const PluralRef* plurals;",
        "    bool (*isOne)(int32_t n);",
        "};",
        "// Indexed like kLanguages. Entries are nullptr where a language lacks a key.",
        f"extern const std::array<Table, {len(langs)}> kTables;",
        "}  // namespace detail",
        "",
        "}  // namespace hamd::i18n",
        "",
    ]

    cpp = [
        "// Generated by tools/i18n_gen.py from i18n/*.yml. Do not edit.",
        '#include "i18n_strings.hpp"',
        "",
        "// NOLINTBEGIN",
        "namespace hamd::i18n::detail {",
        "namespace {",
        "",
    ]
    for lang in langs:
        c = lang.code
        s = lang.strings
        cpp.append(f"// ---- {c}: {lang.name}")
        cpp.append(f"const char* const kStrs_{c}[] = {{")
        for k in strs:
            cpp.append(f"    {cstr(s[k]) if k in s else 'nullptr'},  // {k}")  # type: ignore[arg-type]
        cpp.append("    nullptr,")
        cpp.append("};")
        for k in lists:
            if k in s:
                items = ", ".join(cstr(x) for x in s[k])  # type: ignore[union-attr]
                cpp.append(f"const char* const kList_{c}_{ident(k)}[] = {{{items}}};")
        cpp.append(f"const ListRef kLists_{c}[] = {{")
        for k in lists:
            if k in s:
                cpp.append(f"    {{kList_{c}_{ident(k)}, {len(s[k])}}},  // {k}")  # type: ignore[arg-type]
            else:
                cpp.append(f"    {{nullptr, 0}},  // {k}")
        cpp.append("    {nullptr, 0},")
        cpp.append("};")
        cpp.append(f"const PluralRef kPlurals_{c}[] = {{")
        for k in plurals:
            if k in s:
                p = s[k]
                cpp.append(f"    {{{cstr(p['one'])}, {cstr(p['other'])}}},  // {k}")  # type: ignore[index]
            else:
                cpp.append(f"    {{nullptr, nullptr}},  // {k}")
        cpp.append("    {nullptr, nullptr},")
        cpp.append("};")
        cpp.append(f"bool isOne_{c}(int32_t n) {{ return {PLURAL_ONE[c]}; }}")
        cpp.append("")
    cpp += [
        "}  // namespace",
        "",
        f"const std::array<Table, {len(langs)}> kTables = {{{{",
        *[f"    {{kStrs_{lang.code}, kLists_{lang.code}, kPlurals_{lang.code}, isOne_{lang.code}}}," for lang in langs],
        "}};",
        "",
        "}  // namespace hamd::i18n::detail",
        "// NOLINTEND",
        "",
    ]

    out.mkdir(parents=True, exist_ok=True)
    write_if_changed(out / "i18n_strings.hpp", "\n".join(hpp))
    write_if_changed(out / "i18n_strings.cpp", "\n".join(cpp))


def write_if_changed(path: pathlib.Path, text: str) -> None:
    if path.exists() and path.read_text(encoding="utf-8") == text:
        return
    path.write_text(text, encoding="utf-8")


def all_text(value: object) -> str:
    if isinstance(value, list):
        return "".join(value)
    if isinstance(value, dict):
        return "".join(value.values())
    return str(value)


def glyphs(langs: list[Language]) -> str:
    chars: set[str] = set()
    for lang in langs:
        chars.update(lang.name)
        for value in lang.strings.values():
            chars.update(all_text(value))
    return "".join(sorted(chars))


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("command", choices=["generate", "check", "glyphs"])
    parser.add_argument("files", nargs="+")
    parser.add_argument("--out", type=pathlib.Path)
    args = parser.parse_args()

    try:
        langs = load(args.files)
        errors, warnings = validate(langs)
    except (I18nError, yaml.YAMLError) as e:
        print(f"i18n: {e}", file=sys.stderr)
        return 1

    if args.command == "glyphs":
        sys.stdout.write(glyphs(langs))
        return 0

    for w in warnings:
        print(f"i18n warning: {w}", file=sys.stderr)
    for e in errors:
        print(f"i18n error: {e}", file=sys.stderr)
    if errors:
        return 1

    if args.command == "check":
        total = len(langs[0].strings)
        for lang in langs:
            have = sum(1 for k in langs[0].strings if k in lang.strings)
            flag = "complete" if lang.complete else "partial"
            print(f"{lang.code} ({lang.name}): {have}/{total} keys, {flag}")
        return 0

    if args.out is None:
        parser.error("generate needs --out")
    generate(langs, args.out)
    return 0


if __name__ == "__main__":
    sys.exit(main())
