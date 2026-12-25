#!/usr/bin/env python3
import argparse
import hashlib
import json
import re
from datetime import datetime, timezone
from pathlib import Path


def version_key(tag):
    match = re.fullmatch(r"v(\d+)\.(\d+)\.(\d+)", str(tag))
    if not match:
        return (0, 0, 0)
    return tuple(int(part) for part in match.groups())


def read_checksum(checksum_file, filename):
    for line in checksum_file.read_text(encoding="utf-8").splitlines():
        match = re.match(r"^([a-f0-9]{64})\s+\*?(.+)$", line.strip(), re.IGNORECASE)
        if match and match.group(2).strip() == filename:
            return match.group(1).lower()
    return None


def main():
    parser = argparse.ArgumentParser(description="Update the static GitHub Release firmware manifest consumed by the web flasher.")
    parser.add_argument("--tag", required=True)
    parser.add_argument("--dir", required=True, help="Directory containing the mirrored full-flash and checksum files")
    parser.add_argument("--name", default="")
    parser.add_argument("--published-at", default="")
    parser.add_argument("--output", default="")
    args = parser.parse_args()

    repo_root = Path(__file__).resolve().parents[2]
    mirror_dir = Path(args.dir).resolve()
    output = Path(args.output).resolve() if args.output else repo_root / "docs" / "firmware" / "releases.json"

    flash_files = sorted(mirror_dir.glob("*-full-flash.bin"))
    checksum_files = sorted(mirror_dir.glob("*-sha256sums.txt"))
    if len(flash_files) != 1:
        raise SystemExit(f"Expected exactly one full-flash image in {mirror_dir}, found {len(flash_files)}")
    if len(checksum_files) != 1:
        raise SystemExit(f"Expected exactly one checksum file in {mirror_dir}, found {len(checksum_files)}")

    flash_file = flash_files[0]
    checksum_file = checksum_files[0]
    data = flash_file.read_bytes()
    sha256 = hashlib.sha256(data).hexdigest()
    expected = read_checksum(checksum_file, flash_file.name)
    if expected and expected != sha256:
        raise SystemExit(f"SHA-256 mismatch for {flash_file.name}: expected {expected}, got {sha256}")

    existing = {"schema": 1, "repository": "ctkqiang/NezhaCyberWifiSec", "releases": []}
    if output.is_file():
        existing = json.loads(output.read_text(encoding="utf-8"))
    releases = [
        release for release in existing.get("releases", [])
        if release.get("tag") != args.tag
    ]
    published_at = args.published_at or datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")
    releases.append({
        "tag": args.tag,
        "name": args.name or args.tag,
        "publishedAt": published_at,
        "htmlUrl": f"https://github.com/ctkqiang/NezhaCyberWifiSec/releases/tag/{args.tag}",
        "filename": flash_file.name,
        "path": f"firmware/{args.tag}/{flash_file.name}",
        "checksumFilename": checksum_file.name,
        "checksumPath": f"firmware/{args.tag}/{checksum_file.name}",
        "size": len(data),
        "sha256": sha256,
    })
    releases.sort(key=lambda release: version_key(release.get("tag", "")), reverse=True)

    payload = {
        "schema": 1,
        "repository": "ctkqiang/NezhaCyberWifiSec",
        "generatedAt": datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"),
        "releases": releases,
    }
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(json.dumps(payload, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(f"Updated {output} with {args.tag} ({len(data)} bytes, sha256 {sha256})")


if __name__ == "__main__":
    main()
