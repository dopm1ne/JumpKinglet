#!/usr/bin/env python3
"""Convert a user-selected audio file to an optional campaign PCM sidecar."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import tempfile


def prepare(source: Path, destination: Path):
    if not source.is_file():
        raise ValueError(f"Archivo no encontrado: {source}")
    ffmpeg = shutil.which("ffmpeg")
    if not ffmpeg:
        raise ValueError("Instala ffmpeg: sudo apt install -y ffmpeg")
    destination.parent.mkdir(parents=True, exist_ok=True)
    fd, name = tempfile.mkstemp(prefix=".music-", dir=destination.parent)
    os.close(fd)
    temp = Path(name)
    try:
        subprocess.run([ffmpeg, "-nostdin", "-hide_banner", "-loglevel", "error", "-y", "-i", str(source),
                        "-map", "0:a:0", "-vn", "-ac", "2", "-ar", "44100", "-c:a", "pcm_s16le", "-f", "s16le", str(temp)], check=True)
        size = temp.stat().st_size
        if size < 4 or size % 4:
            raise ValueError("PCM vacío o incompleto")
        temp.replace(destination)
        return size
    finally:
        temp.unlink(missing_ok=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("--slot", type=int, choices=range(9), default=1)
    parser.add_argument("--game", type=Path, default=Path("build-fixed/game"))
    args = parser.parse_args()
    path = args.game / "data" / f"campaign-{args.slot}.music.pcm"
    try:
        size = prepare(args.source, path)
    except (ValueError, OSError, subprocess.CalledProcessError) as exc:
        parser.exit(1, f"Error: {exc}\n")
    print(f"{path}: {size:,} bytes; {size/176400:.2f} s; estéreo PCM 44.1 kHz")

if __name__ == "__main__":
    main()
