"""Recreate the small signed test container and its two fixture bindings."""

import base64
from pathlib import Path
import sys


def main():
    destination = Path(sys.argv[1])
    destination.mkdir(parents=True, exist_ok=True)
    fixtures = Path(__file__).with_name("fixtures")
    for name in ("new04.btw", "current.btwbind", "previous.btwbind"):
        encoded = (fixtures / (name + ".b64")).read_text(encoding="ascii")
        (destination / name).write_bytes(base64.b64decode(encoded.strip(), validate=True))


if __name__ == "__main__":
    main()
