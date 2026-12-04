from pathlib import Path
import argparse, json, os, subprocess, sys, tempfile
from lupa.lua51 import LuaRuntime
ROOT=Path(__file__).resolve().parents[1]

def main():
 p=argparse.ArgumentParser();p.add_argument('--build',action='store_true');p.add_argument('--sdk',type=Path);p.add_argument('--include',type=Path,action='append',default=[]);a=p.parse_args()
 logs=[];results=[]
 def run(name,cmd,env=None):
  r=subprocess.run(list(map(str,cmd)),text=True,capture_output=True,env=env);logs.append(name+'\n'+r.stdout+r.stderr);results.append({'name':name,'passed':r.returncode==0});print(name,'PASS'if r.returncode==0 else'FAIL',flush=True)
  if r.returncode:print(r.stdout+r.stderr,flush=True)
 if a.build:run('Windows DLL build',[sys.executable,ROOT/'source/client/build.py'])
 for filename,label in [('test_core.lua','Lua 5.1 fixed-price transactions (14 cases)'),('test_timed_core.lua','Lua 5.1 timed auctions and failure recovery (30 cases)')]:
  lines=[]
  try:
   lua=LuaRuntime(unpack_returned_tuples=True);lua.globals().arg=lua.table_from({1:str(ROOT)});lua.globals().print=lambda *v:lines.append(' '.join(map(str,v)));lua.execute((ROOT/'tests'/filename).read_text());ok=True
  except Exception as e:ok=False;lines.append(str(e))
  results.append({'name':label,'passed':ok});logs.append('\n'.join(lines));print(label,ok,flush=True)
 for name in ['test_data.py','test_server_sync.py','test_adapter.py','test_native_integration.py']:run(name,[sys.executable,ROOT/'tests'/name])
 with tempfile.TemporaryDirectory()as tmp:
  exe=Path(tmp)/'client_test'
  run('C client ASan/UBSan build',['gcc','-std=c11','-Wall','-Wextra','-Werror','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',ROOT/'tests/test_client.c',ROOT/'source/client/BTWAuction.c','-lm','-o',exe])
  if exe.exists():env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0');run('C client ASan/UBSan',[exe],env)
 if a.sdk:
  cmd=['g++','-std=c++17','-fsyntax-only','-Wno-deprecated-declarations','-I'+str(a.sdk.resolve())]
  cmd+=['-I'+str(i.resolve())for i in a.include];cmd+=[ROOT/'source/integration/OpenMWAuctionBridge.cpp'];run('MyGUI/OSG bridge against pinned TES3MP SDK',cmd)
 import pefile,hashlib
 dll=ROOT/'client/BTWAuction.dll';pe=pefile.PE(str(dll));exports={v.name.decode()for v in pe.DIRECTORY_ENTRY_EXPORT.symbols}
 expected={'BTWAuction_'+n for n in ['GetABI','GetVersion','GetFrame','Initialize','Tick','Shutdown','ServerMessage','Action','SetOffer','SetSale','InventoryApplied']}
 ok=exports==expected and pe.FILE_HEADER.Machine==0x8664 and bool(pe.OPTIONAL_HEADER.DllCharacteristics&0x140==0x140)
 results.append({'name':'PE AMD64 exports and ASLR/NX','passed':ok})
 report={'checks':results,'failures':[x['name']for x in results if not x['passed']],
  'dllSHA256':hashlib.sha256(dll.read_bytes()).hexdigest(),'engineSDK':'49be5b6405d6ab427e06ed350cf76c715a1f3bdd'if a.sdk else None,
  'abi':2,'protocol':'@BA2','exports':sorted(exports),'windows_game_live_test':False,'two_client_game_test':False,'native_gui_runtime_test':False,
  'note':'Engine adapter syntax/API checked when SDK supplied; integration still requires building it into the actual client.'}
 (ROOT/'validation/test_results.json').write_text(json.dumps(report,indent=2)+'\n');(ROOT/'validation/test_output.txt').write_text('\n\n'.join(logs)+'\n')
 return bool(report['failures'])
if __name__=='__main__':sys.exit(main())
