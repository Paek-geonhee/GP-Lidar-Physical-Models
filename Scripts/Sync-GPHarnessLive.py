"""Publish local harness state for the root viewer; preserve the original commit gate."""

from __future__ import annotations

import argparse
import hashlib
import importlib.util
import json
import os
import subprocess
import sys
import tempfile
import uuid
from datetime import datetime, timedelta, timezone
from pathlib import Path


LIVE_DIRECTORY = Path("Artifacts/HarnessLive")
KST = timezone(timedelta(hours=9), "Asia/Seoul")


def now() -> str:
    return datetime.now(KST).isoformat(timespec="milliseconds")


def git(root: Path, *args: str, raw: bool = False):
    result = subprocess.run(["git", "-C", str(root), *args], capture_output=True, timeout=10)
    if result.returncode:
        raise RuntimeError(result.stderr.decode("utf-8", errors="replace").strip())
    return result.stdout if raw else result.stdout.decode("utf-8", errors="replace").strip()


def atomic_write(path: Path, content: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    descriptor, temporary = tempfile.mkstemp(prefix=path.name + ".", suffix=".tmp", dir=path.parent)
    try:
        with os.fdopen(descriptor, "w", encoding="utf-8", newline="\n") as stream:
            stream.write(content)
        os.replace(temporary, path)
    finally:
        if os.path.exists(temporary):
            os.unlink(temporary)


def run_gate(root: Path) -> dict:
    environment = {**os.environ, "PYTHONIOENCODING": "utf-8"}
    result = subprocess.run(
        [sys.executable, "-B", str(root / ".codex/hooks/gp_tactics_harness_hook.py"), "--check-commit"],
        cwd=root, capture_output=True, text=True, encoding="utf-8", errors="replace",
        env=environment, timeout=30,
    )
    if result.stdout:
        sys.stdout.write(result.stdout)
    if result.stderr:
        sys.stderr.write(result.stderr)
    # The gate result is authoritative even if any subsequent viewer work fails.
    check = {"phase": "pre-commit", "checkedAt": now(), "exitCode": result.returncode,
             "verdict": "passed" if result.returncode == 0 else "denied",
             "reason": (result.stderr or result.stdout).strip()}
    try:
        check["checkedHead"] = git(root, "rev-parse", "HEAD")
    except (OSError, RuntimeError, subprocess.SubprocessError):
        check["checkedHead"] = None
    try:
        check["stagedPatchSha256"] = hashlib.sha256(git(root, "diff", "--cached", "--binary", raw=True)).hexdigest()
        check["stagedPaths"] = git(root, "diff", "--cached", "--name-only").splitlines()
    except (OSError, RuntimeError, subprocess.SubprocessError) as exc:
        check["captureWarning"] = str(exc)
    return check


def read_previous(root: Path) -> dict:
    try:
        data = json.loads((root / LIVE_DIRECTORY / "state.json").read_text(encoding="utf-8"))
        return data.get("hookState", {}) if isinstance(data, dict) else {}
    except (OSError, json.JSONDecodeError):
        return {}


def committed_gate_match(root: Path, check: dict, head: str) -> bool:
    previous = check.get("checkedHead")
    if not previous or previous == head or check.get("verdict") != "passed":
        return False
    try:
        patch = git(root, "diff", "--binary", previous, head, raw=True)
        return hashlib.sha256(patch).hexdigest() == check.get("stagedPatchSha256")
    except (OSError, RuntimeError, subprocess.SubprocessError):
        return False


def publish(root: Path, event: str, check: dict | None = None, render_viewer: bool = False) -> dict:
    root = root.resolve()
    if not (root / "GP.uproject").is_file():
        raise ValueError("GP.uproject not found: " + str(root))
    spec = importlib.util.spec_from_file_location("gp_live_exporter", root / "Scripts/Export-GPHarnessBundle.py")
    exporter = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = exporter
    spec.loader.exec_module(exporter)
    files = exporter.collect_files(root)
    launcher = root / "START_HARNESS.cmd"
    if launcher.is_file() and launcher not in files:
        files.append(launcher)
    payload = exporter.make_payload(root, files)
    previous = read_previous(root)
    hook_state = {"lastEvent": event, "updatedAt": now(),
                  "lastGateCheck": check if check is not None else previous.get("lastGateCheck"),
                  "lastCommit": previous.get("lastCommit")}
    if event == "post-commit":
        head = git(root, "rev-parse", "HEAD")
        hook_state["lastCommit"] = {"commit": head, "observedAt": now(),
                                    "gateEvidenceMatches": committed_gate_match(root, hook_state["lastGateCheck"] or {}, head)}
    payload.update({"revision": uuid.uuid4().hex, "liveDataPath": "Artifacts/HarnessLive/state.js",
                    "liveJsonPath": "Artifacts/HarnessLive/state.json", "hookState": hook_state})
    # Keep standalone archive language out of the live project's description.
    payload["limitations"][0] = "현재 작업 트리를 읽은 로컬 데이터입니다. 최근 Git 훅 실행 기록과 Codex PreToolUse의 실제 연결 여부는 별도입니다."
    directory = root / LIVE_DIRECTORY
    serialized = (json.dumps(payload, ensure_ascii=False).replace("<", "\\u003c")
                  .replace("\u2028", "\\u2028").replace("\u2029", "\\u2029"))
    atomic_write(directory / "state.json", serialized + "\n")
    atomic_write(directory / "state.js", "window.GP_HARNESS_UPDATE(" + serialized + ");\n")
    if render_viewer:
        atomic_write(root / "HarnessViewer.html", exporter.render_html(payload, root / "Scripts/GPHarnessBundleViewer.html"))
    return payload


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument("--event", choices=("manual", "pre-commit", "post-commit"), default="manual")
    parser.add_argument("--render-viewer", action="store_true")
    args = parser.parse_args()
    root = args.root.resolve()
    check = None
    if args.event == "pre-commit":
        # Do not wrap this in the fail-open viewer handler: a gate execution failure must reject the commit.
        try:
            check = run_gate(root)
        except (OSError, subprocess.SubprocessError) as exc:
            print("GP commit gate could not run: " + str(exc), file=sys.stderr)
            return 1
    try:
        payload = publish(root, args.event, check, args.render_viewer)
        if args.event == "manual":
            print("GP harness live state updated: " + payload["liveJsonPath"])
    except Exception as exc:
        print("GP harness viewer refresh failed (commit gate unchanged): " + str(exc), file=sys.stderr)
        if args.event == "manual":
            return 1
    return check["exitCode"] if check is not None else 0


if __name__ == "__main__":
    raise SystemExit(main())
