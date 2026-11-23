"""Build reviewed alternatives over the exact 0.7.3 policy, never edit masters.

Journal redirects record the explanation, explicitly reset the index (TES3
Journal only raises indices), then record the real continuation. No target
dialogue result, reward, world teleport or arbitrary client script is executed.
"""
import argparse,hashlib,json,re,struct
from pathlib import Path
from collections import Counter
from quest_catalog import records,norm,tokens,lua,pack_sub as sub,pack_record as record
from quest_policy import rewrite as nonfailure_rewrite

def sha(data):return hashlib.sha256(data).hexdigest()
def string(value):return value.rstrip(b'\0').decode('cp1251','strict')
def identity(source):
 if source.startswith('SCPT:'):return 'SCPT',norm(source[5:])
 if source.startswith('INFO:'):
  topic,ident=source[5:].rsplit(':',1);return 'INFO',(norm(topic),ident)
 raise ValueError('bad source '+source)

def redirect_text(text,redirects):
 lines=text.splitlines(keepends=True);out=[];edits=[];i=0
 while i<len(lines):
  line=lines[i];ts=tokens(line);low=[norm(t)for t in ts];rule=None
  for n,t in enumerate(low):
   if t in ('journal','setjournalindex')and n+2<len(ts):
    try:key=(low[n+1],int(ts[n+2]))
    except ValueError:continue
    rule=redirects.get(key)
    if rule:break
  if rule:
   # A bridge supplied as a pinned full-field edit is already complete.
   tail=''.join(lines[i+1:i+3]);need=('setjournalindex',rule['targetQuest'],str(rule['targetIndex']))
   if i+2<len(lines)and tuple(norm(t)for t in tokens(lines[i+1]))==need and tuple(norm(t)for t in tokens(lines[i+2]))==('journal',rule['targetQuest'],str(rule['targetIndex'])):
    out.extend(lines[i:i+3]);i+=3;continue
   indent=re.match(r'\s*',line).group(0);ending='\r\n'if line.endswith('\r\n')else'\n'
   bridge=[f'Journal "{rule["quest"]}" {rule["index"]}',*rule.get('commands',[]),
           f'SetJournalIndex "{rule["targetQuest"]}" {rule["targetIndex"]}',
           f'Journal "{rule["targetQuest"]}" {rule["targetIndex"]}']
   out.extend(indent+t+ending for t in bridge)
   edits.append({'line':i+1,'before':line.rstrip('\r\n'),'after':bridge})
  else:out.append(line)
  i+=1
 return ''.join(out),edits

def condition_edit(ss,before,after):
 out=list(ss)
 # Pin every named filter, comparison and typed value, not a numeric stage
 # appearing in an unrelated condition or piece of prose.
 for old,new in zip(before,after,strict=True):
  if old==new:continue
  at=[i for i,(k,v)in enumerate(out)if k==b'SCVR'and string(v)==old['rule']]
  if len(at)!=1:raise ValueError(('condition not unique',old))
  i=at[0];tag,val=out[i+1]
  if tag not in(b'INTV',b'FLTV')or len(val)!=4:raise ValueError('condition value')
  current=struct.unpack('<i'if tag==b'INTV'else'<f',val)[0]
  if current!=old['value']:raise ValueError(('condition anchor',old,current))
  raw=out[i][1];out[i]=(b'SCVR',new['rule'].encode('cp1251')+b'\0'*(len(raw)-len(raw.rstrip(b'\0'))))
  out[i+1]=(tag,struct.pack('<i'if tag==b'INTV'else'<f',new['value']))
 return out

def build(root,plugins,plan_path):
 root=Path(root);plan=json.loads(Path(plan_path).read_text());rows=plan['cases']+plan.get('supplementalRules',[])
 catalog=(root/'source/native/quest_catalog.h').read_text()
 def array(name):return re.search(r'\b'+name+r'\[\]\s*=\s*\{(.*?)\};',catalog,re.S)[1]
 names=re.findall(r'"([^"\n]+)"',array('qCatalog'))
 offsets=list(map(int,array('qIndexOffsets').split(',')));indices=list(map(int,array('qEntryIndices').split(',')))
 known={q:set(indices[offsets[n]:offsets[n+1]])for n,q in enumerate(names)}
 for r in rows:
  for q,i in [(r['quest'],r['index']),(r['targetQuest'],r['targetIndex'])]:
   if i not in known.get(q,set()):raise ValueError(('unknown journal stage',q,i))
 failures=json.loads((root/'source/quests/nonfailure_policy.json').read_text())['failures'];fail={}
 for r in failures:fail.setdefault(r['quest'],{})[r['index']]=True
 redirects={(r['quest'],r['index']):r for r in rows if r['action']=='redirect'}
 for key,r in redirects.items():
  if r['targetIndex']in fail.get(r['targetQuest'],{}):raise ValueError(('protected target',key))
  if(r['targetQuest'],r['targetIndex'])in redirects:raise ValueError(('redirect cycle/chain',key))
 source_edits={};edit_dedup=set()
 for r in rows:
  for edit in r.get('sourceEdits',[]):
   # The generic bridge performs these exact pure journal writes.
   if edit.get('genericBridgeOnly'):continue
   signature=json.dumps(edit,sort_keys=True,ensure_ascii=False)
   actual=(edit['source'],edit.get('field'),json.dumps(edit['before'],sort_keys=True),json.dumps(edit['after'],sort_keys=True))
   if actual in edit_dedup:continue
   edit_dedup.add(actual);source_edits.setdefault(identity(edit['source']),[]).append(edit)
 for edit in plan.get('extraSourceEdits',[]):
  actual=(edit['source'],edit.get('field'),json.dumps(edit['before'],sort_keys=True),json.dumps(edit['after'],sort_keys=True))
  if actual not in edit_dedup:edit_dedup.add(actual);source_edits.setdefault(identity(edit['source']),[]).append(edit)
 notes={(r['quest'],r['index']):r for r in rows};target_text={}
 for r in plan.get('targetTextOverrides',[]):target_text[r['quest'],r['index']]=r['text']
 for r in rows:
  if r.get('targetText'):
   key=(r['targetQuest'],r['targetIndex']);old=target_text.get(key)
   if old and old!=r['targetText']:raise ValueError(('conflicting target text',key))
   target_text[key]=r['targetText']
 needed_topics={q for q,i in notes}|{q for q,i in target_text};scripts={};infos={};dials={};source_hashes=[]
 inputs=[Path(p)for p in plugins]+[root/'client'/n for n in ['BTWQuestSimple.esp','BTWQuestAdventures.esp','BTWQuestControl.esp','BTWQuestPolicy.esp']]
 for path in inputs:
  source_hashes.append({'file':path.name,'sha256':sha(path.read_bytes()),'size':path.stat().st_size});topic=None
  for tag,flags,ss,off in records(path):
   d=dict(ss);dead=flags&0x20 or b'DELE'in d
   if tag==b'DIAL':
    topic=norm(string(d[b'NAME']));dials[topic]=(tag,flags,ss)
   elif tag==b'SCPT':
    key=norm(string(d[b'SCHD'][:32]));scripts[key]=(tag,flags,ss)
   elif tag==b'INFO'and topic:
    key=(topic,string(d[b'INAM']));raw=string(d.get(b'BNAM',b''))
    if topic in needed_topics or('INFO',key)in source_edits or any(q in norm(raw)for q,i in redirects):infos[key]=(tag,flags,ss)
 def pack(e,ss=None):
  tag,flags,old=e;payload=b''.join(sub(k,v)for k,v in(ss if ss is not None else old));return struct.pack('<4sIII',tag,len(payload),0,flags)+payload
 patches=[];used=set();seen_notes=set();seen_targets=set()
 def transform(kind,key,e):
  ss=list(e[2]);field=b'SCTX'if kind=='SCPT'else b'BNAM';source_key=(kind,key)
  for edit in source_edits.get(source_key,[]):
   edit_field=edit.get('field','SCTX'if kind=='SCPT'else'BNAM');edit_field={'source':'SCTX','script':'BNAM','text':'NAME'}.get(edit_field,edit_field)
   if edit_field=='conditions':ss=condition_edit(ss,edit['before'],edit['after']);used.add(id(edit));continue
   tag=edit_field.encode('ascii');found=[i for i,(t,v)in enumerate(ss)if t==tag]
   if len(found)!=1:raise ValueError(('edit field',source_key,edit_field))
   i=found[0];old=string(ss[i][1]);before,after=edit['before'],edit['after']
   if before not in old and tag in(b'SCTX',b'BNAM'):
    before=nonfailure_rewrite(before,fail)[0];after=nonfailure_rewrite(after,fail)[0]
   if old.count(before)!=1:raise ValueError(('source changed/nonunique',source_key,edit_field,before[:160],old[:160]))
   new=old.replace(before,after,1);nul=len(ss[i][1])-len(ss[i][1].rstrip(b'\0'));ss[i]=(tag,new.encode('cp1251')+b'\0'*nul);used.add(id(edit))
  raw=string(dict(ss).get(field,b''));new=nonfailure_rewrite(raw,fail)[0];new,bridges=redirect_text(new,redirects)
  if new!=raw:
   positions=[i for i,(t,v)in enumerate(ss)if t==field]
   if positions:
    i=positions[0];nul=len(ss[i][1])-len(ss[i][1].rstrip(b'\0'));ss[i]=(field,new.encode('cp1251')+b'\0'*nul)
  if kind=='INFO':
   d=dict(ss);stage=struct.unpack_from('<i',d[b'DATA'],4)[0];qkey=(key[0],stage)
   row=notes.get(qkey)
   # Never override the title INFO which may share an index with a stage.
   if row and b'QSTN'not in d:
    original=string(d.get(b'NAME',b''));expected=row['text']
    if original!=expected:raise ValueError(('journal text changed',qkey,original,expected))
    ss=[(k,v)for k,v in ss if k not in(b'NAME',b'QSTF',b'QSTR')]
    ss.append((b'NAME',row['explanation'].encode('cp1251')+b'\0'))
    # The source note carries the destination status as well. Journal::addEntry
    # returns early for an already heard destination and would otherwise leave
    # a completed quest reopened by the source's QSTR during retry/replay.
    finished=row['finished']
    ss.append((b'QSTF'if finished else b'QSTR',b'\x01'));seen_notes.add(qkey)
   if qkey in target_text and b'QSTN'not in d:
    ss=[(k,v)for k,v in ss if k!=b'NAME'];ss.append((b'NAME',target_text[qkey].encode('cp1251')+b'\0'));seen_targets.add(qkey)
  if kind=='SCPT'and ss!=e[2]:
   declarations=lambda t:re.findall(r'^\s*(short|long|float)\s+([^\s;]+)',t,re.I|re.M)
   if declarations(string(dict(e[2])[b'SCTX']))!=declarations(string(dict(ss)[b'SCTX'])):raise ValueError(('locals changed',key))
   length=len(dict(ss)[b'SCTX']);ss=[(k,b''if k==b'SCDT'else v[:44]+struct.pack('<II',0,len(dict(ss).get(b'SCVR',b'')))+v[52:]if k==b'SCHD'else v)for k,v in ss]
  if ss!=e[2]:patches.append({'source':kind+':'+(key if isinstance(key,str)else':'.join(key)),'beforeSHA256':sha(b''.join(sub(k,v)for k,v in e[2])),'afterSHA256':sha(b''.join(sub(k,v)for k,v in ss)),'bridges':bridges})
  return ss
 output=[];grouped={}
 for key,e in sorted(scripts.items()):
  ss=transform('SCPT',key,e)
  if ss!=e[2]:output.append(pack(e,ss))
 for key,e in sorted(infos.items()):
  ss=transform('INFO',key,e)
  if ss!=e[2]:grouped.setdefault(key[0],[]).append(pack(e,ss))
 for topic,entries in sorted(grouped.items()):output.append(pack(dials[topic]));output+=entries
 if seen_notes!=set(notes):raise ValueError(('unmatched journal notes',set(notes)-seen_notes))
 if seen_targets!=set(target_text):raise ValueError(('unmatched neutral targets',set(target_text)-seen_targets))
 all_edits=[e for edits in source_edits.values()for e in edits]
 if len(used)!=len(all_edits):raise ValueError(('unused source edits',len(used),len(all_edits)))
 header=sub(b'HEDR',struct.pack('<fI32s256sI',1.3,0,b'BTW',b'Reviewed personal quest alternatives and explicit continuations.',len(output)))
 for p in inputs:header+=sub(b'MAST',p.name.encode('cp1251')+b'\0')+sub(b'DATA',struct.pack('<Q',p.stat().st_size))
 path=root/'client/BTWQuestAlternatives.esp';path.write_bytes(record(b'TES3',header)+b''.join(output))
 profile={'version':703,'redirects':{q+':'+str(i):{'quest':r['targetQuest'],'index':r['targetIndex']}for(q,i),r in redirects.items()},'cases':len(plan['cases'])}
 (root/'server/scripts/custom/btwQuestAlternativesProfile.lua').write_text('return '+lua(profile)+'\n')
 report={'version':'0.7.3-test','sources':source_hashes,'cases':len(plan['cases']),'quests':len({r['quest']for r in plan['cases']}),'supplementalCases':len(plan.get('supplementalRules',[])),'actions':dict(Counter(r['action']for r in plan['cases'])),'redirects':len(redirects),'sourceEdits':len(all_edits),'patches':patches,'espSHA256':sha(path.read_bytes())}
 (root/'validation/quest_alternatives_audit.json').write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n');return report

if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--root',required=True,type=Path);p.add_argument('--rules',required=True,type=Path);p.add_argument('plugins',nargs='+');a=p.parse_args();r=build(a.root,a.plugins,a.rules);print(json.dumps({k:v for k,v in r.items()if k not in('sources','patches')},ensure_ascii=False,indent=2))
