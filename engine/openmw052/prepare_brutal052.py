"""Apply the verified Brutal Morrowind source changes to OpenMW 0.52 RC2."""

import argparse
import hashlib
import json
from pathlib import Path
import subprocess


OPENMW_URL = "https://github.com/OpenMW/openmw.git"
BRUTAL_URL = "https://github.com/incident201/brutal-morrowind.git"
OPENMW_051 = "f4bec41444214a7903bebd178389ca22ca13f646"
OPENMW_052 = "6faeafe1b60997cb2234b1a0d682f4cd451c77c4"
BRUTAL_044 = "344b50bcc63e32793aedf57af326fb068791ee66"
HERE = Path(__file__).resolve().parent


def git(root, *args, check=True):
    return subprocess.run(
        ["git", "-C", str(root), *args], check=check, stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT, text=True,
    )


def fetch(root, url, revision, ref):
    git(root, "fetch", "--depth=1", "--no-tags", url, revision)
    if git(root, "rev-parse", "FETCH_HEAD").stdout.strip() != revision:
        raise SystemExit(f"Unexpected revision for {ref}")
    git(root, "update-ref", f"refs/heads/{ref}", revision)


def snapshot(root, source, branch, description):
    commit = git(root, "commit-tree", f"{source}^{{tree}}", "-p", OPENMW_051,
                 "-m", description).stdout.strip()
    git(root, "branch", branch, commit)


def verify_files(root, files, stage):
    for name, hashes in files.items():
        path = root / name
        actual = hashlib.sha256(path.read_bytes()).hexdigest() if path.is_file() else None
        if actual != hashes[stage]:
            raise SystemExit(f"Unexpected {stage} contents for {name}")


def conflicts(root):
    return git(root, "diff", "--name-only", "--diff-filter=U").stdout.splitlines()


def prepare(root):
    patch = HERE / "brutal052-core.patch"
    manifest = json.loads((HERE / "brutal052-core.json").read_text(encoding="utf-8"))
    if hashlib.sha256(patch.read_bytes()).hexdigest() != manifest["patchSha256"]:
        raise SystemExit("Patch SHA-256 does not match the manifest")
    root.mkdir(parents=True, exist_ok=False)
    git(root, "init", "-q")
    git(root, "config", "user.name", "BTW source preparation")
    git(root, "config", "user.email", "btw-source@localhost")
    git(root, "config", "core.autocrlf", "false")
    git(root, "config", "core.longpaths", "true")
    fetch(root, OPENMW_URL, OPENMW_051, "openmw-051")
    fetch(root, OPENMW_URL, OPENMW_052, "openmw-052")
    fetch(root, BRUTAL_URL, BRUTAL_044, "brutal-044")
    snapshot(root, "openmw-052", "port-brutal052", "OpenMW 0.52 RC2 content")
    snapshot(root, "brutal-044", "merge-input-brutal", "Full Brutal Morrowind v0.4.4 source layer")
    git(root, "switch", "port-brutal052")
    merged = git(root, "-c", "core.abbrev=7", "-c", "merge.conflictStyle=diff3",
                 "merge", "--no-ff", "--no-commit", "merge-input-brutal", check=False)
    if merged.returncode != 1:
        raise SystemExit(f"Unexpected merge result ({merged.returncode})\n{merged.stdout}")

    files = manifest["files"]
    expected_conflicts = manifest["unresolved"]
    if sorted(set(conflicts(root)) - files.keys()) != expected_conflicts:
        raise SystemExit("Initial merge conflicts do not match the manifest")
    verify_files(root, files, "before")
    git(root, "apply", "--check", "--whitespace=nowarn", str(patch))
    git(root, "apply", "--whitespace=nowarn", str(patch))
    verify_files(root, files, "after")
    git(root, "add", "--", *files)
    remaining = conflicts(root)
    if remaining != expected_conflicts:
        raise SystemExit("Remaining merge conflicts do not match the manifest")
    print(f"Prepared {len(files)} verified files in {root}")
    print(f"Remaining merge conflicts ({len(remaining)}):")
    print("\n".join(remaining))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="New directory for the prepared Git worktree")
    args = parser.parse_args()
    try:
        prepare(args.output.resolve())
    except subprocess.CalledProcessError as error:
        raise SystemExit(error.stdout or str(error)) from error
