"""Resolve every named PE import, including forwarded exports, against x64 providers.
Use --system-dir on a real Windows System32 directory or compatible PE provider set.
Default input is a frozen export-only Wine 9.0 fixture; it is not a Windows runtime test.
"""
from pathlib import Path
import argparse,hashlib,json,pefile
r=Path(__file__).resolve().parents[1]
a=argparse.ArgumentParser();a.add_argument('--system-dir',type=Path);a.add_argument('--capture',action='store_true');args=a.parse_args()
fixture=r/'tests/system_exports50.json'
if args.capture:
 assert args.system_dir
 providers={}
 for path in sorted(args.system_dir.glob('*.dll')):
  p=pefile.PE(str(path),fast_load=True);p.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_EXPORT']])
  if not hasattr(p,'DIRECTORY_ENTRY_EXPORT'):continue
  providers[path.name.lower()]={'sha256':hashlib.sha256(path.read_bytes()).hexdigest(),
   'machine':p.FILE_HEADER.Machine,'exports':{x.name.decode():x.forwarder.decode() if x.forwarder else None for x in p.DIRECTORY_ENTRY_EXPORT.symbols if x.name}}
 # Only retain the six direct providers and the closure of their used forwarders.
 live={};p=pefile.PE(str(r/'client/BTWCore.dll'))
 def keep(dll,name):
  live[dll]=providers[dll];forward=providers[dll]['exports'][name]
  if forward:
   target,symbol=forward.rsplit('.',1);keep(target.lower()+'.dll',symbol)
 for d in p.DIRECTORY_ENTRY_IMPORT:
  for i in d.imports:keep(d.dll.decode().lower(),i.name.decode())
 for name in ('RtlAddFunctionTable','RtlDeleteFunctionTable'):keep('kernel32.dll',name)
 fixture.write_text(json.dumps({'provider':'Wine 9.0 Ubuntu 9.0~repack-4build3 x86_64-windows PE export tables','scope':'Export names and forwarders only; no provider binaries distributed. This is not a native Windows verification.','providers':live},indent=2)+'\n')
data=json.loads(fixture.read_text());providers=data['providers']
if args.system_dir and not args.capture:
 providers={}
 def load(dll):
  if dll not in providers:
   path=args.system_dir/dll;p=pefile.PE(str(path));providers[dll]={'machine':p.FILE_HEADER.Machine,'exports':{x.name.decode():x.forwarder.decode() if x.forwarder else None for x in p.DIRECTORY_ENTRY_EXPORT.symbols if x.name}}
  return providers[dll]
else:
 def load(dll):return providers[dll]
def resolve(dll,name,seen=()):
 assert (dll,name) not in seen,('forwarder cycle',seen)
 p=load(dll);assert p['machine']==0x8664,(dll,'not x64');assert name in p['exports'],(dll,name,'missing export')
 forward=p['exports'][name];chain=[dll+'!'+name]
 if forward:
  target,symbol=forward.rsplit('.',1);chain+=resolve(target.lower()+'.dll',symbol,seen+((dll,name),))
 return chain
# Regression: the RC49 import defect is rejected by the same provider resolver.
for invalid in ['InterlockedCompareExchange','InterlockedExchange']:
 try:resolve('kernel32.dll',invalid)
 except AssertionError:pass
 else:raise AssertionError('fixture no longer reproduces the exact RC49 defect')
core=pefile.PE(str(r/'client/BTWCore.dll'));chains=[]
for d in core.DIRECTORY_ENTRY_IMPORT:
 for i in d.imports:
  assert i.name,('unexpected ordinal import',d.dll,i.ordinal)
  chains.append(resolve(d.dll.decode().lower(),i.name.decode()))
dynamic_unwind={name:resolve('kernel32.dll',name) for name in ('RtlAddFunctionTable','RtlDeleteFunctionTable')}
report={'release':'RC12.106','core_sha256':hashlib.sha256((r/'client/BTWCore.dll').read_bytes()).hexdigest(),
 'provider':str(args.system_dir) if args.system_dir and not args.capture else data['provider'],'resolved_imports':len(chains),'chains':chains,
 'dynamic_unwind_lookups':dynamic_unwind,
 'regression':'Both erroneous RC49 kernel32 Interlocked imports rejected by provider export lookup',
 'limitations':['Static PE import/export/forwarder resolution; not a Windows process or gameplay run.']}
(r/'docs/SYSTEM_IMPORTS_RC12_106.json').write_text(json.dumps(report,indent=2)+'\n')
print('PASS all',len(chains),'PE import symbols and forwarders; both original RC49 missing exports rejected')
