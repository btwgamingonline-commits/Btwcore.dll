from pathlib import Path
import zipfile,json,struct,hashlib,sys
root=Path(__file__).resolve().parents[1];sys.path.insert(0,str(root/'tools'))
from generate_assets import root_offset,transform
profiles=json.loads((root/'source/profiles.json').read_text());manifest=json.loads((root/'docs/assets.json').read_text());assets=root/'client/BTW_Rings'
with zipfile.ZipFile(root/'source/VisibleRings_original.zip') as z:
    # Independently prove profile SRTs against the author's original node bytes.
    for view,items in enumerate(profiles):
        folder='xbase_anim.1st' if view else 'xbase_anim';filename='xbase_anim.1st_ringsVfx.nif' if view else 'xbase_anim_ringsVfx.nif'
        b=z.read(next(n for n in z.namelist() if n.endswith('/animations/'+folder+'/'+filename)))
        for name,profile in items.items():
            label=name.encode();marker=struct.pack('<I',len(label))+label;assert b.count(marker)==1
            offset=b.index(marker)+len(marker)+10;original=struct.unpack_from('<13f',b,offset)
            expected=(*profile['t'],*[x for row in profile['r'] for x in row],profile['s'])
            assert original==expected,name
    assert manifest['original_zip_sha256']==hashlib.sha256((root/'source/VisibleRings_original.zip').read_bytes()).hexdigest()
    for entry in manifest['files']:
        source=z.read(entry['source']);path=entry['path'];out=(assets/path).read_bytes();variant=path.split('/')[-2];view,hand,size=variant.split('_')
        profile=profiles[int(view)][f'Ring {hand} Finger1 {size}'];p=root_offset(source)
        assert out==transform(source,profile)
        assert out[:p]==source[:p] and out[p+52:]==source[p+52:]
        assert hashlib.sha256(out).hexdigest()==entry['sha256']
assert len(manifest['files'])==3540
print('PASS: 30 author bone profiles; 3540 NIF variants; every byte outside root SRT retained; all source geometry/material/link data preserved.')
