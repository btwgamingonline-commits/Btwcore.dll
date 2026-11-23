"""Apply a two-cell exterior profile to an existing TES3MP user settings file."""
import argparse
import codecs
import os
import re
import stat
import tempfile
from pathlib import Path

def updated(data):
    bom = codecs.BOM_UTF8 if data.startswith(codecs.BOM_UTF8) else b""
    rows = data[len(bom):].splitlines(keepends=True)
    eol = b"\r\n" if b"\r\n" in data else b"\n"
    values = {(b"Terrain", b"distant terrain"): b"true", (b"Camera", b"viewing distance"): b"16384"}
    section = None
    seen = set()
    for i, line in enumerate(rows):
        header = re.fullmatch(rb"\s*\[([^\]]+)\]\s*(?:#.*)?", line.rstrip(b"\r\n"))
        if header:
            section = header[1].strip()
            continue
        field = re.fullmatch(rb"([ \t]*)([^#=\r\n]+?)([ \t]*=[ \t]*)([^#\r\n]*?)([ \t]*(?:#[^\r\n]*)?)(\r?\n)?", line)
        if not field:
            continue
        key = (section, field[2])
        if key not in values:
            continue
        if key in seen:
            raise ValueError("Repeat setting: "+field[2].decode())
        seen.add(key)
        rows[i]=b"".join([field[1],field[2],field[3],values[key],field[5],field[6] or b""])
    # Insert into an existing or new section, retaining every unrelated byte.
    for (section,key),value in values.items():
        if (section,key) in seen:
            continue
        pos=next((i for i,row in enumerate(rows) if re.fullmatch(rb"\s*\["+section+rb"\]\s*(?:#.*)?",row.rstrip(b"\r\n"))),None)
        if pos is None:
            if rows and not rows[-1].endswith(b"\n"): rows[-1]+=eol
            rows.extend([b"["+section+b"]"+eol,key+b" = "+value+eol])
        else:
            if not rows[pos].endswith(b"\n"): rows[pos]+=eol
            rows.insert(pos+1,key+b" = "+value+eol)
    return bom+b"".join(rows)

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("config",type=Path)
    args=parser.parse_args()
    path=args.config.resolve(strict=True)
    original=path.read_bytes(); output=updated(original)
    if original==output:
        print("Two-cell profile already active");return
    with tempfile.NamedTemporaryFile(dir=path.parent,prefix=".btw-view-",delete=False) as out:
        temp=Path(out.name)
        try:
            out.write(output);out.flush();os.fsync(out.fileno())
        except BaseException:
            out.close();temp.unlink(missing_ok=True);raise
    try:
        os.chmod(temp,stat.S_IMODE(path.stat().st_mode))
        if path.read_bytes()!=original:raise RuntimeError("Settings changed during update; retry with the game closed")
        os.replace(temp,path)
    finally:temp.unlink(missing_ok=True)
    print("Distant terrain enabled. Camera viewing distance: 16384.")

if __name__=="__main__":
    main()
