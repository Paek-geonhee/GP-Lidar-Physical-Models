import importlib.util
import json
import sys
import tempfile
import unittest
import zipfile
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("gp_harness_export", ROOT / "Scripts/Export-GPHarnessBundle.py")
exporter = importlib.util.module_from_spec(spec)
sys.modules[spec.name] = exporter
spec.loader.exec_module(exporter)


class HarnessBundleTests(unittest.TestCase):
    def test_payload_uses_current_sources_and_preserves_stage_records(self):
        payload = exporter.make_payload(ROOT, exporter.collect_files(ROOT))
        self.assertEqual(len(payload["skills"]), 7)
        self.assertEqual(len(payload["modules"]), 3)
        for module in payload["modules"]:
            progress = json.loads((ROOT / module["progressPath"]).read_text(encoding="utf-8"))
            self.assertEqual(module["stages"], progress["stages"])
        hook = next(f for f in payload["files"] if f["path"] == ".codex/hooks/gp_tactics_harness_hook.py")
        self.assertEqual(hook["content"], (ROOT / hook["path"]).read_text(encoding="utf-8"))

    def test_embedded_data_cannot_close_the_script_element(self):
        result = exporter.render_html({"probe": "</script><script>alert(1)</script>", "korean": "노이즈"}, ROOT / "Scripts/GPHarnessBundleViewer.html")
        self.assertIn("\\u003c/script>", result)
        self.assertNotIn("<script>alert(1)</script>", result)
        self.assertNotIn("__GP_HARNESS_PAYLOAD__", result)

    def test_bundle_is_self_contained_and_does_not_include_private_or_binary_files(self):
        with tempfile.TemporaryDirectory() as temporary:
            directory = Path(temporary) / "공유 폴더"
            manifest = exporter.build_bundle(ROOT, directory)
            self.assertTrue((directory / "HarnessViewer.html").is_file())
            self.assertTrue((directory / "START_HARNESS.cmd").is_file())
            self.assertTrue((directory / "Scripts/GPHarnessVisualizer.py").is_file())
            paths = {record["path"] for record in manifest["files"]}
            self.assertTrue(all(not path.startswith((".git/", ".gjc/", "Saved/", "Content/")) for path in paths))
            self.assertFalse(any(path.endswith((".pdf", ".dll", ".uasset")) for path in paths))
            self.assertFalse(any("runtime/" in path or "RAW_EVENTS" in path for path in paths))
            archive = Path(temporary) / "bundle.zip"
            exporter.make_zip(directory, archive)
            with zipfile.ZipFile(archive) as bundle:
                self.assertIsNone(bundle.testzip())
                self.assertTrue(any(name.endswith("/START_HARNESS.cmd") for name in bundle.namelist()))
            with self.assertRaises(ValueError):
                exporter.build_bundle(ROOT, directory)
            with self.assertRaises(ValueError):
                exporter.make_zip(directory, archive)


if __name__ == "__main__":
    unittest.main()
