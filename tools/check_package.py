#!/usr/bin/env python3
"""Check a built .geode: does it hold every platform, and can the iOS loader unpack it?

Two things go wrong often enough to be worth a check:

  * a platform is missing from the package (a build failed, or the merge skipped it) - the game
    then says "No binary could be found for current platform" on that device;
  * the package is zstd compressed (method 93). Geode 5.x unpacks .geode files with minizip and
    the iOS loader has no zstd at all, so it lists the entries and extracts none of them, which
    looks exactly like a missing binary. Only stored (0) and deflate (8) are safe.

It also checks that each packaged binary has the format its platform needs. Android 64-bit must
be a 64-bit little-endian AArch64 ELF, Android 32-bit a 32-bit little-endian ARM ELF, Windows a
PE/DLL, and macOS/iOS a Mach-O file.

Usage:
    python tools/check_package.py path/to/output
    python tools/check_package.py lumin.altflow.geode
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

# The panel's bundled Poppins fonts and their license, at the path Geode installs them to.
# Geode copies resources.files entries to resources/<mod id>/ by basename.
PANEL_RESOURCES = [
    "resources/lumin.altflow/afterflow-body.fnt",
    "resources/lumin.altflow/afterflow-body.png",
    "resources/lumin.altflow/afterflow-display.fnt",
    "resources/lumin.altflow/afterflow-display.png",
    "resources/lumin.altflow/OFL.txt",
]

ELF_EXPECTED = {
    ".android64.so": (64, 183, "AArch64"),
    ".android32.so": (32, 40, "ARM32"),
}

ELF_MACHINE_NAMES = {
    3: "x86",
    40: "ARM32",
    62: "x86_64",
    183: "AArch64",
}

MACHO_MAGICS = {
    b"\xfe\xed\xfa\xce",
    b"\xce\xfa\xed\xfe",
    b"\xfe\xed\xfa\xcf",
    b"\xcf\xfa\xed\xfe",
    b"\xca\xfe\xba\xbe",
    b"\xbe\xba\xfe\xca",
    b"\xca\xfe\xba\xbf",
    b"\xbf\xba\xfe\xca",
}


def find_packages(target):
    if os.path.isfile(target):
        return [target]
    return sorted(glob.glob(os.path.join(target, "**", "*.geode"), recursive=True))


def matching_binaries(names, suffix):
    """macOS ships .dylib, iOS ships .ios.dylib: keep them apart."""
    for name in names:
        if not name.endswith(suffix):
            continue
        if suffix == ".dylib" and name.endswith(".ios.dylib"):
            continue
        yield name


def has_binary(names, suffix):
    return any(matching_binaries(names, suffix))


def check_elf(data, bits, machine, machine_name):
    """Return None for a matching ELF header, or a short problem description."""
    header_size = 64 if bits == 64 else 52
    if len(data) < 4:
        return f"truncated ELF header ({len(data)} bytes, need at least {header_size})"
    if data[:4] != b"\x7fELF":
        return f"not an ELF file (starts with {data[:4].hex(' ') or 'nothing'})"
    if len(data) < header_size:
        return f"truncated ELF header ({len(data)} bytes, need at least {header_size})"
    expected_class = 2 if bits == 64 else 1
    if data[4] != expected_class:
        found = {1: "32-bit", 2: "64-bit"}.get(data[4], f"class {data[4]}")
        return f"ELF is {found}, need {bits}-bit"
    if data[5] != 1:
        found = {2: "big-endian"}.get(data[5], f"byte order {data[5]}")
        return f"ELF is {found}, need little-endian"
    got_machine = int.from_bytes(data[18:20], "little")
    if got_machine != machine:
        name = ELF_MACHINE_NAMES.get(got_machine, "unknown")
        return f"ELF machine is {name} ({got_machine}), need {machine_name} ({machine})"
    return None


def check_pe(data):
    if len(data) < 2 or data[:2] != b"MZ":
        return f"not a Windows DLL (starts with {data[:4].hex(' ') or 'nothing'})"
    if len(data) < 64:
        return f"truncated Windows DLL ({len(data)} bytes, need at least 64)"
    offset = int.from_bytes(data[0x3C:0x40], "little")
    if offset + 4 > len(data):
        return f"truncated Windows DLL (PE header offset {offset} is outside {len(data)} bytes)"
    if data[offset:offset + 4] != b"PE\0\0":
        return "not a Windows DLL (missing PE signature)"
    return None


def check_macho(data):
    if len(data) < 4 or data[:4] not in MACHO_MAGICS:
        return f"not a Mach-O binary (starts with {data[:4].hex(' ') or 'nothing'})"
    if len(data) < 8:
        return f"truncated Mach-O binary ({len(data)} bytes)"
    return None


def check_binary(suffix, data):
    if suffix in ELF_EXPECTED:
        bits, machine, machine_name = ELF_EXPECTED[suffix]
        return check_elf(data, bits, machine, machine_name)
    if suffix == ".dll":
        return check_pe(data)
    if suffix in (".dylib", ".ios.dylib"):
        return check_macho(data)
    return None


def check(path):
    """Returns (lines, problems) for one .geode file."""
    lines = []
    problems = []
    try:
        with zipfile.ZipFile(path) as archive:
            names = archive.namelist()
            methods = {item.compress_type for item in archive.infolist()}
            # only the central directory is read here on purpose: a zstd package cannot be unpacked
            # by python (or by the loader), so reading mod.json out of it may fail
            try:
                info = json.loads(archive.read("mod.json"))
                title = f"{info.get('name')} {info.get('version')}"
            except Exception:
                title = "mod.json could not be read"

            # Read and inspect each packaged binary while the archive is open. A damaged entry is
            # a package problem, not a reason to crash the whole check.
            binary_results = {}
            for _, suffix in PLATFORMS:
                found = list(matching_binaries(names, suffix))
                if not found:
                    continue
                results = []
                for name in found:
                    try:
                        data = archive.read(name)
                    except Exception as exc:
                        results.append((name, f"could not be read ({type(exc).__name__}: {exc})"))
                        continue
                    detail = check_binary(suffix, data)
                    results.append((name, detail))
                binary_results[suffix] = results
    except Exception as exc:
        problem = f"{path}: package could not be read ({type(exc).__name__}: {exc})"
        return [f"`{os.path.basename(path)}` - package could not be read", "",
                f"- [ERROR] {type(exc).__name__}: {exc}", ""], [problem]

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
        if suffix not in binary_results:
            problems.append(f"{path}: no {label} binary ({suffix}) in the package")
            lines.append(f"- [MISSING] {label} ({suffix})")
            continue
        for name, detail in binary_results[suffix]:
            if detail is None:
                lines.append(f"- [ok] {label}")
            else:
                problems.append(f"{path}: {label} binary {name} is invalid: {detail}")
                lines.append(f"- [BAD] {label} ({name}): {detail}")

    has_logo = "logo.png" in names
    lines.append(f"- {'[ok]' if has_logo else '[none]'} logo.png")
    if not has_logo:
        print("::warning title=Alt Flow::No logo.png in the package - add your image to the repo "
              "as logo-source.webp (or .png/.jpg) and run again")

    missing_resources = [name for name in PANEL_RESOURCES if name not in names]
    if missing_resources:
        missing_names = ", ".join(os.path.basename(name) for name in missing_resources)
        problems.append(f"{path}: missing panel font or license resource ({missing_names})")
        lines.append(f"- [MISSING] panel fonts and OFL license ({missing_names})")
    else:
        lines.append("- [ok] panel fonts and OFL license")

    lines += ["", "<details><summary>files</summary>", "", *[f"- {n}" for n in names], "", "</details>"]
    return lines, problems


def main(argv):
    if len(argv) == 2 and argv[1] in ("-h", "--help"):
        print(__doc__)
        return 0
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
