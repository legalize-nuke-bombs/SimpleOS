import hashlib
import struct
import sys
from pathlib import Path


def main():
    if len(sys.argv) > 2:
        raise SystemExit("usage: signatures-update.py [deployed EFI/BOOT directory]")
    data_dir = Path(sys.argv[1]).resolve() if len(sys.argv) == 2 else Path(__file__).resolve().parent.parent / "data"
    if not data_dir.is_dir():
        raise SystemExit(f"not a directory: {data_dir}")

    elf_files = sorted(
        (path for path in data_dir.glob("*.elf") if path.name != "kernel.elf"),
        key=lambda path: (path.name.lower(), path.name),
    )
    if not elf_files:
        raise SystemExit(f"no application ELFs found in {data_dir}")

    lines = []
    names = set()
    digests = set()
    for elf_path in elf_files:
        folded_name = elf_path.name.casefold()
        if folded_name in names:
            raise SystemExit(f"duplicate application name: {elf_path.name}")
        names.add(folded_name)

        data = elf_path.read_bytes()
        if len(data) < 64 or data[:4] != b"\x7fELF" or data[4] != 2 or data[5] != 1:
            raise SystemExit(f"not a little-endian ELF64 file: {elf_path}")
        elf_type, machine = struct.unpack_from("<HH", data, 16)
        if elf_type != 3 or machine != 62:
            raise SystemExit(f"not an AMD64 ET_DYN application: {elf_path}")

        digest = hashlib.blake2b(data, digest_size=64).hexdigest()
        if digest in digests:
            raise SystemExit(f"duplicate application hash: {elf_path.name}")
        digests.add(digest)
        lines.append(f"{digest} = SimpleOS application {elf_path.name}")

    output = data_dir / "signatures.ini"
    temporary = data_dir / "signatures.ini.tmp"
    temporary.write_bytes(("\n".join(lines) + "\n").encode("utf-8"))
    temporary.replace(output)
    print(f"Generated {output} ({len(lines)} entries)")


if __name__ == "__main__":
    main()
