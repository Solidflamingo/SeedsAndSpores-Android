"""Wrap an unsigned iPhone device build for personal signing by playtesters."""
import argparse
import hashlib
from pathlib import Path
import plistlib
import stat
from zipfile import ZIP_DEFLATED, ZipFile


def package(app, output, bundle, version):
    if app.suffix != ".app" or app.is_symlink() or output.suffix != ".ipa":
        raise ValueError("Expected a device .app directory and an .ipa output")
    if app.resolve() in output.resolve().parents:
        raise ValueError("Save the IPA outside the app")
    files = []
    for path in sorted(app.rglob("*")):
        if path.is_symlink() or not (path.is_file() or path.is_dir()):
            raise ValueError(f"Unexpected link or special file: {path.name}")
        if path.name.lower() in {"_codesignature", "coderesources", ".env"} or path.suffix.lower() in {
            ".mobileprovision", ".provisionprofile", ".p12", ".p8", ".pfx", ".pem", ".key"
        }:
            raise ValueError(f"Signing or private data found: {path.name}. Rebuild unsigned.")
        if path.is_file() and path.name != ".DS_Store" and not path.name.startswith("._"):
            files.append(path)

    info = plistlib.loads((app / "Info.plist").read_bytes())
    for key, expected in {
        "CFBundleIdentifier": bundle, "CFBundleShortVersionString": version,
        "CFBundlePackageType": "APPL", "DTPlatformName": "iphoneos",
    }.items():
        if info.get(key) != expected:
            raise ValueError(f"Unexpected {key}, expected {expected}")
    binary = app / info["CFBundleExecutable"]
    if binary.parent != app or binary not in files or not binary.stat().st_mode & stat.S_IXUSR:
        raise ValueError("Missing executable or execute permission")
    if not any(p.suffix.lower() == ".pak" and p.stat().st_size for p in files):
        raise ValueError("Missing cooked game data")

    # BuildIOS.sh checks the architecture with lipo before this step.
    prefix = f"Payload/{app.name}/"
    with ZipFile(output, "x", compression=ZIP_DEFLATED, compresslevel=6) as archive:
        for path in files:
            archive.write(path, prefix + path.relative_to(app).as_posix())
    with ZipFile(output) as archive:
        if archive.testzip() is not None or len(archive.namelist()) != len(files):
            raise ValueError("IPA content check failed")
        if not (archive.getinfo(prefix + binary.name).external_attr >> 16) & stat.S_IXUSR:
            raise ValueError("IPA lost executable permission")
    digest = hashlib.sha256()
    with output.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    print(f"SHA256  {digest.hexdigest()}  {output.name}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("app", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("bundle")
    parser.add_argument("version")
    args = parser.parse_args()
    package(args.app, args.output, args.bundle, args.version)
