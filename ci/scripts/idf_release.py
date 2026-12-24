"""Select a newer stable ESP-IDF release and update the single CI pin."""

import argparse
import json
from pathlib import Path
import re
import sys


VERSIONS = Path(__file__).resolve().parents[1] / "versions.json"
TAG = re.compile(r"v(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)(?:\.(0|[1-9][0-9]*))?")


def version(tag):
    match = TAG.fullmatch(tag) if isinstance(tag, str) else None
    if not match:
        raise ValueError(f"expected a stable ESP-IDF release tag, got {tag!r}")
    return tuple(map(int, match.groups(default="0")))


def candidate(current, releases):
    tags = [r["tag_name"] for r in releases
            if r["draft"] is False and r["prerelease"] is False and TAG.fullmatch(r["tag_name"])]
    if not tags:
        raise ValueError("no stable ESP-IDF releases found")
    latest = max(tags, key=version)
    return latest if version(latest) > version(current) else ""


def update(path, tag):
    config = json.loads(path.read_text(encoding="utf-8"))
    if version(tag) <= version(config["idf"]):
        raise ValueError("the ESP-IDF candidate must be newer than the CI pin")
    config["idf"] = tag
    path.write_text(json.dumps(config, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--apply", metavar="TAG", help="write an upgrade instead of reading releases from stdin")
    args = parser.parse_args()
    if args.apply is not None:
        update(VERSIONS, args.apply)
    else:
        print(candidate(json.loads(VERSIONS.read_text(encoding="utf-8"))["idf"], json.load(sys.stdin)))
