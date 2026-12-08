#!/usr/bin/env python3
"""Inventory a local asset tree without running or extracting its contents."""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import struct
import sys
import tempfile

KINDS = {
    ".xnb": "content_container", ".xml": "xml", ".json": "json",
    ".exe": "executable", ".dll": "library", ".config": "configuration",
    ".ogg": "audio", ".wav": "audio", ".mp3": "audio",
    ".png": "image", ".jpg": "image", ".ttf": "font", ".otf": "font",
}


def xnb_root_layout(header):
    offset = 10

    def varint():
        nonlocal offset
        value = 0
        for shift in range(0, 35, 7):
            byte = header[offset]
            offset += 1
            value |= (byte & 0x7f) << shift
            if byte < 0x80:
                return value
        raise ValueError("overlong integer")

    readers = []
    count = varint()
    if count > 512:
        raise ValueError("too many type readers for the probe")
    for _ in range(count):
        length = varint()
        end = offset + length
        if end + 4 > len(header):
            raise ValueError("reader table outside the probe")
        readers.append(header[offset:end].decode("utf-8").split(",", 1)[0])
        offset = end + 4  # Reader version.
    shared = varint()
    index = varint()
    if not 0 <= index <= len(readers):
        raise ValueError("invalid root reader index")
    return (readers[index - 1] if index else None), shared, offset


def xnb_main_object(header):
    qualified, shared, offset = xnb_root_layout(header)
    reader = qualified.rsplit(".", 1)[-1] if qualified else None
    info = {"root_reader": reader, "shared_resources": shared}
    if reader == "Texture2DReader":
        fmt, width, height, mipmaps = struct.unpack_from("<4I", header, offset)
        if not width or not height or not mipmaps:
            raise ValueError("invalid texture dimensions")
        info["texture"] = {"format_id": fmt, "width": width, "height": height, "mipmaps": mipmaps}
    return info


def xnb_header(header, size):
    if len(header) < 10 or header[:3] != b"XNB":
        return {"status": "invalid_header"}
    platform, version, flags = header[3:6]
    packed = struct.unpack_from("<I", header, 6)[0]
    mode = {0: "none", 0x40: "lz4", 0x80: "lzx"}.get(flags & 0xC0, "unknown")
    tag = chr(platform) if 32 <= platform <= 126 else f"0x{platform:02x}"
    info = {"platform": tag, "version": version, "flags": flags, "compression": mode,
            "declared_bytes": packed}
    if packed != size or (mode in ("lz4", "lzx") and len(header) < 14):
        info["status"] = "size_mismatch"
    elif mode == "unknown" or version not in (4, 5):
        info["status"] = "unrecognized_header"
    else:
        info["status"] = "header_verified"
        if mode != "none":
            info["declared_payload_bytes"] = struct.unpack_from("<I", header, 10)[0]
        else:
            try:
                info.update(xnb_main_object(header))
            except (ValueError, IndexError, struct.error):
                info["object_probe"] = "unavailable_or_invalid"
    return info


def file_metadata(path, root):
    relative = path.relative_to(root).as_posix()
    suffix = path.suffix.lower()
    digest = hashlib.sha256()
    bytes_read = 0
    with path.open("rb") as stream:
        header = stream.read(4096)
        digest.update(header)
        bytes_read += len(header)
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
            bytes_read += len(block)
    if bytes_read != path.stat().st_size:
        raise OSError("file size changed during read")
    metadata = {
        "path": relative, "extension": suffix, "bytes": bytes_read,
        "sha256": digest.hexdigest(), "type": KINDS.get(suffix, "other"),
        "dependencies": None, "campaign": None, "compatibility": "unassessed",
        "extraction": "not_attempted", "integration": "not_attempted",
        "source": "filesystem", "confidence": {"file": "verified", "type": "extension"},
    }
    if suffix == ".xnb":
        info = xnb_header(header, bytes_read)
        metadata["xnb"] = info
        readers = {"Texture2DReader": "image", "SpriteFontReader": "font",
                   "SoundEffectReader": "audio", "SongReader": "audio",
                   "EffectReader": "shader"}
        if info.get("root_reader") in readers:
            metadata["type"] = readers[info["root_reader"]]
            metadata["confidence"]["type"] = "xnb_root_reader"
    if suffix in (".exe", ".dll") and header.startswith(b"MZ"):
        metadata["signature"] = "MZ"
    return metadata


def scan(root):
    errors = []
    files = []
    for path in sorted(root.rglob("*")):
        try:
            if path.is_symlink() or not path.is_file():
                continue
            files.append(file_metadata(path, root))
        except OSError as error:
            errors.append({"path": path.relative_to(root).as_posix(), "error": str(error)})
    return {"schema_version": 1, "source": str(root), "files": files, "errors": errors,
            "summary": {"files": len(files), "bytes": sum(item["bytes"] for item in files),
                        "extensions": dict(sorted(Counter(f["extension"] for f in files).items())),
                        "xnb_compression": dict(sorted(Counter(
                            f["xnb"].get("compression", "invalid") for f in files if "xnb" in f
                        ).items()))}}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()
    root = args.source.resolve()
    output = args.output.resolve()
    if not root.is_dir() or output.is_relative_to(root):
        parser.error("la fuente debe ser un directorio y la salida debe quedar fuera de ella")
    data = scan(root)
    output.parent.mkdir(parents=True, exist_ok=True)
    temp = None
    try:
        with tempfile.NamedTemporaryFile(dir=output.parent, delete=False, mode="w",
                                         encoding="utf-8") as stream:
            temp = Path(stream.name)
            json.dump(data, stream, ensure_ascii=False, indent=2)
            stream.write("\n")
        temp.replace(output)
    finally:
        if temp is not None:
            temp.unlink(missing_ok=True)
    print(json.dumps(data["summary"], ensure_ascii=False))
    return bool(data["errors"])


if __name__ == "__main__":
    sys.exit(main())
