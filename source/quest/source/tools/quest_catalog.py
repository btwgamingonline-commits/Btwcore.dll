"""TES3 ESM/ESP quest/dialogue audit. Python 3.10+, standard library only.

Reads DIAL/INFO/SCPT/GLOB, related entity definitions, inventories and placements.
No meshes, textures or terrain are exported. Input plugins
are never modified. Supply ALL masters/plugins in actual load order for coverage.
"""
import argparse
from collections import Counter, defaultdict
import csv
import hashlib
import json
from pathlib import Path
import re
import struct
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from quest_dependencies import DependencyIndex

class FormatError(ValueError): pass

def records(path):
    data=Path(path).read_bytes()
    if len(data)<16 or data[:4]!=b'TES3':raise FormatError('missing TES3 file header')
    if len(data)>512*1024*1024: raise FormatError("plugin exceeds limit")
    offset=0
    while offset<len(data):
        if len(data)-offset<16: raise FormatError(f"truncated record at {offset}")
        tag,size,unknown,flags=struct.unpack_from("<4sIII",data,offset)
        end=offset+16+size
        if end>len(data): raise FormatError(f"record {tag!r} exceeds file")
        sub=[];position=offset+16
        while position<end:
            if end-position<8: raise FormatError("truncated subrecord header")
            name,n=struct.unpack_from("<4sI",data,position);position+=8
            if position+n>end: raise FormatError(f"subrecord {name!r} exceeds record")
            sub.append((name,data[position:position+n]));position+=n
        yield tag,flags,sub,offset
        offset=end

def decode(value,encoding): return value.rstrip(b"\0").decode(encoding,"strict")
def norm(value):
    # Match the engine's ASCII case conversion without translating identifiers.
    return value.translate(str.maketrans("ABCDEFGHIJKLMNOPQRSTUVWXYZ","abcdefghijklmnopqrstuvwxyz"))

TOKEN=re.compile(r'"(?:[^"\r\n]|"")*"|->|[(),]|(?:(?!->)[^\s(),"])+')
def tokens(line):
    quoted=False;end=len(line)
    for i,c in enumerate(line):
        if c=='"':quoted=not quoted
        elif c==';' and not quoted:end=i;break
    return [t[1:-1].replace('""','"') if t.startswith('"') and t.endswith('"') else t
            for t in TOKEN.findall(line[:end]) if t not in (',','(',')')]

CATEGORIES={
 'inventory':{'getitemcount','additem','removeitem','drop','equip','unequip'},
 'kill':{'getdeadcount','ondeath','onmurder','onknockout'},
 'wait':{'getsecondspassed','gamehour','day','month','year','dayspassed','getpcrest'},
 'spawn':{'placeatpc','placeatme','placeitem','placeitemcell','resurrect'},
 'world':{'enable','disable','setdelete','position','positioncell','setpos','setangle','moveworld','rotateworld'},
 'ai':{'aitravel','aiescort','aiescortcell','aifollow','aifollowcell','aiwander','startcombat','stopcombat'},
}

def analyse(text,globals_set):
    result={'quests':set(),'scripts':set(),'globals':set(),'categories':set(),'commands':Counter(),'journal_writes':[]}
    locals_set=set()
    for line in text.splitlines():
        ts=tokens(line);low=[norm(x) for x in ts]
        if low and low[0] in ('short','long','float') and len(low)>1:locals_set.add(low[1])
        for i,t in enumerate(low):
            if t in ('journal','getjournalindex','setjournalindex') and i+1<len(ts):
                result['quests'].add(norm(ts[i+1]))
                if t!='getjournalindex' and i+2<len(ts):
                    try: index=int(ts[i+2])
                    except ValueError: index=None
                    result['journal_writes'].append({'quest':norm(ts[i+1]),'index':index,'command':t})
            if t in ('startscript','stopscript') and i+1<len(ts):result['scripts'].add(norm(ts[i+1]))
            if t in globals_set:result['globals'].add(t)
            for category,commands in CATEGORIES.items():
                if t in commands:result['categories'].add(category);result['commands'][t]+=1
        if any('.' in t and not re.fullmatch(r'[-+]?\d*\.\d+',t) for t in low):
            result['categories'].add('member_variables')
    # Persistent NPC/global script locals cannot generally be separated per
    # player by changing journal/topic packets. Report instead of rewriting.
    if locals_set:result['categories'].add('script_locals')
    return result

def pack_sub(name,value):return name+struct.pack('<I',len(value))+value
def pack_record(name,subs):return name+struct.pack('<III',len(subs),0,0)+subs
def closed_chain(entries):
    infos={i['id']:i for i in entries};heads=[i for i in entries if not i['previous']]
    if len(heads)!=1:return False
    seen=set();at=heads[0];previous=''
    while at:
        if at['id']in seen or at['previous']!=previous:return False
        seen.add(at['id']);previous=at['id'];nxt=at['next'];at=infos.get(nxt)if nxt else None
        if nxt and at is None:return False
    return len(seen)==len(infos)
def control_plugin(path):
    desc=b'BTW Quest personal journal delivery protocol. No quest records replaced.'
    names=(b'btw_q_nonce',b'btw_q_ack',b'btw_q_ready',b'btw_q_key0',b'btw_q_key1',b'btw_q_key2',b'btw_q_key3',b'btw_q_topics_nonce',b'btw_q_topics_cursor')
    hedr=struct.pack('<fI32s256sI',1.3,0,b'BTW',desc,len(names))
    data=pack_record(b'TES3',pack_sub(b'HEDR',hedr))
    for name in names:
        data+=pack_record(b'GLOB',pack_sub(b'NAME',name+b'\0')+pack_sub(b'FNAM',b'l')+pack_sub(b'FLTV',struct.pack('<f',0)))
    Path(path).write_bytes(data)

def lua(value):
    if value is None:return 'nil'
    if isinstance(value,bool):return 'true' if value else 'false'
    if isinstance(value,(int,float)):return repr(value)
    if isinstance(value,str):
        table={'\\':'\\\\','"':'\\"','\n':'\\n','\r':'\\r','\t':'\\t'}
        return '"'+''.join(table.get(c,('\\%03d'%ord(c))if ord(c)<32 or ord(c)==127 else c)for c in value)+'"'
    if isinstance(value,list):return '{'+','.join(lua(v) for v in value)+'}'
    if isinstance(value,dict):return '{'+','.join('['+lua(str(k))+']='+lua(v) for k,v in value.items())+'}'
    raise TypeError(type(value))

def build(paths,out,encoding='cp1251'):
    out=Path(out);(out/'audit').mkdir(parents=True,exist_ok=True)
    for directory in ('server/scripts/custom','source/content','source/native'):(out/directory).mkdir(parents=True,exist_ok=True)
    progress=out/'.btwquest_catalog_in_progress';progress.write_text('Generating profile and audit; do not build until complete.\n')
    dialogs={};scripts={};actors={};globals_set=set();sources=[];missing=[];totals=Counter();info_count=0
    seen_files=set()
    deps=DependencyIndex(decode,norm,tokens,encoding,scoped_references=True)
    for path in map(Path,paths):
        previous=None;counts=Counter();masters=[]
        for tag,flags,subs,offset in records(path):
            deps.consume(tag,flags,subs,offset,path.name)
            counts[tag.decode('ascii')]+=1;d=dict(subs)
            deleted=b'DELE' in d or bool(flags&0x20)
            if tag==b'TES3':masters=[decode(v,encoding) for k,v in subs if k==b'MAST']
            elif tag==b'DIAL':
                name=decode(d.get(b'NAME',b''),encoding);key=norm(name)
                typ=d.get(b'DATA',b'\0')[0]
                if key not in dialogs:dialogs[key]={'id':name,'type':typ,'infos':{}}
                dialogs[key].update(id=name,type=typ,deleted=deleted)
                previous=key
            elif tag==b'INFO':
                info_count+=1
                if previous is None:raise FormatError('INFO without preceding DIAL')
                ident=decode(d.get(b'INAM',b''),encoding)
                info={'id':ident,'previous':decode(d.get(b'PNAM',b''),encoding),'next':decode(d.get(b'NNAM',b''),encoding),
                      'deleted':deleted,'plugin':path.name,'offset':offset,'text':decode(d.get(b'NAME',b''),encoding),
                      'script':decode(d.get(b'BNAM',b''),encoding),'actor':decode(d.get(b'ONAM',b''),encoding),
                      'index':struct.unpack_from('<i',d[b'DATA'],4)[0] if b'DATA'in d and len(d[b'DATA'])==12 else None,
                      'quest_name':b'QSTN'in d,'finished':b'QSTF'in d,'restart':b'QSTR'in d,'conditions':[]}
                info['filters']={k.decode('ascii'):decode(d[k],encoding)for k in (b'ONAM',b'RNAM',b'CNAM',b'FNAM',b'ANAM',b'DNAM')if k in d}
                if b'DATA'in d:
                    if len(d[b'DATA'])!=12:raise FormatError('bad INFO DATA size')
                    fields=struct.unpack('<ii4b',d[b'DATA'])
                    info['data']=dict(zip(('unknown','disposition_or_index','npc_rank','gender','pc_rank','padding'),fields))
                for k,v in subs:
                    if k==b'SCVR':
                        rule=decode(v,encoding)
                        if len(rule)<5:raise FormatError('short INFO condition')
                        info['conditions'].append({'rule':rule,'type':rule[1],'name':norm(rule[5:]),'comparison':rule[4]})
                    elif k in (b'INTV',b'FLTV') and info['conditions']:
                        if len(v)!=4:raise FormatError('bad INFO numeric condition')
                        info['conditions'][-1]['value']=struct.unpack('<i' if k==b'INTV' else '<f',v)[0]
                dialogs[previous]['infos'][ident]=info
            elif tag==b'SCPT':
                header=d.get(b'SCHD',b'')
                if len(header)!=52:raise FormatError('bad SCPT SCHD')
                name=decode(header[:32],encoding);key=norm(name)
                if deleted:scripts.pop(key,None)
                else:scripts[key]={'id':name,'source':decode(d.get(b'SCTX',b''),encoding),'plugin':path.name}
            elif tag==b'GLOB':globals_set.add(norm(decode(d.get(b'NAME',b''),encoding)))
            elif tag in (b'NPC_',b'CREA') and b'NAME'in d and b'SCRI'in d:
                actors[norm(decode(d[b'NAME'],encoding))]=norm(decode(d[b'SCRI'],encoding))
        for master in masters:
            if norm(master) not in seen_files:missing.append({'plugin':path.name,'master':master})
        seen_files.add(norm(path.name));totals.update(counts)
        sources.append({'file':path.name,'sha256':hashlib.sha256(path.read_bytes()).hexdigest(),'masters':masters,'records':dict(counts)})
    facts={k:analyse(s['source'],globals_set) for k,s in scripts.items()}
    # Propagate explicitly started scripts to a fixed point. Cycles are bounded
    # by finite set unions; source order never decides dependency coverage.
    for _ in range(len(scripts)+1):
        changed=False
        for key,fact in facts.items():
            for target in list(fact['scripts']):
                other=facts.get(target)
                if other:
                    for field in ('quests','scripts','globals','categories'):
                        old=len(fact[field]);fact[field]|=other[field];changed|=old!=len(fact[field])
        if not changed:break
    affected=defaultdict(list);writers=set()
    for key,fact in facts.items():
        writers.update(w['quest']for w in fact['journal_writes'])
        for q in fact['quests']:affected[q].append(('SCPT:'+scripts[key]['id'],fact))
    topic_texts=[];export_scripts={k for k,fact in facts.items()if fact['quests']}
    for key,dialog in dialogs.items():
        if dialog.get('deleted'):continue
        for info in dialog['infos'].values():
            if info['deleted']:continue
            fact=analyse(info['script'],globals_set)
            writers.update(w['quest']for w in fact['journal_writes'])
            for cond in info['conditions']:
                if cond['type']=='4':fact['quests'].add(cond['name'])
                if cond['type']=='5':fact['categories'].add('inventory')
                if cond['type']=='6':fact['categories'].add('kill')
                if cond['type'] in ('3','C'):fact['categories'].add('member_variables')
                if cond['type']=='2':fact['globals'].add(cond['name'])
            actor_script=facts.get(actors.get(norm(info['actor'])))
            related=[actor_script] if actor_script else []
            related += [facts[x] for x in fact['scripts'] if x in facts]
            for other in related:
                for field in ('quests','globals','categories'):fact[field]|=other[field]
            if fact['quests']:
                actor_key=actors.get(norm(info['actor']))
                if actor_key in scripts:export_scripts.add(actor_key)
                export_scripts.update(k for k in fact['scripts']if k in scripts)
            for q in fact['quests']:affected[q].append(('INFO:'+dialog['id']+':'+info['id'],fact))
        if dialog['type']in (0,1,2,3):topic_texts.append(dialog)
    quests=[];runtime=[];counts=Counter()
    for key,dialog in sorted(dialogs.items()):
        if dialog['type']!=4 or dialog.get('deleted'):continue
        entries=[i for i in dialog['infos'].values() if not i['deleted']]
        cats=set();glob=set();evidence=[]
        for origin,fact in affected[key]:cats|=fact['categories'];glob|=fact['globals'];evidence.append(origin)
        title=next((i['text'] for i in entries if i['quest_name']),dialog['id'])
        status='needs_world_rules' if cats&{'world','spawn','ai','member_variables','script_locals'} else 'personal_state_with_shared_checks'
        if not evidence:status='dependencies_not_in_supplied_plugins'
        counts[status]+=1
        q={'id':dialog['id'],'key':key,'title':title,'status':status,'categories':sorted(cats),'globals':sorted(glob),
           'evidence':sorted(set(evidence)),'indices':sorted({i['index'] for i in entries if i['index']is not None}),
           'entries':entries}
        q['closed_info_chain']=closed_chain(entries)
        q['reliable_transport_managed']=q['closed_info_chain']and key in writers and any(not i['quest_name']and i['text'] for i in entries)
        strategies=[]
        if not evidence:strategies.append('load_masters_and_reaudit')
        if cats&{'world','spawn','ai','member_variables','script_locals'}:strategies.append('private_story_instance_or_reviewed_shared_event')
        if 'inventory'in cats:strategies.append('keep_server_inventory_authority')
        if 'kill'in cats:strategies.append('shared_world_death_fact')
        if 'wait'in cats:strategies.append('retain_shared_clock_review_script_local_timer')
        q['recommended_strategies']=strategies or ['local_dialogue_and_personal_metadata']
        quests.append(q);runtime.append({'id':key,'indices':q['indices'],'managed':q['reliable_transport_managed']})
    topic_ids=sorted((d['id']for d in dialogs.values()if d['type']==0 and not d.get('deleted')),key=norm)
    topic_profile={'version':1,'topics':topic_ids}
    topic_profile['digest']=hashlib.sha256(('\n'.join(topic_ids)+'\n').encode('utf-8')).hexdigest()
    (out/'server/scripts/custom/btwQuestTopicsProfile.lua').write_text('return '+lua(topic_profile)+'\n',encoding='utf-8')
    (out/'source/content/topics.json').write_text(json.dumps(topic_profile,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    (out/'source/native/topics_catalog.h').write_text('/* Generated native topic count; profile pins the list. */\n#define Q_TOPIC_COUNT %du\n'%len(topic_ids),encoding='utf-8')
    profile={'version':2,'sources':sources,'quests':runtime}
    profile['digest']=hashlib.sha256(json.dumps(profile,ensure_ascii=False,sort_keys=True,separators=(',',':')).encode()).hexdigest()
    profile['token']=int(profile['digest'][:6],16)%15999999+1
    audit={'sources':sources,'missing_masters':missing,'counts':dict(totals),'dialog_types':dict(Counter(d['type']for d in dialogs.values()if not d.get('deleted'))),
           'quests':len(quests),'topics':sum(d['type']==0 for d in dialogs.values()if not d.get('deleted')),
           'reliable_transport_managed_quests':sum(q['reliable_transport_managed']for q in quests),
           'coverage':dict(counts),'claim':'Static dependency audit; not proof of playability or runtime branch completion.',
           'encoding':encoding,'profile_digest':profile['digest']}
    related_scripts={k:v for k,v in scripts.items() if k in export_scripts}
    for name,obj in [('summary.json',audit),('quests.json',quests),('dialogues.json',topic_texts),('scripts.json',related_scripts)]:
        (out/'audit'/name).write_text(json.dumps(obj,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    deps.export(out,dialogs,scripts,quests,globals_set,audit)
    for name,obj in [('summary.json',audit),('quests.json',quests)]:
        (out/'audit'/name).write_text(json.dumps(obj,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    with (out/'audit/quest_coverage.csv').open('w',encoding='utf-8-sig',newline='')as f:
        writer=csv.writer(f);writer.writerow(['quest_id','title','status','dependencies','strategies','reliable_transport_managed','evidence_count'])
        for q in quests:writer.writerow([q['id'],q['title'],q['status'],','.join(q['categories']),','.join(q['recommended_strategies']),q['reliable_transport_managed'],len(q['evidence'])])
    server=out/'server/scripts/custom';server.mkdir(parents=True,exist_ok=True)
    (server/'btwQuestProfile.lua').write_text('return '+lua(profile)+'\n',encoding='utf-8')
    native=out/'source/native';native.mkdir(parents=True,exist_ok=True)
    header=['/* Generated by quest_catalog.py; identifiers only. */','#define Q_PROFILE_DIGEST "'+profile['digest']+'"',
            '#define Q_PROFILE_TOKEN '+str(profile['token'])+'u',
            '#define Q_CATALOG_COUNT '+str(len(runtime))+'u','static const char *qCatalog[] = {']
    header += [json.dumps(q['id'],ensure_ascii=True)+',' for q in runtime]
    header.append('};')
    header.append('static const unsigned char qManaged[] = {'+','.join('1'if q['managed']else'0'for q in runtime)+'};')
    offsets=[0];indices=[]
    for q in runtime:indices.extend(q['indices']);offsets.append(len(indices))
    header.append('static const unsigned qIndexOffsets[] = {'+','.join(map(str,offsets))+'};')
    header.append('static const int qEntryIndices[] = {'+','.join(map(str,indices))+'};')
    (native/'quest_catalog.h').write_text('\n'.join(header)+'\n')
    client=out/'client';client.mkdir(exist_ok=True);control_plugin(client/'BTWQuestControl.esp')
    progress.unlink()
    return audit

def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('plugins',nargs='+',type=Path)
    parser.add_argument('--out',required=True,type=Path);parser.add_argument('--encoding',default='cp1251')
    args=parser.parse_args();print(json.dumps(build(args.plugins,args.out,args.encoding),ensure_ascii=False,indent=2))
if __name__=='__main__':main()
