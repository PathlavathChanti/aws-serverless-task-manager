import hashlib
import json
import os
import subprocess

from datetime import datetime, timezone
from pathlib import Path

root = Path(__file__).resolve().parents[2]
dist = root / "dist"

files = [
    dist / "task-api.zip",
    dist / "event-processor.zip",
    dist / "SHA256SUMS.txt"
]

for path in files:
    if not path.is_file():
        raise SystemExit(f"Missing artifact: {path}")

commit = os.environ.get("GITHUB_SHA")

if not commit:
    commit = subprocess.check_output(
        ["git.exe", "rev-parse", "HEAD"],
        cwd=root,
        text=True
    ).strip()

manifest = {
    "project": "aws-serverless-task-manager",
    "commit": commit,
    "createdAt": datetime.now(timezone.utc).isoformat(),
    "buildRunId": os.environ.get("GITHUB_RUN_ID"),
    "runtime": "provided.al2023",
    "architecture": "x86_64",
    "region": "ap-south-1",
    "artifacts": [
        {
            "name": path.name,
            "sizeBytes": path.stat().st_size,
            "sha256": hashlib.sha256(
                path.read_bytes()
            ).hexdigest()
        }
        for path in files
    ]
}

output = dist / "release-manifest.json"

output.write_text(
    json.dumps(manifest, indent=2) + "\n"
)

print(f"[PASS] Manifest generated: {output}")
