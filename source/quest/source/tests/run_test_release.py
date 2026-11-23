"""Checks for the composed 0.7.2 test delivery. Linux/WSL, Python3, GCC.
All existing 0.7 quest/transport regression cases remain included.
"""
import os
import argparse,hashlib,json,subprocess,sys,tempfile
from pathlib import Path
from lupa.lua51 import LuaRuntime

def main():
    p=argparse.ArgumentParser();p.add_argument('--build',action='store_true');p.add_argument('--host',type=Path);p.add_argument('--base',type=Path);p.add_argument('--plugins',type=Path)
    a=p.parse_args();
    if a.plugins:os.environ['BTW_QUEST_TEST_PLUGINS']=str(a.plugins.resolve())
    root=Path(__file__).resolve().parents[2];logs=[]
    def run(cmd):
        r=subprocess.run([str(x)for x in cmd],cwd=root,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
        logs.append('$ '+' '.join(map(str,cmd))+'\n'+r.stdout);print(r.stdout,end='',flush=True)
        if r.returncode:raise RuntimeError(str(cmd))
    try:
        if a.build:
            run([sys.executable,root/'source/native/build_quest.py'])
            run([sys.executable,root/'source/integration/build_test_core.py'])
        for name in ['test_catalog','test_dependencies','test_markers','test_simplify','test_adventure_catalog','test_quest_items','test_policy','test_alternatives']:
            run([sys.executable,root/'source/tests'/(name+'.py')])
        with tempfile.TemporaryDirectory()as tmp:
            (Path(tmp)/'player').mkdir()
            for name in ['test_server','test_adventures','test_topics','test_store_files','test_adventure_store','test_quest_items','test_safety','test_pickups','test_alternatives','test_recovery_transaction']:
                runtime=LuaRuntime(unpack_returned_tuples=True);runtime.globals().arg=runtime.table_from({1:str(root),2:tmp})
                lines=[];runtime.globals().print=lambda *args:lines.append(' '.join(map(str,args)))
                runtime.execute((root/'source/tests'/(name+'.lua')).read_text(encoding='utf-8'))
                result='\n'.join(lines)+'\n';logs.append('Lua 5.1 '+name+'\n'+result);print(result,end='',flush=True)
            for name in ['test_native','test_projection','test_map_runtime','test_head_markers','test_head_policy','test_items_runtime']:
                out=Path(tmp)/name
                run(['gcc','-O1','-g','-fsanitize=undefined','-fno-sanitize-recover=undefined','-fshort-wchar','-ffunction-sections','-fdata-sections',
                     '-Wno-attributes','-Wno-builtin-declaration-mismatch',root/'source/tests'/(name+'.c'),'-Wl,--gc-sections','-lm','-o',out])
                run([out])
        cmd=[sys.executable,root/'source/tests/verify_binary.py',root]
        if a.host:cmd+=['--host',a.host.resolve()]
        run(cmd)
        if a.base:
            names=['client/BTWQuestSimple.esp','client/BTWQuestAdventures.esp','client/BTWQuestControl.esp',
                   'source/native/quest_catalog.h','source/native/head_catalog.h','source/native/topics_catalog.h','source/native/adventure_catalog.h']
            names += ['server/scripts/custom/'+x.name for x in (a.base/'server/scripts/custom').glob('*.lua')]
            for name in names:
                assert (root/name).read_bytes()==(a.base/name).read_bytes(),name
            text='PASS unchanged 0.7.0 content/transport: '+str(len(names))+' files\n';logs.append(text);print(text,end='')
    finally:
        (root/'validation/test_output_073.txt').write_text('\n'.join(logs),encoding='utf-8')
    with (root/'validation/test_output_073.txt').open('a')as f:f.write('\nPASS all requested 0.7.3 checks\n')
    print('PASS all requested 0.7.3 checks')
if __name__=='__main__':main()
