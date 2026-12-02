"""Mandatory post-link gate: public EXE ABI, private modules, forbidden imports."""
from pathlib import Path
import hashlib,json,re
import pefile
from core_api import private_api
r=Path(__file__).resolve().parents[1]
p=pefile.PE(str(r/'client/BTWCore.dll'))
exe=pefile.PE(str(r/'client/BTWmp-ClassicGrid.exe'))
expected={i.name.decode() for d in exe.DIRECTORY_ENTRY_IMPORT if d.dll.lower()==b'btwcore.dll' for i in d.imports}
exports={s.name.decode() for s in p.DIRECTORY_ENTRY_EXPORT.symbols if s.name}
assert expected==exports=={'BTWSkills_Load','BTWShop_Load'},exports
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
assert not lookups-private.keys()-{"BTWEnchantmentFix_Initialize","BTWDoorPreview_Initialize"},sorted(lookups-private.keys()-{"BTWEnchantmentFix_Initialize","BTWDoorPreview_Initialize"})
assert not p.DIRECTORY_ENTRY_IMPORT is None and p.DIRECTORY_ENTRY_EXCEPTION
assert p.OPTIONAL_HEADER.DllCharacteristics&0x140==0x140
assert {x.relative_to(r/'client').as_posix() for x in (r/'client').rglob('*') if x.suffix.lower()=='.ini'}=={'BTWCore.ini'}
local_dlls={x.name for x in (r/'client').glob('*.dll')}
assert 'BTWCore.dll' in local_dlls and local_dlls <= {'BTWCore.dll','MyGUIEngine.dll','BTWEnchantmentFix.dll','BTWDoorPreview.dll'}
addon=pefile.PE(str(r/'client/BTWEnchantmentFix.dll'))
assert addon.FILE_HEADER.Machine==0x8664 and addon.DIRECTORY_ENTRY_EXCEPTION
assert {fn.name for fn in addon.DIRECTORY_ENTRY_EXPORT.symbols}=={b'BTWEnchantmentFix_Initialize'}
addon_imports={d.dll.decode().lower():{i.name for i in d.imports} for d in addon.DIRECTORY_ENTRY_IMPORT}
assert addon_imports['btwcore.dll']=={b'BTWSkills_Load'},addon_imports
assert set(addon_imports)<={'btwcore.dll','kernel32.dll','msvcrt.dll'},addon_imports

door=pefile.PE(str(r/'client/BTWDoorPreview.dll'))
assert door.FILE_HEADER.Machine==0x8664 and door.DIRECTORY_ENTRY_EXCEPTION
assert {fn.name for fn in door.DIRECTORY_ENTRY_EXPORT.symbols}=={b'BTWDoorPreview_Initialize'}
door_imports={d.dll.decode().lower():{i.name for i in d.imports} for d in door.DIRECTORY_ENTRY_IMPORT}
assert door_imports['btwcore.dll']=={b'BTWSkills_Load'},door_imports
assert set(door_imports)<={'btwcore.dll','kernel32.dll','msvcrt.dll'},door_imports

report={'release':'RC12.80','core_sha256':hashlib.sha256((r/'client/BTWCore.dll').read_bytes()).hexdigest(),'public_exports':sorted(exports),'private_functions':len(private),'private_constant_lookups':len(lookups),
        'imports':imports,'forbidden_atomic_imports':[],'single_ini':'client/BTWCore.ini',
        'scope':'Static PE loader contract; availability of imported OS exports is also checked separately by the loader smoke test.'}
(r/'docs/LOADER_CONTRACT_RC12_80.json').write_text(json.dumps(report,indent=2)+'\n')
print('PASS loader contract: 2 required EXE entry points, 133 private functions, no Interlocked/atomic imports, one INI')
