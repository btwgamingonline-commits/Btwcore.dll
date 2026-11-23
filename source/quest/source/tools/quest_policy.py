"""Build an additive TES3 policy ESP and bounded-cache server source index.
Only stdlib. Original masters are never edited; provide effective load order.
"""
import argparse,hashlib,json,re,struct,math
from pathlib import Path
from quest_catalog import records,norm,tokens,lua,pack_sub as sub,pack_record as record
VALUE={b'WEAP':(b'WPDT',4,4,32),b'ARMO':(b'AODT',8,4,24),b'CLOT':(b'CTDT',8,2,12),b'BOOK':(b'BKDT',4,4,20),b'MISC':(b'MCDT',4,4,12),b'INGR':(b'IRDT',4,4,56),b'ALCH':(b'ALDT',4,4,12),b'LIGH':(b'LHDT',4,4,24),b'LOCK':(b'LKDT',4,4,16),b'PROB':(b'PBDT',4,4,16),b'REPA':(b'RIDT',4,4,16),b'APPA':(b'AADT',12,4,16)}
def zero_value(tag,subs):
 field,at,width,size=VALUE[tag];out=[];found=0
 for k,v in subs:
  if k==field:
   if len(v)!=size:raise ValueError((tag,len(v)))
   found+=1;v=v[:at]+bytes(width)+v[at+width:]
   if tag==b'ALCH':v=v[:8]+bytes(4) # disable computed price
  out.append((k,v))
 if found!=1:raise ValueError(('value field',tag))
 return out

def rewrite(text,failures):
 lines=text.splitlines(keepends=True);edits=[]
 for at,line in enumerate(lines):
  ts=tokens(line);low=[norm(t)for t in ts];skip=False
  for i,t in enumerate(low):
   if t=='pcexpell':skip=True;break
   if t in ('journal','setjournalindex')and i+2<len(ts):
    try:stage=int(ts[i+2])
    except ValueError:continue
    if stage in failures.get(norm(ts[i+1]),{}):skip=True;break
  if skip:
   edits.append({'line':at+1,'before':line.rstrip('\r\n')})
   tail='\r\n'if line.endswith('\r\n')else'\n'if line.endswith('\n')else''
   lines[at]='; BTWQuest: failure/expulsion disabled'+tail
 return ''.join(lines),edits

def cell_item_metadata(subs,plugin,masters,ids):
 split=next((i for i,(k,v)in enumerate(subs)if k in(b'FRMR',b'MVRF')),len(subs));header=dict(subs[:split])
 if b'DATA'not in header or len(header[b'DATA'])!=12:return []
 bits,x,y=struct.unpack('<Iii',header[b'DATA']);cell='interior:'+norm(header.get(b'NAME',b'').rstrip(b'\0').decode('cp1251'))if bits&1 else f'exterior:{x},{y}'
 out=[];block=[]
 def finish(block):
  if not block or block[0][0]!=b'FRMR':return
  d=dict(block);raw=struct.unpack('<I',block[0][1])[0];slot=raw>>24
  origin=masters[slot-1]if 0<slot<=len(masters)else plugin;index=raw&0xffffff if 0<slot<=len(masters)else raw
  ident=norm(d.get(b'NAME',b'').rstrip(b'\0').decode('cp1251'))
  if ident not in ids:return
  charge=struct.unpack('<i',d[b'INTV'])[0]if b'INTV'in d else -1
  enchant=struct.unpack('<f',d[b'XCHG'])[0]if b'XCHG'in d else -1
  if not math.isfinite(enchant):raise ValueError('nonfinite enchantment charge')
  soul=d.get(b'XSOL',b'').rstrip(b'\0').decode('cp1251')
  out.append(((cell,norm(origin)+':'+str(index)),{'charge':charge,'enchantmentCharge':enchant,'soul':soul}))
 for k,v in subs[split:]:
  if k in(b'FRMR',b'MVRF'):finish(block);block=[(k,v)]
  else:block.append((k,v))
 finish(block);return out

def build(plugins,root,plan):
 root=Path(root);plan=json.loads(Path(plan).read_text());fail={}
 for r in plan['failures']:fail.setdefault(r['quest'],{})[r['index']]=True
 cat=(root/'source/native/quest_catalog.h').read_text().split('qCatalog[] = {',1)[1].split('};',1)[0];lookup={q:i+1 for i,q in enumerate(re.findall(r'"([^"\n]*)"',cat))}
 pairs=sorted((lookup[q],i)for q,stages in fail.items()for i in stages)
 h=['#ifndef BTW_FAILURE_CATALOG','#define BTW_FAILURE_CATALOG',f'#define QF_COUNT {len(pairs)}u','typedef struct{unsigned quest;int index;}QFailure;','static const QFailure qFailures[QF_COUNT]={']+['{%du,%d},'%p for p in pairs]+['};','static int qfFailure(unsigned q,int i){unsigned l=0,r=QF_COUNT;while(l<r){unsigned m=l+(r-l)/2;QFailure f=qFailures[m];if(f.quest<q||(f.quest==q&&f.index<i))l=m+1;else r=m;}return l<QF_COUNT&&qFailures[l].quest==q&&qFailures[l].index==i;}','#endif']
 dbp=root/'database/quests_items.expanded.json';db=json.loads(dbp.read_text());ids={norm(i['refId'])for i in db['items']};items={};scripts={};infos={};dials={};sources=[];metadata={}
 h.insert(2,f"#define QF_ITEM_COUNT {len(db['items'])}u");(root/'source/native/failure_catalog.h').write_text('\n'.join(h)+'\n')
 for path in map(Path,plugins):
  sources.append({'file':path.name,'sha256':hashlib.sha256(path.read_bytes()).hexdigest(),'size':path.stat().st_size});topic=None;masters=[]
  for tag,flags,subs,offset in records(path):
   d=dict(subs);dead=b'DELE'in d or bool(flags&0x20);entry=(tag,flags,subs)
   if tag==b'TES3':masters=[v.rstrip(b'\0').decode('cp1251')for k,v in subs if k==b'MAST']
   elif tag==b'CELL':metadata.update(cell_item_metadata(subs,path.name,masters,ids))
   if tag in VALUE and b'NAME'in d:
    key=norm(d[b'NAME'].rstrip(b'\0').decode('cp1251'))
    if key in ids:
     if dead:items.pop(key,None)
     else:items[key]=entry
   elif tag==b'SCPT':
    key=norm(d[b'SCHD'][:32].rstrip(b'\0').decode('cp1251'))
    if dead:scripts.pop(key,None)
    else:scripts[key]=entry
   elif tag==b'DIAL':topic=norm(d[b'NAME'].rstrip(b'\0').decode('cp1251'));dials[topic]=entry
   elif tag==b'INFO'and topic:
    key=(topic,d[b'INAM'])
    if dead:infos.pop(key,None)
    else:infos[key]=entry
 if ids-set(items):raise ValueError(('missing items',ids-set(items)))
 def pack(e,ss=None):
  tag,flags,old=e;payload=b''.join(sub(k,v)for k,v in(ss if ss is not None else old));return struct.pack('<4sIII',tag,len(payload),0,flags)+payload
 output=[];edits=[];values=[]
 for key,e in sorted(items.items()):
  tag,_,ss=e;field,at,width,size=VALUE[tag];v=int.from_bytes(dict(ss)[field][at:at+width],'little');output.append(pack(e,zero_value(tag,ss)));values.append({'refId':key,'originalValue':v,'value':0})
 for key,e in sorted(scripts.items()):
  raw=dict(e[2]).get(b'SCTX',b'').rstrip(b'\0');new,changes=rewrite(raw.decode('cp1251'),fail)
  if not changes:continue
  raw=new.encode('cp1251');ss=[]
  for k,v in e[2]:
   if k==b'SCTX':v=raw
   if k==b'SCDT':v=b''
   if k==b'SCHD':v=v[:44]+struct.pack('<II',0,len(dict(e[2]).get(b'SCVR',b'')))+v[52:]
   ss.append((k,v))
  output.append(pack(e,ss));edits.append({'source':'SCPT:'+key,'changes':changes})
 changed={}
 for (topic,ident),e in sorted(infos.items()):
  raw=dict(e[2]).get(b'BNAM',b'').rstrip(b'\0');new,changes=rewrite(raw.decode('cp1251'),fail)
  if not changes:continue
  changed.setdefault(topic,[]).append(pack(e,[(k,new.encode('cp1251')+b'\0'if k==b'BNAM'else v)for k,v in e[2]]));edits.append({'source':'INFO:'+topic+':'+ident.decode('cp1251'),'changes':changes})
 for topic,entries in sorted(changed.items()):output.append(pack(dials[topic]));output+=entries
 hedr=struct.pack('<fI32s256sI',1.3,0,b'BTW',b'Zero quest-item values; explicit nonfailure/no-expulsion policy.',len(output));header=sub(b'HEDR',hedr)
 for p in map(Path,plugins):header+=sub(b'MAST',p.name.encode('cp1251')+b'\0')+sub(b'DATA',struct.pack('<Q',p.stat().st_size))
 (root/'client/BTWQuestPolicy.esp').write_bytes(record(b'TES3',header)+b''.join(output))
 control=root/'client/BTWQuestControl.esp';rr=list(records(control));glob=b'btw_q_items_version'
 if not any(t==b'GLOB'and dict(s).get(b'NAME',b'').rstrip(b'\0')==glob for t,_,s,_ in rr):
  ss=rr[0][2];hh=bytearray(dict(ss)[b'HEDR']);struct.pack_into('<I',hh,296,len(rr));old=control.read_bytes();first=record(b'TES3',b''.join(sub(k,bytes(hh)if k==b'HEDR'else v)for k,v in ss));control.write_bytes(first+old[16+sum(8+len(v)for _,v in ss):]+record(b'GLOB',sub(b'NAME',glob+b'\0')+sub(b'FNAM',b'l')+sub(b'FLTV',struct.pack('<f',0))))
 ordered=sorted((i['refId']for i in db['items']),key=norm);itemkeys={norm(v):i+1 for i,v in enumerate(ordered)}
 # Shard immutable placements rather than loading 115k source rows into Lua.
 shards=[{}for _ in range(256)];source_count=0
 for row in db['items']:
  iid=itemkeys[norm(row['refId'])];row['value']=0;row['dropPolicy']='destroy_server_authoritative'
  for loc in row['locations']:
   n=int(loc['originIndex']);qty=int(loc['quantity']);cell=loc['cell'];unique=loc['uniqueIndex']
   if qty<1:continue
   bucket=shards[n%256].setdefault(unique,[]);owner=loc['refId'];kind=0 if loc['kind']=='item'else 1
   source=next((v for v in bucket if v['cell']==cell and norm(v['owner'])==norm(owner)and v['kind']==kind),None)
   if source is None:source={'cell':cell,'owner':owner,'kind':kind,'pos':loc['position'],'items':{}};bucket.append(source);source_count+=1
   previous=source['items'].get(str(iid))
   if previous is not None and previous!=qty:raise ValueError(('ambiguous source quantity',cell,unique,owner))
   source['items'][str(iid)]=qty
   if kind==0:
    meta=metadata.get((loc['cellKey'],loc['reference']))
    if meta and(meta['charge']!=-1 or meta['enchantmentCharge']!=-1 or meta['soul']):source['meta']=meta;loc['itemMetadata']=meta
 d=root/'server/data/btwquest_pickups';d.mkdir(parents=True,exist_ok=True)
 for i,shard in enumerate(shards):(d/('%02x.json'%i)).write_text(json.dumps(shard,ensure_ascii=False,separators=(',',':'))+'\n')
 db['version']='0.7.2';db['policy']={'value':0,'drop':'destroy_server_authoritative','pickup':'personal_claim_per_source'};dbp.write_text(json.dumps(db,ensure_ascii=False,indent=2)+'\n')
 compat=root/'database/quests_items.json';rr=json.loads(compat.read_text())
 for row in rr:row['value']=0;row['dropPolicy']='destroy_server_authoritative'
 compat.write_text(json.dumps(rr,ensure_ascii=False,indent=2)+'\n')
 profile={'version':702,'failures':{q:{str(i):True for i in v}for q,v in fail.items()},'itemIds':ordered}
 (root/'server/scripts/custom/btwQuestPolicyProfile.lua').write_text('return '+lua(profile)+'\n')
 report={'version':'0.7.2','sources':sources,'zeroValues':values,'failureStages':len(pairs),'patches':edits,'pickupSources':source_count,'pickupShardCount':256,'unclassifiedCandidates':plan.get('unclassifiedCandidates',[])}
 (root/'validation/quest_policy_audit.json').write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n');return report
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--root',type=Path,required=True);p.add_argument('--rules',type=Path,required=True);p.add_argument('plugins',nargs='+');a=p.parse_args();r=build(a.plugins,a.root,a.rules);print('PASS',len(r['zeroValues']),'items;',r['failureStages'],'failure stages;',len(r['patches']),'scripts/results;',r['pickupSources'],'personal sources')
