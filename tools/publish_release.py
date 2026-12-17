#!/usr/bin/env python3
"""Create or update the GitHub release for the packages that were just built.

The version comes from mod.json. If --tag is given, the tag must match that
version (with or without a leading v), so the release, the tag and the mod can
never drift apart. The notes are the changelog.md section for that version,
plus what the attached packages are and where they go.

The asset names matter: the in-game update downloads
    releases/latest/download/lumin.altflow.geode          (gd 2.2091)
    releases/latest/download/lumin.altflow-2.2081.geode  (gd 2.2081)
so each game version gets its own file inside the same release. The 2.2091
package is required; the 2.2081 package is optional.

usage: publish_release.py [--tag TAG] [--title TITLE] [--notes-file FILE] [--draft] ASSET...
"""
import argparse
import json
import os
import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
VERSION_RE = re.compile(r"^v?(\d+\.\d+\.\d+)$")
CHANGELOG_HEADING_RE = re.compile(r"^#\s+v?(\d+\.\d+\.\d+)(?:\s|$)")
REQUIRED_ASSET = "lumin.altflow.geode"
PACKAGE_LABELS = {
    REQUIRED_ASSET: "Geometry Dash 2.2091 (Geode 6.x)",
    "lumin.altflow-2.2081.geode": "Geometry Dash 2.2081 (Geode 5.x)",
}


def run(args, **kwargs):
    print(f"$ {' '.join(args)}", flush=True)
    return subprocess.run(args, check=True, **kwargs)


def normalize_version(value):
    value = str(value).strip()
    return value[1:] if value[:1] in ("v", "V") else value


def git_identity():
    """Who the tag is committed as: the actor that started the run."""
    actor = os.environ.get("GITHUB_ACTOR") or "github-actions"
    return actor, f"{actor}@users.noreply.github.com"


def mod_version():
    """The version in mod.json, as written (e.g. "v1.10.0")."""
    data = json.loads((ROOT / "mod.json").read_text(encoding="utf-8"))
    return str(data.get("version", ""))


def plain_version():
    """The same version without the leading v (e.g. "1.10.0")."""
    return normalize_version(mod_version())


def changelog_section(version):
    """The part of changelog.md under the heading of the version being released."""
    wanted = normalize_version(version)
    text = (ROOT / "changelog.md").read_text(encoding="utf-8")
    out, in_section = [], False
    for line in text.splitlines():
        if line.startswith("# "):
            if in_section:
                break
            match = CHANGELOG_HEADING_RE.match(line)
            if match and match.group(1) == wanted:
                in_section = True
            continue
        if in_section:
            out.append(line)
    body = "\n".join(out).strip()
    if body:
        return body
    return (
        f"No changelog entry was found for v{wanted}. "
        "See `changelog.md` in the repository for details."
    )


def write_notes(version, path, assets):
    lines = [f"**Alt Flow v{version}**", "", changelog_section(version), "", "**packages**"]
    for asset in assets:
        name = pathlib.Path(asset).name
        what = PACKAGE_LABELS.get(name)
        lines.append(f"- `{name}` - {what}" if what else f"- `{name}`")
    lines += [
        "",
        "**install**",
        "- Android: copy the .geode to `/storage/emulated/0/Android/media/com.geode.launcher/game/geode/mods/`",
        "- Windows and macOS: the `geode/mods` folder of your Geometry Dash folder",
        "- iOS: the `geode/mods` folder of the Geode launcher (JIT-less installs re-sign it with ZSign)",
    ]
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(path.read_text(encoding="utf-8"))


def main(argv):
    ap = argparse.ArgumentParser(description="Publish the Alt Flow release")
    ap.add_argument("assets", nargs="*", help="the .geode files to attach")
    ap.add_argument("--tag", help="tag to release (must match mod.json; defaults to the version in mod.json)")
    ap.add_argument("--title", help="release title (defaults to 'Alt Flow v<version>')")
    ap.add_argument("--notes-file", default="notes.md", help="where to write the release notes")
    ap.add_argument("--draft", action="store_true", help="keep the release as a draft (only you can see it)")
    ap.add_argument("--dry-run", action="store_true", help="write the notes and stop")
    args = ap.parse_args(argv[1:])

    raw_version = mod_version()
    version = plain_version()
    if not VERSION_RE.fullmatch(raw_version):
        print(f"mod.json version {raw_version!r} must look like v1.2.3", file=sys.stderr)
        return 1

    if args.tag is not None:
        tag = args.tag.strip()
        if not VERSION_RE.fullmatch(tag):
            print(f"tag {tag!r} must look like v1.2.3 or 1.2.3", file=sys.stderr)
            return 1
        if normalize_version(tag) != version:
            print(f"mod.json says {raw_version} but the tag is {tag} - fix one of them first", file=sys.stderr)
            return 1
    else:
        # the tag is the version as mod.json writes it, so v1.10.0 stays v1.10.0
        tag = raw_version

    assets = [a for a in args.assets if os.path.isfile(a)]
    missing = [a for a in args.assets if not os.path.isfile(a)]
    for asset in missing:
        print(f"::warning title=Alt Flow release::{asset} was not built, leaving it out")
    if not assets:
        print("nothing to publish", file=sys.stderr)
        return 1
    if not any(pathlib.Path(a).name == REQUIRED_ASSET for a in assets):
        print(f"refusing to publish without the required GD 2.2091 package ({REQUIRED_ASSET})", file=sys.stderr)
        return 1

    title = args.title or f"Alt Flow v{version}"
    notes = pathlib.Path(args.notes_file)
    write_notes(version, notes, assets)

    if args.dry_run:
        return 0

    env = dict(os.environ)
    env.setdefault("GH_TOKEN", env.get("GITHUB_TOKEN", ""))

    # the tag has to exist before the release can point at it
    exists = subprocess.run(
        ["git", "ls-remote", "--exit-code", "--tags", "origin", f"refs/tags/{tag}"],
        cwd=ROOT,
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
    ).returncode == 0
    if not exists:
        name, email = git_identity()
        run(
            ["git", "-c", f"user.name={name}", "-c", f"user.email={email}",
             "tag", "-a", tag, "-m", f"Alt Flow v{version}"],
            cwd=ROOT,
        )
        run(["git", "push", "origin", tag], cwd=ROOT)
    else:
        print(f"tag {tag} already exists")

    published = subprocess.run(
        ["gh", "release", "view", tag], env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL
    ).returncode == 0
    if published:
        run(["gh", "release", "upload", tag, "--clobber", *assets], env=env)
        # a draft cannot be set as latest, so leave that flag off for one
        view = subprocess.run(
            ["gh", "release", "view", tag, "--json", "isDraft"], env=env, capture_output=True, text=True
        )
        is_draft = '"isDraft":true' in view.stdout.replace(" ", "")
        edit = ["gh", "release", "edit", tag, "--title", title, "--notes-file", str(notes)]
        if not is_draft:
            edit.append("--latest")
        run(edit, env=env)
    else:
        create = ["gh", "release", "create", tag, "--title", title, "--notes-file", str(notes), *assets]
        if args.draft:
            create.append("--draft")
        run(create, env=env)

    run(["gh", "release", "view", tag], env=env)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
