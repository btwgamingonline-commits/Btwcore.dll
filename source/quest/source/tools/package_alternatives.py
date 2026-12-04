"""Package the tested incremental0.7.3 client/server, full sources and report."""
import argparse,hashlib,json,os,zipfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def eligible(p):return p.is_file()and'__pycache__'not in p.parts and p.suffix not in('.pyc','.pdb','.lib','.obj')
def main():
 p=argparse.ArgumentParser();p.add_argument('--output',required=True,type=Path);p.add_argument('--base',required=True,type=Path);a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 assert 'PASS all requested 0.7.3 checks'in(ROOT/'validation/test_output_073.txt').read_text()
 assert 'PASS final deltas;'in(ROOT/'validation/final_delta_073.txt').read_text()
 for n in ['mwscript_alternatives_compile_summary.json','mwscript_policy_compile_summary.json']:assert json.loads((ROOT/'validation'/n).read_text())['failed']==0
 hashes={'version':'0.7.3-test','client':{'BTWQuest.dll':sha(ROOT/'client/BTWQuest.dll')},'testCore':{'BTWCore.dll':sha(ROOT/'test_core/BTWCore.dll')},'host':'84ba024348c281cfcc5cb55a6c288a2f5f9befa7f124b4db5ab77fa2c631a133'}
 (ROOT/'server/data/BTWQuest_073_hashes.json').write_text(json.dumps(hashes,indent=2)+'\n')
 common=[ROOT/n for n in ['README_RU.md','ALTERNATIVES_153_RU.md','LICENSE.txt']]
 groups={'Client_Update':[ROOT/'client'/n for n in ['BTWQuest.dll','BTWQuestPolicy.esp','BTWQuestAlternatives.esp']]+[ROOT/'test_core/BTWCore.dll'],
 'Server_Update':[ROOT/'server/scripts/custom'/n for n in ['btwQuest.lua','btwQuestAlternatives.lua','btwQuestAlternativesProfile.lua','btwQuestPolicyProfile.lua']]+[ROOT/'server/data'/n for n in ['requiredDataFiles.BTWQuest.example.json','BTWQuest_073_hashes.json']],
 'Source':[x for x in(ROOT/'source').rglob('*')if eligible(x)]+[x for x in(ROOT/'server/scripts').rglob('*.lua')if eligible(x)]+[ROOT/'requirements-build.txt']+[x for x in(ROOT/'validation').rglob('*')if eligible(x)]}
 chosen=sorted({x for group in groups.values()for x in group}|set(common),key=str)
 manifest={'version':'0.7.3-test','requires':'complete BTWQuest0.7.2 test release; all0.7.3 client+server parts together','cases':153,'quests':93,'supplementalCases':2,'redirects':26,'blockedFailureStages':917,'hashes':hashes,'validation':'Linux native UBSan fixtures, Lua5.1 transactions, TES3MP pinned compiler, exact Windows PE/host checks; no live Windows gameplay',
 'files':{str(x.relative_to(ROOT)):sha(x)for x in chosen},'baseRuntimeHashes':{str(x.relative_to(ROOT)):sha(a.base/x.relative_to(ROOT))for x in groups['Client_Update']+groups['Server_Update']if(a.base/x.relative_to(ROOT)).is_file()}}
 m=ROOT/'manifest_073.json';m.write_text(json.dumps(manifest,ensure_ascii=False,indent=2)+'\n')
 sums=ROOT/'SHA256SUMS_073.txt';sums.write_text('\n'.join(sha(x)+'  '+str(x.relative_to(ROOT))for x in chosen+[m])+'\n')
 result=[]
 for name,files in groups.items():
  dest=out/('BTWQuest_0.7.3_'+name+'.zip');temp=dest.with_suffix('.zip.tmp')
  with zipfile.ZipFile(temp,'w',zipfile.ZIP_DEFLATED,compresslevel=7)as z:
   for f in sorted(set(files+common+[m,sums]),key=str):z.write(f,'BTWQuest_0.7.3_Test/'+str(f.relative_to(ROOT)))
  with zipfile.ZipFile(temp)as z:
   assert z.testzip()is None;assert not any(n.lower().endswith('.esm')for n in z.namelist())
  os.replace(temp,dest);result.append({'name':dest.name,'bytes':dest.stat().st_size,'sha256':sha(dest)})
 for name,src in [('BTWQuest_153_Alternatives_RU.md','ALTERNATIVES_153_RU.md'),('BTWQuest_0.7.3_Integration_RU.md','README_RU.md')]:
  dest=out/name;dest.write_bytes((ROOT/src).read_bytes());result.append({'name':dest.name,'bytes':dest.stat().st_size,'sha256':sha(dest)})
 (out/'delivery_manifest.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result,indent=2))
if __name__=='__main__':main()
