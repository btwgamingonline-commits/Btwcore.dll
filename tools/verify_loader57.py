"""Mandatory post-link gate: public EXE ABI, private modules, forbidden imports."""
from pathlib import Path
import argparse,hashlib,json,re
import pefile
from core_api import private_api
r=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser()
parser.add_argument('--reference-exe',type=Path)
args=parser.parse_args()
p=pefile.PE(str(r/'client/BTWCore.dll'))
host_path=args.reference_exe or r/'client/BTWmp-ClassicGrid.exe'
exe=pefile.PE(str(host_path))
host_sha=hashlib.sha256(host_path.read_bytes()).hexdigest()
fingerprint=(r/'source/integration/host_fingerprint.h').read_text()
expected_sha=''.join(re.findall(r'0x([0-9a-fA-F]{2})\b',fingerprint)).lower()
assert len(expected_sha)==64 and host_sha==expected_sha,'ClassicGrid EXE must match the supported fingerprint'
expected={i.name.decode() for d in exe.DIRECTORY_ENTRY_IMPORT if d.dll.lower()==b'btwcore.dll' for i in d.imports}
exports={s.name.decode() for s in p.DIRECTORY_ENTRY_EXPORT.symbols if s.name}
assert exports=={'BTWSkills_Load','BTWShop_Load'},exports
assert (('BTWSkills_Load' in expected and expected<=exports) if args.reference_exe else expected==exports),expected
assert exe.FILE_HEADER.Machine==0x8664
for rva,signature in {
    0x29ec72:'41ffd0488b4c2438', 0x87073:'ff15ff1a7000',
    0x28f4b0:'488b014883c010c3', 0x0c35e0:'488d4108c3', 0x2285a0:'8b4110c3',
    0x3956f5:'ff9080000000', 0x33fa0b:'e860000d00', 0x33490d:'e85eb10d00',
    0x2728c0:'0fb6442430488b89600b0000', 0x42260:'0fb6442430488b89e0000000',
    0x70ecb:'498b4e10488b01',
    0x33e217:'ff9080000000',
    0x33ed4a:'e8d1240600f30f11442440',
    0x333da2:'e8c968060084c0740a',
    0x33e134:'e837c5050084c0740a',
    0x39b0e2:'c6830601000001',
    0x368ce0:'8891af010000c3',
    0x45ccf0:'488bc448895818555657415441554156',
    0x45dfb5:'ff9008010000440f28e0',
    0x45e788:'ff9080000000498d5608',
    0x468c27:'e8c440ffff488b4b10',
    0x468ddc:'e80f3fffffe8daf9f5ff',
    0x3c930a:'488d1593b53f00',
    0x3c931a:'ba0a000000',
    0x7c48a4:'312e302e3000',
    0x4661ce:'e8cd5dffff',
    0x727c8:'e8a3d23900',
    0x72a9d:'f30f118eec000000',
    0x72ad9:'f30f1186f8000000',
    0x72b44:'f30f1088ec000000',
}.items():
    pattern=bytes.fromhex(signature)
    assert exe.get_data(rva,len(pattern))==pattern,hex(rva)
assert int.from_bytes(exe.get_data(0x7b7268+0x238,8),'little')==exe.OPTIONAL_HEADER.ImageBase+0x269620
for slot, target in {
    0x7bd2c0+0x80:0x33e6d0,
    0x7bd2c0+0x168:0x33e670,
    0x7bd2c0+0xf0:0x33c100,
    0x7bd2c0+0x118:0x33bdd0,
    0x7bd968+0x60:0x447e10,
    0x7b7268+0x3f0:0x26ef90,
    0x7b7268+0x400:0x26bf30,
    0x7b7268+0x430:0x26c1a0,
    0x7b7268+0x330:0x26bae0,
    0x7b7268+0x408:0x26c020,
    0x7b7268+0x5b0:0x269890,
    0x7b7268+0x550:0x25f980,
}.items():
    assert int.from_bytes(exe.get_data(slot,8),'little')==exe.OPTIONAL_HEADER.ImageBase+target,hex(slot)
allowed={'kernel32.dll','msvcrt.dll','bcrypt.dll','winmm.dll','shell32.dll','winhttp.dll'}
imports={d.dll.decode().lower():[i.name.decode() if i.name else '#'+str(i.ordinal) for i in d.imports] for d in p.DIRECTORY_ENTRY_IMPORT}
assert set(imports)<=allowed,imports.keys()
for dll,names in imports.items():
    assert not [x for x in names if x.startswith(('Interlocked','_Interlocked','__atomic_','BTW','Oblivion','BetterCombat'))],(dll,names)
private=private_api(p)
assert set(private)>exports and len(private)==133
# All constant private lookups must resolve inside the linked image.
lookups=set()
for f in (r/'source').rglob('*'):
    if not f.is_file() or 'vendor' in f.parts or 'tests' in f.parts or (r/'source/quest/source/integration') in f.parents or f.suffix not in {'.c','.h','.cpp','.inc'}:continue
    lookups.update(re.findall(r'GetProcAddress\([^\n,]+,\s*"((?:BTW|BetterCombat|Oblivion)[^"\n]+)"',f.read_text()))
unknown = lookups - private.keys()
assert not unknown, sorted(unknown)
assert not p.DIRECTORY_ENTRY_IMPORT is None and p.DIRECTORY_ENTRY_EXCEPTION
assert p.OPTIONAL_HEADER.DllCharacteristics&0x140==0x140
assert {x.relative_to(r/'client').as_posix() for x in (r/'client').rglob('*') if x.suffix.lower()=='.ini'}=={'BTWCore.ini'}
local_dlls={x.name for x in (r/'client').glob('*.dll')}
required = {'BTWCore.dll'}
assert required <= local_dlls <= required|{'MyGUIEngine.dll'}
assert {'TlsAlloc','TlsFree','TlsGetValue','TlsSetValue'} <= set(imports['kernel32.dll'])
report={'release':'RC12.107','core_sha256':hashlib.sha256((r/'client/BTWCore.dll').read_bytes()).hexdigest(),'public_exports':sorted(exports),'private_functions':len(private),'private_constant_lookups':len(lookups),
        'imports':imports,'forbidden_atomic_imports':[],'single_ini':'client/BTWCore.ini',
        'host_signature_reference_sha256':host_sha,
        'reference_only':bool(args.reference_exe),
        'scope':'Static PE loader contract; no Windows process execution.'}
(r/'docs/LOADER_CONTRACT_RC12_107.json').write_text(json.dumps(report,indent=2)+'\n')
print('PASS loader contract: 2 required EXE entry points, 133 private functions, no Interlocked/atomic imports, one INI')
