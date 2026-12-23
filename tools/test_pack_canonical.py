import json
from pathlib import Path
import shutil
import tempfile
import unittest
from zipfile import ZipFile
from pack_canonical import pack


class Packaging(unittest.TestCase):
    def test_flat_and_legacy_manifests_are_independent(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            stage = root / "3dmaster"
            stage.mkdir()
            src = Path(__file__).resolve().parents[1] / "3dmaster"
            for name in ("plugin.json", "3dmaster.ini"):
                shutil.copy(src / name, stage / name)
            for name in ("3dmaster.dll", "TKDE.dll"):
                (stage / name).write_bytes(name.encode())
            pack(stage, root / "canonical.zip")
            legacy = json.loads((stage / "plugin.json").read_bytes())
            self.assertNotIn("schema_version", legacy)
            with ZipFile(root / "canonical.zip") as z:
                self.assertEqual(set(z.namelist()), {"plugin.json", "3dmaster.ini", "3dmaster.dll", "TKDE.dll"})
                doc = json.loads(z.read("plugin.json"))
                self.assertEqual(doc["invocations"]["preview"]["entry"], "3dmaster.dll")
                self.assertEqual(doc["extensions"], legacy["formats"])
                self.assertEqual(doc["version"], legacy["version"])
                self.assertEqual((doc["schema_version"], doc["backend"], doc["capabilities"]), (1, "dll", ["preview"]))
            (stage / "Qt6Core.dll").touch()
            with self.assertRaises(ValueError):
                pack(stage, root / "invalid.zip")
            (stage / "Qt6Core.dll").unlink()
            (stage / "3dmaster.dll").unlink()
            with self.assertRaises(ValueError):
                pack(stage, root / "invalid.zip")
