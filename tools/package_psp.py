#!/usr/bin/env python3
"""Create the portable archive from a built EBOOT and an optional CC0 campaign."""
import argparse
from hashlib import sha256
from pathlib import Path
from struct import unpack_from
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

from pbp_info import verify_production


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("eboot", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--release", default="1.0.0", help="required native and SFO release identity")
    parser.add_argument("--cc0-campaign", type=Path)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    title = "PSP/GAME/JUMPKINGLET"
    game = args.eboot.read_bytes()
    try:
        verify_production(game, args.release)
    except ValueError as error:
        parser.error(str(error))
    offsets = unpack_from("<8I", game, 8)
    if any(offset != offsets[6] for offset in offsets[1:6]) or offsets[7] != len(game):
        parser.error("use el EBOOT de la compilación limpia sin presentación XMB ni datos PSAR")
    files = {f"{title}/EBOOT.PBP": game}
    if args.cc0_campaign:
        campaign = args.cc0_campaign.read_bytes()
        if campaign[:4] not in (b"JKP2", b"JKP3"):
            parser.error("se requiere un paquete de campaña JKP2 o JKP3")
        files[f"{title}/data/campaign-1.pack"] = campaign
    files["README.md"] = (root / "docs/PACKAGE.md").read_bytes()
    for name in ("LICENSE", "CONTRIBUTING.md", "THIRD_PARTY_NOTICES.md",
                 "docs/README.md", "docs/README.es.md", "docs/INSTALLATION.md",
                 "docs/CONTROLS.md", "docs/BUILD.md", "docs/TESTING.md",
                 "docs/ARCHITECTURE.md", "docs/ASSETS.md", "docs/FORMATS.md",
                 "assets/jumpkinglet/CREDITS.md"):
        files[name] = (root / name).read_bytes()
    files["SHA256SUMS"] = "".join(f"{sha256(data).hexdigest()}  {name}\n"
                                  for name, data in sorted(files.items())).encode("utf-8")
    if args.output.exists() or args.output.with_suffix(".zip.sha256").exists():
        parser.error("output or checksum already exists")
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with ZipFile(args.output, "x") as archive:
        for name, data in sorted(files.items()):
            entry = ZipInfo(name)
            entry.compress_type = ZIP_DEFLATED
            entry.external_attr = 0o100644 << 16
            archive.writestr(entry, data)
    with ZipFile(args.output, "r") as archive:
        if archive.testzip():
            parser.error("error de integridad en el ZIP")
    with args.output.with_suffix(".zip.sha256").open("x", encoding="ascii") as handle:
        handle.write(f"{sha256(args.output.read_bytes()).hexdigest()}  {args.output.name}\n")


if __name__ == "__main__":
    main()
