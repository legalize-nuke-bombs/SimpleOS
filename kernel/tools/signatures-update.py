import hashlib
import sys
from pathlib import Path

DATA_DIR = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else Path(__file__).resolve().parent.parent / "data"
OUTPUT_FILE = DATA_DIR / "signatures.ini"


def main():
    elf_files = sorted(path for path in DATA_DIR.glob("*.elf") if path.name != "kernel.elf")
    lines = []

    for elf_path in elf_files:
        digest = hashlib.blake2b(elf_path.read_bytes(), digest_size=64).hexdigest()
        lines.append(f"{digest} = SimpleOS application {elf_path.name}")

    OUTPUT_FILE.write_text("\n".join(lines) + ("\n" if lines else ""), encoding="utf-8")
    print(f"Generated {OUTPUT_FILE} ({len(elf_files)} entries)")


if __name__ == "__main__":
    main()
