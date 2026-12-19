import hashlib
from pathlib import Path

KERNEL_DIR = Path(__file__).resolve().parent.parent
DATA_DIR = KERNEL_DIR / "data"
OUTPUT_FILE = DATA_DIR / "signatures.ini"


def main():
    elf_files = sorted(DATA_DIR.glob("*.elf"))
    lines = []

    for elf_path in elf_files:
        digest = hashlib.blake2b(elf_path.read_bytes(), digest_size=64).hexdigest()
        lines.append(f"{digest} = SimpleOS application {elf_path.name}")

    OUTPUT_FILE.write_text("\n".join(lines) + ("\n" if lines else ""), encoding="utf-8")
    print(f"Generated {OUTPUT_FILE} ({len(elf_files)} entries)")


if __name__ == "__main__":
    main()
