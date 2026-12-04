"""Offline, resumable import of TradeHouse virtual stock and dynamic displays.
Run only with the TES3MP server STOPPED. Dry-run is the default.
"""
from pathlib import Path
import argparse, copy, json, os, time

def read(p,default=None):
    return json.loads(p.read_text(encoding='utf-8-sig')) if p.exists() else default

def atomic(p,value):
    p.parent.mkdir(parents=True,exist_ok=True)
    temp=p.with_name(p.name+'.btwauction-tmp')
    with temp.open('w',encoding='utf-8',newline='\n') as f:
        json.dump(value,f,ensure_ascii=False,indent=2);f.write('\n');f.flush();os.fsync(f.fileno())
    os.replace(temp,p)

def normalize(v):
    ref=v.get('refId');count=v.get('count',1)
    if not isinstance(ref,str)or not ref or type(count)is not int or not 1<=count<=1000000:raise ValueError('invalid legacy item')
    return dict(refId=ref,count=count,charge=v.get('charge',-1),enchantmentCharge=v.get('enchantmentCharge',-1),soul=''if v.get('soul')in(None,-1)else v['soul'])

def plan(data):
    market=data/'custom/MarketPlace';blocked={v['refId'].lower()for v in read(data/'custom/quests_items.json',[])}
    if not blocked:raise ValueError('install the normalized blacklist first')
    accounts={}
    for p in (data/'player').glob('*.json'):
        if '.btw' in p.name:continue
        key=p.stem.casefold()
        if key in accounts:raise ValueError('ambiguous player filenames; resolve name collision first')
        accounts[key]=p.name
    def owner(name):
        key=str(name).casefold()
        if key not in accounts:raise ValueError('legacy owner has no unique player account: '+str(name))
        return accounts[key]
    state=dict(schema=1,nextId=0,nextSession=0,revision=1,listings={},transactions={},legacyImported=True)
    stats=dict(listings=0,returns=0,physical=0);cells={};sources={}
    currencies=['gold_001','clas_pieces','w_wave_orb','arm_orb','aaa_nerevar_fallen_39_2']
    def add(raw,name,listed):
        it=normalize(raw);state['nextId']+=1;i=state['nextId'];who=owner(name)
        price=raw.get('price',0);cur=raw.get('currency','gold_001')
        if isinstance(price,str)and price.isdecimal():price=int(price)
        if type(price)is not int or not 0<=price<=1000000000 or cur not in currencies:raise ValueError('invalid legacy price/currency')
        ci=currencies.index(cur)+1
        if listed and price>0 and it['refId'].lower()not in blocked:
            state['listings'][str(i)]=dict(id=i,version=1,owner=who,item=it,price=price,currency=ci,status='open');stats['listings']+=1
        else:
            key='legacy-return:'+str(i)
            state['transactions'][key]=dict(id=key,op='cancel',owner=who,item=it,price=0,currency=ci,status='pending',time=int(time.time()))
            stats['returns']+=1
    for filename,listed in [('HdvList.json',True),('HdvInv.json',False)]:
        p=market/filename;value=read(p,{})or{};sources[str(p.relative_to(data))]=value
        for name,rows in value.items():
            for raw in rows:add(raw,name,listed)
    prices=read(market/'ItemPrices.json',{})or{};sources['custom/MarketPlace/ItemPrices.json']=prices
    # Dynamic placed objects are owned by a saved cell. Static references need
    # engine-specific deletion packets, so refuse them instead of duplicating.
    allcells=[]
    if prices:
        for p in (data/'cell').glob('*.json'):
            value=read(p)
            if isinstance(value,dict):allcells.append((p,value))
    for description,entries in prices.items():
        matches=[(p,v)for p,v in allcells if v.get('entry',{}).get('description')==description or v.get('description')==description or p.stem==description or p.stem.replace('_',' ')==description]
        if len(matches)!=1:raise ValueError('cannot uniquely resolve saved cell: '+description)
        p,original=matches[0];value=copy.deepcopy(original)
        for uid,pricing in entries.items():
            if not str(uid).startswith('0-'):raise ValueError('static physical reference requires native migration: '+str(uid))
            raw=value.get('objectData',{}).get(uid)
            if not raw:raise ValueError('priced physical object missing from saved cell: '+str(uid))
            raw=dict(raw);raw.update(price=pricing.get('price',0),currency=pricing.get('currency','gold_001'))
            add(raw,pricing['owner'],True);stats['physical']+=1
            del value['objectData'][uid]
            # CoreScripts cell packet indices (place/spawn/etc.) are arrays of
            # uniqueIndex strings. Remove only this removed dynamic reference.
            for name,packet in value.get('packets',{}).items():
                if isinstance(packet,list):value['packets'][name]=[x for x in packet if x!=uid]
        rel=str(p.relative_to(data));cells[rel]=value;sources[rel]=original
    return dict(version=1,stats=stats,sources=sources,files={**cells,'custom/MarketPlace/BTWAuction1.json':dict(generation=1,state=state)})

def run(data,apply=False):
    data=data.resolve();journal=data/'.btwauction-migration-plan.json'
    existing=read(journal)
    if existing:
        if existing.get('complete'):return existing['stats']
        value=existing
    else:
        if (data/'custom/MarketPlace/BTWAuction0.json').exists()or(data/'custom/MarketPlace/BTWAuction1.json').exists():raise ValueError('auction checkpoints already exist; refusing overwrite')
        value=plan(data)
    if not apply:return value['stats']
    if not existing:
        backup=data/('btwauction_backup_'+time.strftime('%Y%m%d_%H%M%S'))
        for rel,body in value['sources'].items():atomic(backup/rel,body)
        value['backup']=str(backup);atomic(journal,value)
    # Cells first; auction checkpoint last. If interrupted, server startup
    # refuses the incomplete journal. Re-run --apply to finish the same plan.
    for rel,body in value['files'].items():
        target=(data/rel).resolve()
        if data not in target.parents:raise ValueError('unsafe migration path')
        atomic(target,body)
    value['complete']=True;atomic(journal,value);return value['stats']

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--data',type=Path,required=True);p.add_argument('--apply',action='store_true');a=p.parse_args()
    print(json.dumps(run(a.data,a.apply),ensure_ascii=False,indent=2))
