"""Package the five separate 0.7.2 test artifacts; never include original ESMs.
Run after run_test_release.py succeeded. Output directory is caller-supplied.
"""
import argparse,hashlib,json,zipfile,os
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def eligible(path):return path.is_file()and'__pycache__'not in path.parts and path.suffix not in ('.pyc','.pdb','.lib','.obj')
def main():
    p=argparse.ArgumentParser();p.add_argument('--output',type=Path,required=True);a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
    report=ROOT/'validation/test_output_072.txt'
    if not report.exists()or'PASS all requested 0.7.2 checks'not in report.read_text():raise SystemExit('Run the test release checks first.')
    data=json.loads((ROOT/'validation/quest_items_audit.json').read_text())
    hashes={'version':'0.7.2-test','client':{'BTWQuest.dll':sha(ROOT/'client/BTWQuest.dll')},
            'testCore':{'BTWCore.dll':sha(ROOT/'test_core/BTWCore.dll')},
            'host':'84ba024348c281cfcc5cb55a6c288a2f5f9befa7f124b4db5ab77fa2c631a133'}
    (ROOT/'server/data/BTWQuest_072_hashes.json').write_text(json.dumps(hashes,indent=2)+'\n')
    basefiles=[ROOT/'README_RU.md',ROOT/'LICENSE.txt',ROOT/'manifest_072.json',ROOT/'SHA256SUMS.txt']
    groups={
        'Client':[x for x in (ROOT/'client').rglob('*')if eligible(x)],
        'Server':[x for x in (ROOT/'server').rglob('*')if eligible(x)],
        'Database':[x for x in (ROOT/'database').rglob('*')if eligible(x)]+[ROOT/'validation/quest_items_audit.json',ROOT/'validation/item_map_catalog.json'],
        'Source':[x for x in (ROOT/'source').rglob('*')if eligible(x)]+[x for x in (ROOT/'server/scripts').rglob('*.lua')if eligible(x)]+[ROOT/'requirements-build.txt']+[x for x in (ROOT/'validation').rglob('*')if eligible(x)],
        'TestCore':[ROOT/'test_core/BTWCore.dll']}
    chosen=sorted({x for group in groups.values()for x in group}|{ROOT/'README_RU.md',ROOT/'LICENSE.txt'},key=str)
    manifest={'version':'0.7.2-test','abi':1,'items':data['knownItems'],'originalImported':65,
              'fullMastersRead':data['fullMastersRead'],'hashes':hashes,
              'validation':'Linux/WSL fixtures, Lua 5.1, pinned MWScript compiler and native PE/ABI; no live Windows/game test',
              'policy':{'zeroValueItems':1348,'personalSources':103056,'blockedFailureStages':920,'ambiguousRetained':153},
              'files':{str(x.relative_to(ROOT)):sha(x)for x in chosen}}
    (ROOT/'manifest_072.json').write_text(json.dumps(manifest,ensure_ascii=False,indent=2)+'\n')
    (ROOT/'SHA256SUMS.txt').write_text('\n'.join(sha(x)+'  '+str(x.relative_to(ROOT))for x in chosen+[ROOT/'manifest_072.json'])+'\n')
    results=[]
    for name,files in groups.items():
        dest=out/('BTWQuest_0.7.2_Test_'+name+'.zip')
        temp=dest.with_suffix('.zip.tmp')
        with zipfile.ZipFile(temp,'w',zipfile.ZIP_DEFLATED,compresslevel=7)as z:
            for x in sorted(set(files+basefiles),key=str):z.write(x,'BTWQuest_0.7.2_Test/'+str(x.relative_to(ROOT)))
        with zipfile.ZipFile(temp)as z:
            bad=z.testzip()
            if bad:raise RuntimeError(bad)
            assert not any(n.lower().endswith('.esm')for n in z.namelist())
        os.replace(temp,dest)
        results.append({'name':dest.name,'bytes':dest.stat().st_size,'sha256':sha(dest)})
    guide=out/'BTWQuest_0.7.2_TESTING_RU.md';guide.write_bytes((ROOT/'README_RU.md').read_bytes())
    results.append({'name':guide.name,'bytes':guide.stat().st_size,'sha256':sha(guide)})
    (out/'delivery_manifest.json').write_text(json.dumps(results,indent=2)+'\n')
    print(json.dumps(results,indent=2))
if __name__=='__main__':main()
