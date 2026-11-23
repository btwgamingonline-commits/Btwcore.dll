"""Build the actual TES3MP0.8.1 parser against an available OSG SDK."""
from pathlib import Path
import hashlib,json,os,subprocess
R=Path(__file__).resolve().parents[1]
def native_tool():
 sdk=Path(os.environ['BTW_OSG51_ROOT']).resolve();sdk=sdk/'usr' if (sdk/'usr/include').exists() else sdk
 lib=sdk/'lib/x86_64-linux-gnu';v=R/'source/vendor/tes3mp_0_8_1/rc60_nif_native';cpp=R/'tools/native_nif60/inspect.cpp'
 sources=sorted((v/'components/nif').glob('*.cpp'))+[v/'components/debug/debuglog.cpp',cpp]
 h=hashlib.sha256()
 for p in sorted(v.rglob('*')):
  if p.is_file():h.update(p.read_bytes())
 h.update(cpp.read_bytes());h.update(str(sdk).encode())
 key=h.hexdigest();b=R/'build/native_nif60';b.mkdir(parents=True,exist_ok=True);exe=b/'inspect';stamp=b/'stamp'
 if not exe.exists() or not stamp.exists() or stamp.read_text()!=key:
  subprocess.run(['g++','-std=c++17','-O1','-I'+str(v),'-I'+str(sdk/'include'),*[str(p)for p in sources],'-L'+str(lib),'-losg','-lOpenThreads','-o',str(exe)],check=True)
  stamp.write_text(key)
 return exe,dict(os.environ,LD_LIBRARY_PATH=str(lib))
if __name__=='__main__':print(native_tool()[0])
