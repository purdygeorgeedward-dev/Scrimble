#!/usr/bin/env python3
"""Verify and stage the exact approved static desktop fonts for Android."""
import argparse
import hashlib
import json
from pathlib import Path
import zipfile

HERE = Path(__file__).resolve().parent
MANIFEST = HERE / "manifest.json"
def digest(data):
    return hashlib.sha256(data).hexdigest()

def checked_files():
    manifest = json.loads(MANIFEST.read_text(encoding="utf-8"))
    assert len(manifest) == 16, "Expected all sixteen approved font families"
    all_fonts = 0
    seen = set()
    for family, entry in sorted(manifest.items()):
        assert family.isalnum(), family
        pack = HERE / "pack" / (family + ".zip")
        archive = pack.read_bytes()
        assert len(archive) == entry["archive_bytes"] and digest(archive) == entry["archive_sha256"], pack
        with zipfile.ZipFile(pack) as zipped:
            expected = {"OFL.txt": entry["license_sha256"]}
            for face in entry["fonts"]:
                name = face["filename"]
                assert Path(name).name == name and Path(name).suffix.lower() in (".otf", ".ttf"), name
                assert name not in expected, name
                assert face["postscript"] not in seen, face["postscript"]
                seen.add(face["postscript"])
                expected[name] = face["sha256"]
                all_fonts += 1
            assert sorted(zipped.namelist()) == sorted(expected), pack
            for filename, hash_ in expected.items():
                payload = zipped.read(filename)
                assert digest(payload) == hash_, (family, filename)
                yield Path(family) / filename, payload
    assert all_fonts == 71, all_fonts
    yield Path("manifest.json"), MANIFEST.read_bytes()

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--destination", type=Path, help="APK's assets/scribus/fonts directory")
    mode.add_argument("--verify-apk", type=Path)
    args = parser.parse_args()
    files = list(checked_files())
    if args.destination:
        target = args.destination / "Scrimble"
        for rel, data in files:
            path = target / rel
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
            assert digest(path.read_bytes()) == digest(data)
        print(f"Staged {len(files)} files (71 static fonts, 16 licenses, manifest).")
    else:
        with zipfile.ZipFile(args.verify_apk) as apk:
            prefix = "assets/scribus/fonts/Scrimble/"
            expected = {prefix + rel.as_posix(): data for rel, data in files}
            actual = [entry for entry in apk.namelist() if entry.startswith(prefix) and not entry.endswith("/")]
            assert sorted(actual) == sorted(expected), "APK font assets missing or unexpected"
            for path, data in expected.items():
                assert digest(apk.read(path)) == digest(data), path
        print("Verified all 71 font binaries, licenses and manifest inside APK.")

if __name__ == "__main__":
    main()
