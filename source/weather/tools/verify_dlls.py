"""Static PE checks on built DLLs; this is not Windows runtime execution."""
from pathlib import Path
import hashlib
import json
import sys
import pefile
client=Path(sys.argv[1])
result={}
for name in ['weather']:
    path=client/(name+'.dll');data=path.read_bytes();p=pefile.PE(data=data)
    assert p.FILE_HEADER.Machine==0x8664 and p.FILE_HEADER.Characteristics&0x2000
    exports={s.name.decode() for s in p.DIRECTORY_ENTRY_EXPORT.symbols if s.name}
    assert p.OPTIONAL_HEADER.DllCharacteristics&0x40, 'ASLR required'
    assert p.OPTIONAL_HEADER.DllCharacteristics&0x100, 'DEP required'
    assert not any(s.Characteristics&0x20000000 and s.Characteristics&0x80000000 for s in p.sections)
    assert not any(s.Name.startswith(b'.debug') for s in p.sections)
    assert hasattr(p,'DIRECTORY_ENTRY_EXCEPTION'),'unwind metadata required'
    imports={d.dll.decode().lower():[(i.name or b'').decode() for i in d.imports] for d in p.DIRECTORY_ENTRY_IMPORT}
    if name=='weather':
        assert exports=={'BTWWeather_'+s for s in ['Activate','GetABI','GetBuild','GetFeatures','GetProfile','GetStatus','GetVersion','Initialize','RequestNative','Shutdown']}
        assert set(imports)=={'kernel32.dll','msvcrt.dll','bcrypt.dll'}
        forbidden={'CreateThread','GetAsyncKeyState','GetKeyboardState','Sleep','send','recv','socket','WSASend'}
        assert not forbidden.intersection(sum(imports.values(),[]))
        assert len(data)<65536 and p.OPTIONAL_HEADER.SizeOfImage<=65536
    assert '__C_specific_handler' in imports['msvcrt.dll'], 'SEH cleanup handler is required'
    result[path.name]={'sha256':hashlib.sha256(data).hexdigest(),'file_bytes':len(data),
        'image_bytes':p.OPTIONAL_HEADER.SizeOfImage,'aslr':True,'dep':True,'unwind_metadata':True,
        'writable_executable_sections':False,'debug_sections':False,'imports':imports,
        'weather_exports':sorted(s for s in exports if 'Weather' in s)}
if len(sys.argv)>2:Path(sys.argv[2]).write_text(json.dumps(result,indent=2)+'\n')
print(json.dumps(result,indent=2))
