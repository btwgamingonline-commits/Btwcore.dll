"""Build the separate, deliberately minimal BTWCore.dll for a clean test copy."""
from pathlib import Path
import subprocess,sys
root=Path(__file__).resolve().parents[2];src=root/'source';build=root/'build/quest';build.mkdir(parents=True,exist_ok=True)
zig=[sys.executable,'-m','ziglang'];flags=['-target','x86_64-windows-msvc','-O2','-g0','-ffreestanding','-fno-builtin','-fno-stack-protector','-fno-strict-aliasing','-funwind-tables','-fasynchronous-unwind-tables']
for name in ['kernel32','msvcrt','bcrypt']:
    subprocess.run(zig+['lib','/machine:x64','/def:imports/'+name+'.def','/out:'+str(build/(name+'.lib'))],cwd=src,check=True)
for name in ['BTWQuestTestCore','BTWQuestLoader']:
    subprocess.run(zig+['cc',*flags,'-c','integration/'+name+'.c','-o',str(build/(name+'.obj'))],cwd=src,check=True)
subprocess.run(zig+['cc','-target','x86_64-windows-msvc','-g0','-c','chkstk.s','-o',str(build/'chkstk.obj')],cwd=src,check=True)
out=root/'test_core/BTWCore.dll';out.parent.mkdir(exist_ok=True)
subprocess.run(zig+['build-lib','-target','x86_64-windows-msvc','-dynamic','-fentry=DllMain','-O','ReleaseFast','-femit-bin='+str(out),*[str(build/(n+'.obj'))for n in ['BTWQuestTestCore','BTWQuestLoader','chkstk']],*[str(build/(n+'.lib'))for n in ['kernel32','msvcrt','bcrypt']]],cwd=src,check=True)
print('PASS Windows x64 test core:',out)
