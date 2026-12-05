#!/usr/bin/env python3
"""Check a built .geode: does it hold every platform, and can the iOS loader unpack it?

Two things go wrong often enough to be worth a check:

  * a platform is missing from the package (a build failed, or the merge skipped it) - the game
    then says "No binary could be found for current platform" on that device;
  * the package is zstd compressed (method 93). Geode 5.x unpacks .geode files with minizip and
    the iOS loader has no zstd at all, so it lists the entries and extracts none of them, which
    looks exactly like a missing binary. Only stored (0) and deflate (8) are safe.

Usage:
    python tools/check_package.py path/to/output
    python tools/check_package.py alternate.altflow.geode
"""
import glob
import json
import os
import sys
import zipfile

SAFE_METHODS = {zipfile.ZIP_STORED, zipfile.ZIP_DEFLATED}
METHOD_NAMES = {
    zipfile.ZIP_STORED: "store",
    zipfile.ZIP_DEFLATED: "deflate",
    12: "bzip2",
    14: "lzma",
    93: "zstd",
    95: "xz",
}

# the binary each platform loads, by the suffix Geode gives it
PLATFORMS = [
    ("Windows", ".dll"),
    ("macOS", ".dylib"),
    ("iOS", ".ios.dylib"),
    ("Android 64-bit (ARM64)", ".android64.so"),
    ("Android 32-bit (ARMv7)", ".android32.so"),
]


def find_packages(target):
    if os.path.isfile(target):
        return [target]
    return sorted(glob.glob(os.path.join(target, "**", "*.geode"), recursive=True))


def has_binary(names, suffix):
    """macOS ships .dylib, iOS ships .ios.dylib: keep them apart."""
    for name in names:
        if not name.endswith(suffix):
            continue
        if suffix == ".dylib" and name.endswith(".ios.dylib"):
            continue
        return True
    return False


def check(path):
    """Returns (lines, problems) for one .geode file."""
    lines = []
    problems = []
    with zipfile.ZipFile(path) as archive:
        names = archive.namelist()
        methods = {item.compress_type for item in archive.infolist()}
        # only the central directory is read here on purpose: a zstd package cannot be unpacked
        # by python (or by the loader), so reading mod.json out of it may fail
        try:
            info = json.loads(archive.read("mod.json"))
            title = f"{info.get('name')} {info.get('version')}"
        except Exception:
            info = {}
            title = "mod.json could not be read"

    lines.append(f"`{os.path.basename(path)}` - {title}")
    lines.append("")

    unsafe = sorted(method for method in methods if method not in SAFE_METHODS)
    readable = ", ".join(METHOD_NAMES.get(method, str(method)) for method in sorted(methods))
    if unsafe:
        problems.append(f"{path}: compressed with {readable}, the iOS loader cannot read that")
        lines.append(f"- [MISSING] compression: {readable} (the iOS loader needs store or deflate)")
    else:
        lines.append(f"- [ok] compression: {readable}")

    for label, suffix in PLATFORMS:
        if has_binary(names, suffix):
            lines.append(f"- [ok] {label}")
        else:
            problems.append(f"{path}: no {label} binary ({suffix}) in the package")
            lines.append(f"- [MISSING] {label} ({suffix})")

    has_logo = "logo.png" in names
    lines.append(f"- {'[ok]' if has_logo else '[none]'} logo.png")
    if not has_logo:
        print("::warning title=Alt Flow::No logo.png in the package - add your image to the repo "
              "as logo-source.webp (or .png/.jpg) and run again")

    lines += ["", "<details><summary>files</summary>", "", *[f"- {n}" for n in names], "", "</details>"]
    return lines, problems


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2

    targets = []
    for argument in argv[1:]:
        targets.extend(find_packages(argument))
    if not targets:
        print("::error title=Alt Flow::No .geode file found in the build output")
        return 1

    lines = ["## Alt Flow package", ""]
    problems = []
    for target in targets:
        file_lines, file_problems = check(target)
        lines += file_lines + [""]
        problems += file_problems

    text = "\n".join(lines) + "\n"
    print(text)
    summary = os.environ.get("GITHUB_STEP_SUMMARY")
    if summary:
        with open(summary, "a", encoding="utf-8") as f:
            f.write(text)

    for problem in problems:
        print(f"::error title=Alt Flow::{problem} - open that platform's job above and read its compile error")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
