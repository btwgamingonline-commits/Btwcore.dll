"""Resolve Weather OSG symbols against the actual official Win64 provider snapshot."""
from pathlib import Path
import hashlib,json,re
root=Path(__file__).resolve().parents[1]
fixture=json.loads((root/'tests/osg_exports53.json').read_text())
assert fixture['provider_sha256']=='ed3d12296862755a3ca0f71c32556e64fc00c98e62dfc5c5a988fc6001b7aa07'
exports=set(fixture['provider_exports']);assert len(exports)==7558
source='\n'.join(p.read_text() for p in (root/'source/weather').iterdir() if p.is_file() and p.suffix in {'.c','.h'})+'\n'+(root/'source/skills/forge_material55.h').read_text()+'\n'+(root/'source/bridge/osg_copyop62.h').read_text()
source+='\n'+(root/'source/skills/sf_lightning_runtime22.h').read_text()
source+='\n'+(root/'source/doorpreview/BTWDoorPreview.c').read_text()
lookups=set(re.findall(r'(?:RESOLVE|OPTIONAL|FLOCK_RESOLVE55|FORGE_RESOLVE55|FX_RESOLVE55|FL55|BIRD63|SKY_RESOLVE64)\([^,]+,"([^"]+)"',source))
lookups.update(re.findall(r'GetProcAddress\(osg,"([^"]+)"',source))
lookups={name for name in lookups if '@osg@@' in name}
missing=sorted(lookups-exports);assert not missing,missing
assert '?getInverseViewMatrix@Camera@osg@@QEBA?AVMatrixd@2@XZ' in lookups
assert '?set@Uniform@osg@@QEAA_NAEBVVec4f@2@@Z' in lookups
assert '?setScale@PositionAttitudeTransform@osg@@QEAAXAEBVVec3d@2@@Z' in lookups
report={'release':'RC12.106','result':'PASS','core_sha256':hashlib.sha256((root/'client/BTWCore.dll').read_bytes()).hexdigest(),
 'provider':fixture['provider'],'provider_sha256':fixture['provider_sha256'],'provider_export_count':len(exports),
 'source_archive':'https://github.com/TES3MP/TES3MP/releases/download/tes3mp-0.8.1/tes3mp.Win64.release.0.8.1.zip',
 'source_archive_sha256':'72d35d574689e698196855c80e27bf79a86a591c2a7d42dddd03de0c597e2bad',
 'weather_lookups':sorted(lookups),'missing':missing,
 'matrix_abi_note':'This osg162 reference exports Matrixf MatrixTransform, while the supported custom EXE imports Matrixd setMatrix at IAT0x789b78; it is not a binary replacement for that EXE. Weather lookup checks alone do not certify the user osg.dll.',
 'limits':['Reference non-MatrixTransform OSG3.6.5 Win64 symbol resolution only, not user-installed osg.dll identity.',
           'No OSG provider DLL is bundled/replaced; no native Windows process execution.']}
(root/'docs/OSG_EXPORTS_RC12_106.json').write_text(json.dumps(report,indent=2)+'\n')
print('PASS',len(lookups),'OSG symbol lookups, including the Spellforge arc, in Win64 PE provider exports')
