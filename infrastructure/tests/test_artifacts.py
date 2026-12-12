from pathlib import Path
import hashlib
import zipfile
import pytest


ROOT = Path(__file__).resolve().parents[2]
DIST = ROOT / "dist"


@pytest.mark.parametrize(
    "filename",
    [
        "task-api.zip",
        "event-processor.zip"
    ]
)
def test_lambda_package_exists(filename):
    package = DIST / filename

    assert package.is_file()
    assert package.stat().st_size > 0


@pytest.mark.parametrize(
    "filename",
    [
        "task-api.zip",
        "event-processor.zip"
    ]
)
def test_lambda_zip_integrity(filename):
    with zipfile.ZipFile(DIST / filename) as archive:
        assert archive.testzip() is None


@pytest.mark.parametrize(
    "filename",
    [
        "task-api.zip",
        "event-processor.zip"
    ]
)
def test_lambda_bootstrap(filename):
    with zipfile.ZipFile(DIST / filename) as archive:
        assert "bootstrap" in archive.namelist()

        bootstrap = archive.getinfo("bootstrap")

        assert bootstrap.file_size > 0

        mode = bootstrap.external_attr >> 16

        assert mode & 0o111, (
            "Bootstrap is not executable"
        )


def test_package_checksums():
    checksum_file = DIST / "SHA256SUMS.txt"

    assert checksum_file.is_file()

    verified = set()

    for line in checksum_file.read_text().splitlines():
        if not line.strip():
            continue

        expected, filename = line.split(maxsplit=1)

        filename = filename.lstrip("*")

        assert filename in {
            "task-api.zip",
            "event-processor.zip"
        }

        package = DIST / filename

        actual = hashlib.sha256(
            package.read_bytes()
        ).hexdigest()

        assert actual == expected

        verified.add(filename)

    assert verified == {
        "task-api.zip",
        "event-processor.zip"
    }
