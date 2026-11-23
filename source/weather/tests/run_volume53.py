"""Compile and run the actual production bridge under GCC undefined-behaviour sanitizer."""
from pathlib import Path
import hashlib,json,subprocess,tempfile,sys
root=Path(__file__).resolve().parents[3]
with tempfile.TemporaryDirectory() as temp:
 exe=Path(temp)/'weather53'
 subprocess.run(['gcc','-O2','-fshort-wchar','-fno-builtin','-ffunction-sections','-fdata-sections','-Wno-attributes','-Wno-builtin-declaration-mismatch','-fsanitize=undefined','-fno-sanitize-recover=all',str(root/'source/weather/tests/test_volume_runtime53.c'),'-Wl,--gc-sections','-o',str(exe)],check=True)
 result=subprocess.run([str(exe)],check=True,capture_output=True,text=True)
 print(result.stdout,end='')
 files=['BTWWeather.c','host_081.h','volume_runtime53.h','volume_policy53.h','cloud_unwind53.h','tests/test_volume_runtime53.c']
 report={'status':'PASS','sanitizer':'GCC -O2 UBSan no recovery','stdout':result.stdout.strip(),'source_sha256':{s:hashlib.sha256((root/'source/weather'/s).read_bytes()).hexdigest() for s in files},'limitations':'Portable execution of actual bridge with OSG/WinAPI doubles; actual driver rendering is a separate real OSG/EGL gate. Not Windows or user GPU execution.'}
 if len(sys.argv)>1:(root/sys.argv[1]).write_text(json.dumps(report,indent=2)+'\n')
