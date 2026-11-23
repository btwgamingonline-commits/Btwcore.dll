"""Quest is embedded in BTWCore; use the unified build and private linking."""
from pathlib import Path
import subprocess,sys
root=Path(__file__).resolve().parents[4]
subprocess.run([sys.executable,str(root/'tools/build_zig.py')],cwd=root,check=True)
