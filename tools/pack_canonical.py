"""Build a separate Seer SDK canonical v1 archive from the legacy Windows staging tree."""
import argparse
import json
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED


def pack(stage, dest):
    legacy = json.loads((stage / "plugin.json").read_text(encoding="utf-8-sig"))
    entry = legacy["entry"]
    names = {p.name for p in stage.iterdir()}
    if entry != "3dmaster.dll" or not {entry, "3dmaster.ini"} <= names:
        raise ValueError("missing runtime payload")
    for p in stage.iterdir():
        if not p.is_file() or p.is_symlink() or (p.name not in {"plugin.json", "3dmaster.ini"} and
                (p.suffix.lower() != ".dll" or p.name.lower().startswith("qt6"))):
            raise ValueError(f"unexpected runtime payload: {p.name}")
    manifest = {
        "schema_version": 1, "id": "com.github.luxp1990.3dmaster-seer",
        "name": legacy["name"], "version": legacy["version"], "description": legacy["description"],
        "appMinVersion": "4.5.10", "backend": "dll", "capabilities": ["preview"],
        "extensions": legacy["formats"], "invocations": {"preview": {"entry": entry}},
    }
    with ZipFile(dest, "w", compression=ZIP_DEFLATED, compresslevel=9) as z:
        z.writestr("plugin.json", json.dumps(manifest, ensure_ascii=False, indent=2))
        for name in sorted(names - {"plugin.json"}):
            z.write(stage / name, name)
    with ZipFile(dest) as z:
        if z.testzip() is not None or set(z.namelist()) != names or json.loads(z.read("plugin.json")) != manifest:
            raise ValueError("canonical archive verification failed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("stage", type=Path)
    parser.add_argument("destination", type=Path)
    args = parser.parse_args()
    pack(args.stage, args.destination)
