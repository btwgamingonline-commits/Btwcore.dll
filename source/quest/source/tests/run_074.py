"""Offline release checks; no Windows game/network playthrough is claimed."""
from pathlib import Path
import argparse,json,subprocess,sys,tempfile,os
from lupa.lua51 import LuaRuntime

def main():
    p=argparse.ArgumentParser();p.add_argument('--host',type=Path);p.add_argument('--build',action='store_true');p.add_argument('--masters',type=Path);a=p.parse_args()
    if a.masters:os.environ['BTW_QUEST_TEST_PLUGINS']=str(a.masters.resolve())
    root=Path(__file__).resolve().parents[2];log=[];failures=[];checks=0
    def run(name,cmd):
        nonlocal checks
        r=subprocess.run(list(map(str,cmd)),cwd=root,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
        checks+=1;log.append(name+'\n'+r.stdout);print(name, 'PASS' if r.returncode==0 else 'FAIL',flush=True)
        if r.returncode:failures.append(name);print(r.stdout[-4000:],flush=True)
    if a.build:
        run('Windows DLL build',[sys.executable,root/'source/native/build_quest.py'])
        run('Isolated test core build',[sys.executable,root/'source/integration/build_test_core.py'])
    for name in ['test_catalog','test_dependencies','test_markers','test_simplify','test_adventure_catalog','test_quest_items','test_policy','test_alternatives','test_unified']:
        run(name,[sys.executable,root/'source/tests'/(name+'.py')])
    with tempfile.TemporaryDirectory() as tmp:
        (Path(tmp)/'player').mkdir()
        for name in ['test_server','test_adventures','test_topics','test_store_files','test_adventure_store','test_quest_items','test_safety','test_pickups','test_alternatives','test_recovery_transaction']:
            checks+=1;lines=[]
            try:
                lua=LuaRuntime(unpack_returned_tuples=True);lua.globals().arg=lua.table_from({1:str(root),2:tmp})
                lua.globals().print=lambda *v:lines.append(' '.join(map(str,v)))
                lua.execute((root/'source/tests'/(name+'.lua')).read_text());print(name+' Lua 5.1 PASS',flush=True)
            except Exception as e:failures.append(name+' Lua');lines.append(str(e));print(name+' Lua FAIL',str(e)[-1500:],flush=True)
            log.append(name+' Lua\n'+'\n'.join(lines))
        for name in ['test_native','test_projection','test_map_runtime','test_head_markers','test_head_policy','test_items_runtime','test_nif_runtime']:
            out=Path(tmp)/name
            run(name+' build',['gcc','-O1','-g','-fsanitize=undefined','-fno-sanitize-recover=undefined','-fshort-wchar',
                '-ffunction-sections','-fdata-sections','-Wno-attributes','-Wno-builtin-declaration-mismatch',
                root/'source/tests'/(name+'.c'),'-Wl,--gc-sections','-lm','-o',out])
            if out.exists():run(name,[out])
    cmd=[sys.executable,root/'source/tests/verify_binary.py',root]
    if a.host:cmd+=['--host',a.host.resolve()]
    run('PE/host ABI',cmd)
    (root/'validation/test_output_074.txt').write_text('\n\n'.join(log)+'\n')
    result={'checks':checks,'failures':failures,'windows_live_test':False,'two_client_test':False}
    (root/'validation/test_summary_074.json').write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(result),flush=True)
    return bool(failures)
if __name__=='__main__':sys.exit(main())
