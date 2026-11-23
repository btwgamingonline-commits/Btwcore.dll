"""Run project checks against actual C/Lua implementation, using Linux/WSL GCC."""
import argparse
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

def main():
    ap=argparse.ArgumentParser();ap.add_argument('--plugins',type=Path);ap.add_argument('--build',action='store_true')
    args=ap.parse_args();root=Path(__file__).resolve().parents[2]
    lua=shutil.which('texlua')or shutil.which('lua')
    if not lua:raise SystemExit('Lua 5.1+ or texlua is needed for the server checks')
    log=[]
    def run(command):
        result=subprocess.run(command,cwd=root,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
        log.append('$ '+' '.join(map(str,command))+'\n'+result.stdout)
        print(result.stdout,end='')
        if result.returncode:raise RuntimeError('Check failed: '+str(command))
    try:
        if args.build:
            run([sys.executable,str(root/'source/native/build_quest.py')])
            run([sys.executable,'-m','ziglang','cc','-target','x86_64-windows-msvc','-O2','-ffreestanding','-fno-builtin',
                 '-c',str(root/'source/integration/BTWQuestLoader.c'),'-o',str(root/'build/quest/loader.obj')])
        for name in ('test_catalog.py','test_dependencies.py','test_markers.py','test_simplify.py','test_adventure_catalog.py'):
            run([sys.executable,str(root/'source/tests'/name)])
        run([lua,str(root/'source/tests/test_server.lua'),str(root)])
        run([lua,str(root/'source/tests/test_adventures.lua'),str(root)])
        run([lua,str(root/'source/tests/test_topics.lua'),str(root)])
        with tempfile.TemporaryDirectory()as tmp:
            (Path(tmp)/'player').mkdir()
            run([lua,str(root/'source/tests/test_store_files.lua'),str(root),tmp])
            run([lua,str(root/'source/tests/test_adventure_store.lua'),str(root),tmp])
            for name in ('test_native','test_projection','test_map_runtime','test_head_markers','test_head_policy'):
                binary=str(Path(tmp)/name)
                run(['gcc','-O1','-g','-fsanitize=undefined','-fshort-wchar','-ffunction-sections','-fdata-sections',
                     '-Wno-attributes','-Wno-builtin-declaration-mismatch',str(root/'source/tests'/(name+'.c')),
                     '-Wl,--gc-sections','-lm','-o',binary])
                run([binary])
        run([sys.executable,str(root/'source/tests/verify_binary.py'),str(root)])
        if args.plugins:run([sys.executable,str(root/'source/tests/verify_catalog.py'),str(root),str(args.plugins.resolve())])
    finally:
        (root/'validation').mkdir(exist_ok=True)
        (root/'validation/test_output.txt').write_text('\n'.join(log),encoding='utf-8')
    print('PASS all requested checks')

if __name__=='__main__':main()
