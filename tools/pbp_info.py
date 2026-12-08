"""Read TITLE and APP_VER from the PARAM.SFO section of a PSP EBOOT."""
import argparse
import hashlib
from pathlib import Path
import re
import struct


def identity(payload):
    payload = bytes(payload)
    if len(payload) < 40 or payload[:4] != b"\0PBP":
        raise ValueError("encabezado PBP inválido")
    offsets = struct.unpack_from("<8I", payload, 8)
    if offsets[0] < 40 or offsets[-1] > len(payload) or tuple(sorted(offsets)) != offsets:
        raise ValueError("secciones PBP inválidas")
    sfo = payload[offsets[0]:offsets[1]]
    if len(sfo) < 20 or sfo[:4] != b"\0PSF":
        raise ValueError("falta PARAM.SFO")
    keys, data, count = struct.unpack_from("<III", sfo, 8)
    if not 20 + count * 16 <= keys <= data <= len(sfo):
        raise ValueError("tablas PARAM.SFO inválidas")

    values = {}
    for i in range(count):
        name, kind, length, _, location = struct.unpack_from("<HHIII", sfo, 20 + i * 16)
        start = keys + name
        if start >= data:
            raise ValueError("clave PARAM.SFO fuera de rango")
        end = sfo.find(b"\0", start, data)
        if end < 0:
            raise ValueError("clave PARAM.SFO sin terminador")
        key = sfo[start:end]
        if key not in (b"TITLE", b"APP_VER"):
            continue
        value = sfo[data + location:data + location + length]
        if kind != 0x204 or not value.endswith(b"\0") or len(value) != length:
            raise ValueError("texto PARAM.SFO inválido")
        if key in values:
            raise ValueError("clave PARAM.SFO duplicada")
        values[key] = value[:-1].decode("utf-8")
    title, version = values.get(b"TITLE"), values.get(b"APP_VER", "")
    if title not in ("JumpKinglet", "JK25 BENCH", "JK25 PLAY", "JK251 BENCH", "JK251 PLAY", "JK252 BENCH", "JK252 PLAY", "JK253 BENCH", "JK253 PLAY", "JK254 BENCH", "JK254 PLAY", "JK255 BENCH", "JK255 PLAY", "JK255 DEV", "JK256 BENCH", "JK256 PLAY", "JK256 DEV", "JK257 BENCH", "JK257 PLAY", "JK257 DEV", "JK260 BENCH", "JK261 BENCH", "JK270 BENCH", "JK280 BENCH", "JK290 BENCH", "JK291 BENCH", "JK300 BENCH", "JK900 BENCH", "JK910 BENCH", "JK920 BENCH", "JK930 BENCH", "JK940 BENCH", "JK950 BENCH", "JK960 BENCH", "JK1000 BENCH") or not re.fullmatch(r"[0-9]{2}\.[0-9]{2}", version):
        raise ValueError("el PBP no es un JumpKinglet con versión válida")
    return title, version


def metadata(payload):
    return identity(payload)[1]


def release(payload):
    version = metadata(payload)
    offsets = struct.unpack_from("<8I", payload, 8)
    marker = re.search(rb"JUMPKINGLET_RELEASE=(\d+\.\d+\.\d+)\x00", payload[offsets[6]:offsets[7]])
    return marker.group(1).decode("ascii") if marker else version


def verify(payload, expected_release, expected_title):
    title, version = identity(payload)
    parts = expected_release.split(".")
    if len(parts) != 3 or any(not p.isascii() or not p.isdecimal() for p in parts):
        raise ValueError("invalid expected release")
    expected_version = f"{int(parts[0]):02d}.{int(parts[1]):02d}"
    if title != expected_title or version != expected_version:
        raise ValueError(f"unexpected EBOOT identity: {title} {version}")
    offsets = struct.unpack_from("<8I", payload, 8)
    executable = payload[offsets[6]:offsets[7]]
    markers = re.findall(rb"JUMPKINGLET_RELEASE=(\d+\.\d+\.\d+)\x00", executable)
    if set(markers) != {expected_release.encode("ascii")}:
        raise ValueError("missing, stale or conflicting native release marker")
    return {"title": title, "app_ver": version, "release": expected_release,
            "executable_sha256": hashlib.sha256(executable).hexdigest()}


def verify_production(payload, expected_release):
    result = verify(payload, expected_release, "JumpKinglet")
    offsets = struct.unpack_from("<8I", payload, 8)
    executable = payload[offsets[6]:offsets[7]]
    # PSPSDK strips the packaged ELF. Check retained feature strings in the
    # actual DATA.PSP section, independently of its SFO title and symbol table.
    diagnostic_markers = (
        b"JUMPKINGLET DEVELOPER CENTER", b"DEVELOPER - TEST SAVE",
        b"jk-dev255-events.csv", b"jk-diag-fall-visual.csv", b"jk-diag-chimney.csv",
        b"jk-diag-timer-visual.csv",
    )
    for marker in diagnostic_markers:
        if marker in executable:
            raise ValueError(f"developer feature in production PBP: {marker.decode('ascii')}")
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("eboot", type=Path)
    parser.add_argument("--expect-release")
    parser.add_argument("--expect-title")
    args = parser.parse_args()
    if bool(args.expect_release) != bool(args.expect_title):
        parser.error("provide both expected release and title")
    try:
        payload = args.eboot.read_bytes()
        version = metadata(payload)
        build = release(payload)
        if args.expect_release:
            checked = (verify_production(payload, args.expect_release) if args.expect_title == "JumpKinglet"
                       else verify(payload, args.expect_release, args.expect_title))
            print("IDENTITY_OK " + " ".join(f"{k}={v}" for k, v in checked.items()))
    except (OSError, ValueError, struct.error) as error:
        parser.exit(1, f"EBOOT.PBP: {error}\n")
    if build != version:
        print(f"JumpKinglet {build}")
    print(f"JumpKinglet APP_VER {version}")
    print(f"EBOOT: {args.eboot.resolve()}")
    print(f"SHA-256: {hashlib.sha256(payload).hexdigest()}")


if __name__ == "__main__":
    main()
