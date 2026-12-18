#!/usr/bin/env python3
"""Quick checks that run before the (slow) build, so a typo fails in seconds, not minutes."""
import argparse
import ast
import json
import pathlib
import re
import sys

root = pathlib.Path(__file__).resolve().parent.parent


def normalize_version(value):
    value = str(value).strip()
    return value[1:] if value[:1] in ("v", "V") else value


def main(argv):
    parser = argparse.ArgumentParser(description="Check Alt Flow project files before building")
    parser.add_argument("--tag", help="release tag to verify against the version in mod.json")
    args = parser.parse_args(argv[1:])

    errors = []

    mod_path = root / "mod.json"
    try:
        mod = json.loads(mod_path.read_text(encoding="utf-8"))
        if not isinstance(mod, dict):
            raise ValueError("the top-level JSON value is not an object")
    except (OSError, ValueError) as exc:
        print(f"::error title=Alt Flow preflight::mod.json could not be read: {exc}")
        return 1

    mod_id = mod.get("id", "")
    if not isinstance(mod_id, str) or not re.fullmatch(r"[a-z0-9_-]+\.[a-z0-9_-]+", mod_id):
        errors.append(f"mod.json id {mod_id!r} must be lowercase 'developer.modname'")

    version = mod.get("version", "")
    if not isinstance(version, str) or not re.fullmatch(r"v\d+\.\d+\.\d+", version):
        errors.append(f"mod.json version {version!r} must look like v1.2.3")

    cmake_path = root / "CMakeLists.txt"
    try:
        cmake = cmake_path.read_text(encoding="utf-8")
    except OSError as exc:
        cmake = ""
        errors.append(f"CMakeLists.txt could not be read: {exc}")

    if cmake:
        found = re.search(r"project\s*\(\s*\w+\s+VERSION\s+([0-9.]+)", cmake)
        if found is None:
            errors.append("CMakeLists.txt has no project(... VERSION ...) line")
        elif isinstance(version, str) and "v" + found.group(1) != version:
            errors.append(f"CMakeLists.txt VERSION {found.group(1)} and mod.json {version} differ - keep them the same")

    gd = mod.get("gd", {})
    if not isinstance(gd, dict):
        errors.append("mod.json gd must be an object")
        gd = {}
    # "android" covers both the 32-bit and the 64-bit build
    for platform in ("win", "mac", "ios", "android"):
        value = gd.get(platform)
        if platform not in gd:
            errors.append(f"mod.json gd has no {platform!r} entry")
        elif not isinstance(value, str) or not value.strip():
            errors.append(f"mod.json gd.{platform} must be a non-empty version string")

    resources = mod.get("resources", {})
    resource_files = resources.get("files", []) if isinstance(resources, dict) else []
    if not isinstance(resource_files, list):
        errors.append("mod.json resources.files must be a list")
        resource_files = []
    for rel in resource_files:
        if not isinstance(rel, str) or not rel:
            errors.append(f"mod.json resources.files contains an invalid entry: {rel!r}")
        elif not (root / rel).is_file():
            errors.append(f"mod.json lists {rel} but the file is missing")

    required_resources = (
        "resources/afterflow-body.fnt",
        "resources/afterflow-body.png",
        "resources/afterflow-display.fnt",
        "resources/afterflow-display.png",
        "resources/OFL.txt",
    )
    for rel in required_resources:
        if rel not in resource_files:
            errors.append(f"mod.json resources.files must include the panel font resource {rel}")

    settings = mod.get("settings", {})
    if not isinstance(settings, dict):
        errors.append("mod.json settings must be an object")
        settings = {}
    if "theme" in settings:
        errors.append("mod.json settings must not contain a theme setting; the theme is picked inside the panel")
    for key, setting in settings.items():
        if not isinstance(setting, dict):
            errors.append(f"mod.json setting {key!r} must be an object")
            continue
        kind = setting.get("type")
        if kind == "int":
            default = setting.get("default")
            low = setting.get("min")
            high = setting.get("max")
            if not isinstance(default, int) or isinstance(default, bool):
                errors.append(f"mod.json setting {key!r} needs an integer default")
            if isinstance(low, int) and isinstance(high, int):
                if low > high:
                    errors.append(f"mod.json setting {key!r} has min {low} greater than max {high}")
                elif isinstance(default, int) and not isinstance(default, bool) and not low <= default <= high:
                    errors.append(f"mod.json setting {key!r} default {default} is outside {low}..{high}")
        elif kind == "bool":
            if not isinstance(setting.get("default"), bool):
                errors.append(f"mod.json setting {key!r} needs a true/false default")
        elif kind == "string":
            options = setting.get("one-of")
            if options is not None:
                if not isinstance(options, list) or not options:
                    errors.append(f"mod.json setting {key!r} one-of must be a non-empty list")
                elif setting.get("default") not in options:
                    errors.append(f"mod.json setting {key!r} default {setting.get('default')!r} is not in one-of")

    # The build uses file(GLOB_RECURSE ... src/*.cpp), so check that the source tree it globs is
    # real and that CMake actually has a way to find the C++ sources.
    src_dir = root / "src"
    cpp_sources = sorted(p.relative_to(root).as_posix() for p in src_dir.glob("*.cpp")) if src_dir.is_dir() else []
    if not cpp_sources:
        errors.append("src/ has no .cpp files for CMake to build")
    elif "src/main.cpp" not in cpp_sources:
        errors.append("src/main.cpp is missing")
    if cmake:
        globbed = re.search(r"file\s*\(\s*GLOB_RECURSE\b[^)]*src/\*\.cpp", cmake, re.IGNORECASE | re.DOTALL)
        explicit_sources = re.findall(r"src/[\w./-]+\.cpp", cmake)
        if globbed is None:
            if explicit_sources:
                for rel in explicit_sources:
                    if not (root / rel).is_file():
                        errors.append(f"CMakeLists.txt builds {rel} but the file is missing")
            else:
                errors.append("CMakeLists.txt does not build any src/*.cpp files")

    for rel in ("tools/check_package.py", "tools/publish_release.py", "tools/retarget-gd-version.py"):
        if not (root / rel).is_file():
            errors.append(f"required build tool {rel} is missing")

    tools_dir = root / "tools"
    if tools_dir.is_dir():
        for tool in sorted(tools_dir.glob("*.py")):
            rel = tool.relative_to(root).as_posix()
            try:
                ast.parse(tool.read_text(encoding="utf-8"), filename=rel)
            except (OSError, UnicodeDecodeError, SyntaxError) as exc:
                errors.append(f"{rel} is not valid Python: {str(exc).splitlines()[0]}")

    if isinstance(version, str) and re.fullmatch(r"v\d+\.\d+\.\d+", version):
        changelog = root / "changelog.md"
        try:
            changelog_text = changelog.read_text(encoding="utf-8")
        except OSError as exc:
            errors.append(f"changelog.md could not be read: {exc}")
        else:
            wanted = normalize_version(version)
            heading = re.search(rf"^#\s+v?{re.escape(wanted)}(?:\s|$)", changelog_text, re.MULTILINE)
            if heading is None:
                errors.append(f"changelog.md has no '# v{wanted}' section for mod.json {version}")

    tag_note = ""
    if args.tag is not None:
        tag = args.tag.strip()
        if not re.fullmatch(r"v?\d+\.\d+\.\d+", tag):
            errors.append(f"release tag {tag!r} must look like v1.2.3 or 1.2.3")
        elif isinstance(version, str) and normalize_version(tag) != normalize_version(version):
            errors.append(f"release tag {tag!r} and mod.json version {version!r} differ - push a matching tag or fix mod.json")
        else:
            tag_note = f"; release tag {tag}"

    if errors:
        for error in errors:
            print(f"::error title=Alt Flow preflight::{str(error).replace(chr(10), ' ')}")
        return 1

    print(f"preflight ok: {mod.get('name')} {version} ({mod_id}); gd platforms: {', '.join(sorted(gd))}{tag_note}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
