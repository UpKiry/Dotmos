"""Compare unpacked PetUI payloads, ignoring ZIP timestamps and compression."""
import hashlib
import sys
from zipfile import ZipFile

with ZipFile(sys.argv[1]) as release, ZipFile(sys.argv[2]) as candidate:
    def files(z):
        names = [i.filename for i in z.infolist() if not i.is_dir()]
        if len(names) != len(set(names)):
            raise SystemExit(f"Duplicate entry in {z.filename}")
        return {name: hashlib.sha256(z.read(name)).hexdigest() for name in names}

    old, new = files(release), files(candidate)
    changed = sorted(k for k in old.keys() | new.keys() if old.get(k) != new.get(k))
    if changed:
        raise SystemExit("Different payloads: " + ", ".join(changed))
    print(f"{len(new)} matching files. WASM SHA-256: {new['runtime/app.wasm']}")
