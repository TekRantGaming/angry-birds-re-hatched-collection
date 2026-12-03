"""Extract the files of an Xbox 360 STFS package (LIVE, PIRS or CON): a title update or downloadable content.

Usage:
  python -I stfs_extract.py <package> <out_dir>      extract every file
  python -I stfs_extract.py <package>                list the header and the files

Only reads the package. A port of tools/StfsExtract.cs from the TekRantGaming ports.
"""
import os
import struct
import sys

BLOCKS_PER_LEVEL = (0xAA, 0x70E4, 0x4AF768)


class Stfs:
    def __init__(self, path):
        with open(path, "rb") as f:
            self.data = f.read()
        d = self.data
        self.magic = d[:4]
        if self.magic not in (b"LIVE", b"PIRS", b"CON "):
            raise SystemExit(f"{path}: not an STFS package ({self.magic!r})")
        header_size = struct.unpack(">I", d[0x340:0x344])[0]
        self.base = (header_size + 0xFFF) & ~0xFFF
        self.shift = 0 if d[0x37B] & 1 else 1
        self.content_type = struct.unpack(">I", d[0x344:0x348])[0]
        self.title_id = struct.unpack(">I", d[0x360:0x364])[0]
        self.display_name = d[0x411:0x411 + 0x80].decode("utf-16-be", "replace").split("\0")[0]
        self.ft_blocks = struct.unpack("<H", d[0x37C:0x37E])[0]
        self.ft_start = int.from_bytes(d[0x37E:0x381], "little")

    def block_offset(self, block):
        b = block
        for per in BLOCKS_PER_LEVEL:
            b += ((block + per) // per) << self.shift
            if block < per:
                break
        return self.base + (b << 12)

    def hash_block(self, block):
        step0 = 0xAB if self.shift == 0 else 0xAC
        if block < 0xAA:
            return 0
        num = (block // 0xAA) * step0
        num += ((block // 0x70E4) + 1) << self.shift
        if block // 0x70E4 == 0:
            return num
        return num + (1 << self.shift)

    def next_block(self, block):
        entry = self.base + (self.hash_block(block) << 12) + (block % 0xAA) * 0x18
        return int.from_bytes(self.data[entry + 0x15:entry + 0x18], "big")

    def files(self):
        d = self.data
        entries = []
        blk = self.ft_start
        for _ in range(self.ft_blocks):
            off = self.block_offset(blk)
            entries += [off + e * 0x40 for e in range(0x40)]
            blk = self.next_block(blk)
        names, parents = [], []
        for e in entries:
            n = d[e + 0x28] & 0x3F
            if n == 0:
                names.append(None)
                parents.append(-1)
                continue
            names.append(d[e:e + n].decode("ascii", "replace"))
            parents.append(struct.unpack(">H", d[e + 0x32:e + 0x34])[0])

        def path_of(i, depth=0):
            if depth > 64:
                raise SystemExit("bad file table")
            p = parents[i]
            return names[i] if p == 0xFFFF else path_of(p, depth + 1) + "/" + names[i]

        out = []
        for i, e in enumerate(entries):
            if names[i] is None:
                continue
            flags = d[e + 0x28]
            out.append({
                "path": path_of(i),
                "dir": bool(flags & 0x80),
                "contiguous": bool(flags & 0x40),
                "start": int.from_bytes(d[e + 0x2F:e + 0x32], "little"),
                "blocks": int.from_bytes(d[e + 0x29:e + 0x2C], "little"),
                "size": struct.unpack(">I", d[e + 0x34:e + 0x38])[0],
            })
        return out

    def read(self, f):
        chunks, remaining, b = [], f["size"], f["start"]
        for _ in range(f["blocks"]):
            if remaining <= 0:
                break
            n = min(0x1000, remaining)
            o = self.block_offset(b)
            chunks.append(self.data[o:o + n])
            remaining -= n
            b = b + 1 if f["contiguous"] else self.next_block(b)
        return b"".join(chunks)


def main():
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    pkg = Stfs(sys.argv[1])
    print(f"{pkg.magic.decode()} title {pkg.title_id:08X} type {pkg.content_type:08X} '{pkg.display_name}'")
    out_dir = sys.argv[2] if len(sys.argv) > 2 else None
    count = 0
    for f in pkg.files():
        if out_dir is None:
            print(f"{'<dir>' if f['dir'] else f['size']:>10}  {f['path']}")
            continue
        full = os.path.join(out_dir, *f["path"].split("/"))
        if f["dir"]:
            os.makedirs(full, exist_ok=True)
            continue
        os.makedirs(os.path.dirname(full), exist_ok=True)
        with open(full, "wb") as o:
            o.write(pkg.read(f))
        count += 1
        print(f"{f['size']:>10}  {f['path']}")
    if out_dir is not None:
        print(f"Extracted {count} files.")


if __name__ == "__main__":
    main()
