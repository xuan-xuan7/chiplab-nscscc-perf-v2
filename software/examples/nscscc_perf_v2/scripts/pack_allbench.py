"""Pack allbench loader.bin + 20 sub-payload bins into a single inst_data.bin (ALBD bundle)."""

import argparse
from pathlib import Path
import struct

BUNDLE_MAGIC = 0x414C4244  # "ALBD"
LOADER_SLOT_SIZE = 0x4000  # 16 KiB: 0x1C000000..0x1C003FFF

ORDER_20 = [
    ("nsichneu",   "short"),
    ("slre",       "short"),
    ("huffbench",  "short"),
    ("json_parser","short"),
    ("coremark",   "short"),
    ("bigint",     "short"),
    ("chacha20",   "short"),
    ("stream",     "short"),
    ("rbtree",     "short"),
    ("lz",         "short"),
    ("gemm",       "short"),
    ("ntt",        "short"),
    ("stencil",    "short"),
    ("cholesky",   "short"),
    ("sqlite",     "long"),
    ("tcc",        "long"),
    ("bzip2",      "long"),
    ("picosat",    "long"),
    ("libtommath", "long"),
    ("kissfft",    "long"),
]


def pad4(b: bytes) -> bytes:
    rem = len(b) % 4
    return b if rem == 0 else b + b"\x00" * (4 - rem)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--loader", type=Path, required=True, help="Compiled loader.bin")
    ap.add_argument("--bins-dir", type=Path, required=True, help="Dir containing <name>.bin sub-payloads")
    ap.add_argument("--out", type=Path, required=True, help="Output inst_data.bin")
    args = ap.parse_args()

    loader = args.loader.read_bytes()
    if len(loader) > LOADER_SLOT_SIZE:
        raise RuntimeError(f"loader.bin ({len(loader)} B) exceeds {LOADER_SLOT_SIZE} B slot")
    loader_padded = loader + b"\x00" * (LOADER_SLOT_SIZE - len(loader))

    header_size = 16 + len(ORDER_20) * 32  # magic,count,total_size,reserved + 20 * entry(32B)
    cur_off = header_size
    entries = bytearray()
    payloads = bytearray()

    for idx, (name, kind) in enumerate(ORDER_20, 1):
        p = args.bins_dir / f"{name}.bin"
        if not p.is_file():
            raise FileNotFoundError(f"Missing sub-payload bin: {p}")
        data = pad4(p.read_bytes())
        flags = 1 if kind == "long" else 0
        name_bytes = name.encode("ascii")[:15].ljust(16, b"\x00")
        entries += struct.pack("<IIII16s", idx, cur_off, len(data), flags, name_bytes)
        payloads += data
        cur_off += len(data)

    total_size = cur_off
    if total_size > 0x300000:
        raise RuntimeError(f"Bundle total_size ({total_size} B) exceeds 3 MiB high-DDR slot")

    bundle = struct.pack("<IIII", BUNDLE_MAGIC, len(ORDER_20), total_size, 0) + bytes(entries) + bytes(payloads)
    out_bytes = pad4(loader_padded + bundle)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_bytes(out_bytes)
    print(f"Packed {args.out}: loader={len(loader)} B, bundle={len(bundle)} B, total={len(out_bytes)} B ({len(out_bytes)/1024/1024:.2f} MiB)")


if __name__ == "__main__":
    main()
