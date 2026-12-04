"""Read-only verification of an existing Win64 game folder. No network access."""
import argparse
import hashlib
import json
from pathlib import Path

def digest(path):
    if not path.is_file():
        return None
    with path.open("rb") as source:
        return hashlib.file_digest(source,"sha256").hexdigest()

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("client_root",type=Path)
    p.add_argument("--exe",type=Path,help="Actual gameplay EXE; the default name is BTWmp-ClassicGrid.exe")
    args=p.parse_args()
    release=Path(__file__).resolve().parents[1]
    spec=json.loads((release/"docs/RUNTIME_210_CHECKS.json").read_text(encoding="utf-8"))
    root=args.client_root
    game_hash=digest(args.exe or root/"BTWmp-ClassicGrid.exe")
    role=("missing" if game_hash is None else "supported-game" if game_hash==spec["client"]["expected_game_exe_sha256"]
          else "BTW-launcher" if game_hash==spec["inputs"]["BTW.exe (3)"] else "other-build")
    gui=digest(root/"MyGUIEngine.dll")
    core=digest(root/"BTWCore.dll")
    rel=Path("resources/mygui/openmw_settings_window.layout")
    result={"fileRole":role,"gameExeSha256":game_hash,"moduleMatches":core==spec["core_sha256"],
            "myguiMatches":gui=="f961ea0c483d00e66979d4b0bb63001507b758e86bff1734644d04bb888cefd7",
            "settingsLayoutMatches":digest(root/rel)==digest(release/"client"/rel)}
    print(json.dumps(result,ensure_ascii=False,indent=2))
    return 0 if role=="supported-game" and all(result[k] for k in ("moduleMatches","myguiMatches","settingsLayoutMatches")) else 2
if __name__=="__main__":
    raise SystemExit(main())
