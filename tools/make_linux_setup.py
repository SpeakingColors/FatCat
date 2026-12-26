#!/usr/bin/env python3
"""Put a product behind the installer program: one file to double click.
make_linux_setup.py STUB OUT --name N --version V --comment C --vst3 X.vst3 --app BIN --manual PDF --icon PNG
                    [--flatpak F --flatpak-id ID --flatpak-runtime 25.08] [--replaces Old.vst3 ...]"""
import argparse, io, json, os, struct, zipfile
from pathlib import Path
a = argparse.ArgumentParser(); a.add_argument("stub"); a.add_argument("out")
for n in ("name", "version", "comment", "vst3", "app", "manual", "icon"): a.add_argument("--" + n, required=True)
for n in ("flatpak", "flatpak-id", "flatpak-runtime"): a.add_argument("--" + n, default="")
a.add_argument("--replaces", nargs="*", default=[]); o = a.parse_args()
slug = "".join(c for c in o.name.lower() if c.isalnum() or c == "-")
info = dict(name=o.name, slug=slug, version=o.version, comment=o.comment, payload=True, replaces=o.replaces, flatpak_id=o.flatpak_id, flatpak_runtime=o.flatpak_runtime)
b = io.BytesIO()
with zipfile.ZipFile(b, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    z.writestr("setup.json", json.dumps(info))
    root = Path(o.vst3); files = [f for f in sorted(root.rglob("*")) if f.is_file()]
    assert any(f.suffix == ".so" for f in files), "no plugin in " + o.vst3
    for f in files: z.write(f, "vst3/" + f.relative_to(root).as_posix())
    z.write(o.app, "app"); z.write(o.manual, "manual.pdf"); z.write(o.icon, "icon.png")
    if o.flatpak: z.write(o.flatpak, "extension.flatpak", zipfile.ZIP_STORED)
d = b.getvalue()
with open(o.out, "wb") as f: f.write(Path(o.stub).read_bytes()); f.write(d); f.write(struct.pack("<q", len(d))); f.write(b"S87SETUP")
os.chmod(o.out, 0o755); print(o.out, os.path.getsize(o.out) // 1024, "KB")
