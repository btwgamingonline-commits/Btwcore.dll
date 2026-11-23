"""Replace only the five BTWQuest requirements and preserve other mods."""
import argparse,json,shutil,zlib
from pathlib import Path
from datetime import datetime,timezone
OLD={n.casefold()for n in ['BTWQuestSimple.esp','BTWQuestAdventures.esp','BTWQuestControl.esp','BTWQuestPolicy.esp','BTWQuestAlternatives.esp','BTWQuest.esp']}
def update(path,patch):
    rows=json.loads(path.read_text(encoding='utf-8-sig'))
    if not isinstance(rows,list)or any(not isinstance(r,dict)or len(r)!=1 for r in rows):
        raise ValueError('Expected TES3MP list of single-file objects; file left unchanged')
    new=[row for row in rows if next(iter(row)).casefold()not in OLD]
    new.append({'BTWQuest.esp':['0x%08X'%zlib.crc32(patch.read_bytes())]})
    backup=path.with_name(path.name+'.before-BTWQuest074-'+datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%S%fZ'))
    shutil.copy2(path,backup);tmp=path.with_name(path.name+'.btwquest074.tmp')
    tmp.write_text(json.dumps(new,ensure_ascii=False,indent=2)+'\n',encoding='utf-8');tmp.replace(path)
    return backup
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('file',type=Path);a=p.parse_args()
    patch=Path(__file__).resolve().parents[2]/'client/BTWQuest.esp'
    print('Backup:',update(a.file,patch))
