"""Clean x64 MSVC-ABI build with pip ziglang==0.13.0 (bundled Clang/LLD).
Alternative to source/build.sh when standalone clang/lld-link are unavailable.
"""
import os, subprocess, sys, json, hashlib, argparse
from pathlib import Path
r=Path(__file__).resolve().parents[1];s=r/'source';b=r/'build';b.mkdir(exist_ok=True)
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--retain-equivalent',action='store_true',help='Retain the existing published Core only if a fresh build differs exclusively in PE timestamps/CodeView GUID')
host = parser.add_mutually_exclusive_group()
host.add_argument('--reference-exe',type=Path,help='Verify native call sites on a ClassicGrid reference PE')
host.add_argument('--native-host-probe',type=Path,help='Run the Win64 test executable against the newly built DLL')
parser.add_argument('--publish-current',action='store_true',help='Explicitly update server allowlists after separate deployment approval')
args=parser.parse_args()
if args.publish_current and not args.reference_exe:
 parser.error('--publish-current requires --reference-exe and an approved deployment')
retained=(r/'client/BTWCore.dll').read_bytes() if args.retain_equivalent else None
os.environ.pop('LINK',None)
if os.environ.get('BUILD_COMPAT','0') != '0':
    raise SystemExit('Standalone submodule DLL builds are forbidden; build only BTWCore.dll.')
for stale in (r/'client/Combat.dll', r/'client/oblivion.dll', r/'client/Combat.lib', r/'client/oblivion.lib'):
    if stale.exists(): stale.unlink()
zig=[sys.executable,'-m','ziglang']
def run(args):subprocess.run(zig+args,cwd=s,check=True)
for p in b.glob('*.obj'):p.unlink()
for lib in ['kernel32','msvcrt','bcrypt','winmm','shell32','winhttp']:
 run(['lib','/machine:x64','/def:imports/'+lib+'.def','/out:'+str(b/(lib+'.lib'))])
flags=['-target','x86_64-windows-msvc','-O2','-g0','-ffreestanding','-fno-builtin','-fno-math-errno','-fno-stack-protector','-fno-strict-aliasing','-funwind-tables','-fasynchronous-unwind-tables','-Wno-ignored-attributes','-DBTW_CORE_PRIVATE','-include','integration/module_api.h']
def compile(src,obj,extra=[]):run(['cc']+flags+extra+['-c',src,'-o',str(b/(obj+'.obj'))])
for unit in ['audio119/audio119','skills/BTWSkills_native','brutalcombat/BTWBrutalCombat','nameguard/nameguard','weather/BTWWeather','integration/gui_bridge','integration/quest_bridge72','integration/private_api','necromancer/BTWNecromancer','combat_loader','party/BTWPartyHUD','party/BTWPartyRules','party/BTWSummonHUD','cosmetic/BTWAnimatedPickup','netsync_integration','oblivion/oblivion_loader','oblivion/time/OblivionTime','rings/rings_loader60','core']:
 extra=[]
 if unit=='integration/private_api': extra=['-DBTW_CORE_RESOLVER']
 if unit=='nameguard/nameguard': extra=['-DBTW_NAMEGUARD_EMBEDDED']
 if unit=='weather/BTWWeather': extra=['-DBTW_WEATHER_EMBEDDED']
 if unit=='combat_loader': extra=['-DBTW_COMBAT_EMBEDDED']
 if unit=='oblivion/oblivion_loader': extra=['-DBTW_OBLIVION_EMBEDDED','-Ioblivion']
 compile(unit+'.c',unit.split('/')[-1],extra)
compile('quest/source/native/quest.c','BTWQuestEmbedded72',['-DBTW_QUEST_EMBEDDED72'])
compile('auction/client/BTWAuction.c','BTWAuctionClient80',['-DBTW_AUCTION_EMBEDDED80'])
for name in ['native80','gui80','preview80','log92']:compile('auction/'+name+'.c','BTWAuction'+name)
compile('shop/BTWShop.cpp','BTWShop',['-fno-exceptions','-fno-rtti'])
compile('doorpreview/BTWDoorPreview.c','BTWDoorPreviewEmbedded226')
compile('enchantmentfix/BTWEnchantmentFix.c','BTWEnchantmentFixEmbedded226')
compile('bettercombat/BetterCombat.c','BetterCombatEmbedded',['-DBTW_BETTERCOMBAT_EMBEDDED','-Ibettercombat'])
for unit,obj in [('BTWNetSync','BTWNetSyncEmbedded'),('blend_core','BTWNetSyncBlend')]:
 compile('netsync/'+unit+'.c',obj,['-DBTWNETSYNC_EMBEDDED','-Inetsync','-Ibridge'])
compile('skills/boss_armor84.S','BTWBossArmor84');compile('netsync/pose_thunk.s','BTWNetSyncPoseThunk');compile('skills/shield_magnitude68.s','BTWShieldMagnitude68');compile('chkstk.s','chkstk')
def link(name,objs,libs):
 run(['build-lib','-target','x86_64-windows-msvc','-dynamic','-fentry=DllMain','-O','ReleaseFast','-femit-bin='+str(r/'client'/(name+'.dll'))]+[str(x) for x in objs]+[str(b/(lib+'.lib')) for lib in libs])
# A failed previous run can leave Combat.obj behind while another build is
# still closing its handle. Never let that standalone DLL object enter Core.
link('BTWCore',sorted(p for p in b.glob('*.obj') if p.name not in ('Combat.obj','oblivion.obj')),['kernel32','msvcrt','bcrypt','winmm','shell32','winhttp'])
fresh=(r/'client/BTWCore.dll').read_bytes()
equivalence=None
if retained is not None:
 import pefile
 def metadata_ranges(blob):
  pe=pefile.PE(data=blob)
  spans=[(pe.FILE_HEADER.get_field_absolute_offset('TimeDateStamp'),4)]
  for debug in getattr(pe,'DIRECTORY_ENTRY_DEBUG',[]):
   spans.append((debug.struct.get_field_absolute_offset('TimeDateStamp'),4))
   off=debug.struct.PointerToRawData
   if debug.struct.Type==2 and blob[off:off+4]==b'RSDS':spans.append((off+4,16))
  return spans
 spans=metadata_ranges(fresh)
 assert spans==metadata_ranges(retained),'PE metadata layouts differ; do not retain old binary'
 def masked(blob):
  out=bytearray(blob)
  for off,size in spans:out[off:off+size]=bytes(size)
  return bytes(out)
 assert masked(fresh)==masked(retained),'Fresh executable/data differs beyond build metadata; rerun without --retain-equivalent for an intentional code change'
 equivalence={'status':'PASS','scope':'Entire PE equal after masking only COFF/debug timestamps and CodeView GUID; not byte-reproducible by default','fresh_build_sha256':hashlib.sha256(fresh).hexdigest(),'retained_sha256':hashlib.sha256(retained).hexdigest(),'metadata_ranges':[{'offset':off,'bytes':size}for off,size in spans],'different_bytes':sum(a!=b for a,b in zip(fresh,retained))}
 (r/'client/BTWCore.dll').write_bytes(retained)
# Historical companions must not accidentally be distributed beside the new
# unified build. Keep their exact bytes in the build workspace for rollback.
for name in ('BTWDoorPreview','BTWEnchantmentFix'):
 for suffix in ('.dll','.lib','.pdb'):
  old=r/'client'/(name+suffix)
  if old.is_file():
   retired=b/'retired_companions_225';retired.mkdir(exist_ok=True)
   target=retired/(name+'-'+hashlib.sha256(old.read_bytes()).hexdigest()+suffix)
   old.replace(target)
host_check = ['--reference-exe',str(args.reference_exe.resolve())] if args.reference_exe else []
if args.native_host_probe:
 subprocess.run([str(args.native_host_probe.resolve()),str((r/'client/BTWCore.dll').resolve())],check=True)
else:
 subprocess.run([sys.executable,str(r/'tools/verify_loader57.py'),*host_check],check=True)
subprocess.run([sys.executable,str(r/'tools/verify_system_imports57.py')],check=True)
subprocess.run([sys.executable,str(r/'tools/verify_osg57.py')],check=True)
if args.publish_current:
 subprocess.run([sys.executable,str(r/'tools/update_client_hashes.py'),'--add-current','--publish-current'],check=True)
else:
 print('Built candidate only; existing server hash allowlists were not modified.')
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
inputs=[p for p in sorted(s.rglob('*')) if p.is_file() and '__pycache__' not in p.parts and p.suffix != '.pyc' and not any(part.startswith('.') for part in p.relative_to(s).parts)]
identity={'compiler':'ziglang 0.13.0 / x86_64-windows-msvc','core_sha256':sha(r/'client/BTWCore.dll'),
          'build_script_sha256':sha(Path(__file__).resolve()),
          'embedded_door_source_sha256':sha(s/'doorpreview/BTWDoorPreview.c'),
          'embedded_enchantment_source_sha256':sha(s/'enchantmentfix/BTWEnchantmentFix.c'),
          'retained_equivalent_build':equivalence,
          'source_inputs':[{'path':p.relative_to(r).as_posix(),'sha256':sha(p)} for p in inputs]}
(r/'docs').mkdir(exist_ok=True)
(r/'docs/BUILD_IDENTITY_RC12_107.json').write_text(json.dumps(identity,indent=2)+'\n')
print('PASS clean build: BTWCore.dll (private submodules, exactly two EXE entry points)')
