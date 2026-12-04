from pathlib import Path
import subprocess,sys,os
root=Path(__file__).resolve().parents[3];out=root/'build/rings60';out.mkdir(parents=True,exist_ok=True)
args=[sys.executable,'-m','ziglang','cc','-target','x86_64-linux-gnu','-O1','-g','-fdeclspec','-DRINGS_HOST_TEST','-fno-builtin','-Wno-ignored-attributes','-ffunction-sections','-fdata-sections','-Wl,--gc-sections',str(root/'source/rings/tests/native_fixture.c'),'-o',str(out/'native_fixture')]
if '--sanitize' in sys.argv:args[4:4]=['-fsanitize=undefined','-fno-sanitize=function','-fno-sanitize-recover=all']
subprocess.run(args,check=True);subprocess.run([str(out/'native_fixture')],check=True)
