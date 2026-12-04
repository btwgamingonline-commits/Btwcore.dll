"""Build authored stories + labelled local contracts from verified game IDs.

Produces new journal/topic INFO records and readable evidence BOOKs. Existing
NPCs retain their scripts, services and placements. Rewards remain server-owned.
"""
import argparse
from collections import defaultdict,Counter
import hashlib
import json
import math
from pathlib import Path
import re
import struct
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'content'))
from storylines import TOWNS,ARCS,SECRET_TITLES
from quest_catalog import norm,lua,pack_sub,pack_record,records as read_records,decode

INGREDIENTS=['ingred_marshmerrow_01','ingred_willow_anther_01','ingred_kresh_fiber_01',
 'ingred_muck_01','ingred_comberry_01','ingred_resin_01','ingred_hackle-lo_leaf_01',
 'ingred_scrib_jelly_01','ingred_scuttle_01','ingred_ash_salts_01','ingred_bloat_01']
BOOKS=['bk_pilgrimspath','bk_great_houses','bk_ancestorsandthedunmer',
 'bk_reflectionsoncultworship...','bk_aedraanddaedra','bk_warofthefirstcouncil']
REWARDS=['p_restore_health_s','p_restore_magicka_s','p_restore_fatigue_s',
         'p_cure_common_s','repair_journeyman_01','misc_soulgem_petty']
CREATURES={'rat':'ingred_rat_meat_01','nix-hound':'ingred_hound_meat_01','kwama forager':'ingred_kwama_cuttle_01','cliff racer':'ingred_racer_plumes_01'}

def sha(b):return hashlib.sha256(b).hexdigest()
def save(p,o):p.parent.mkdir(parents=True,exist_ok=True);p.write_text(json.dumps(o,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')

def build(root,plugins=None):
    plugins=plugins or root.parent.parent/'plugins'
    resources=json.loads((root/'source/content/resource_index.json').read_text())
    world=json.loads((root/'source/content/world_index.json').read_text())
    cells=world['cells'];actors=world['actors'];refs=defaultdict(list)
    for ref in actors:refs[norm(ref['id'])].append(ref)
    def item(key):
        row=resources[norm(key)]
        if row['script']and row['type']!='BOOK':raise ValueError('Scripted item is not an ordinary quest supply: '+key)
        return row['id']
    for k in INGREDIENTS+BOOKS+REWARDS+['gold_001','sc_paper plain','hammer_repair','ingred_rat_meat_01']:item(k)
    def celltext(c):
        return cells[c]['name']if cells[c]['interior']else ', '.join(map(str,cells[c]['grid']))
    def point(ref,area=None,radius=0):
        result={'key':ref['cell'],'cell':celltext(ref['cell']),'position':ref['position'],'radius':radius}
        if area:result['area']=area
        return result
    areas={};boards={};bytown={};givers={}
    def giver(ref,area=None):
        key=norm(ref['id']);entity=resources[key]
        assert entity['type']=='NPC_' and len(refs[key])==1
        # TES3MP sends RefNum.mIndex, with the content-file byte stripped by
        # ESM::adjustRefNum. Keep cell + refId alongside the numeric instance.
        p=point(ref,area,radius=512)
        if area in areas:areas[area]['cells'][norm(p['cell'])]=True
        givers[key]={'id':entity['id'],'name':entity['name'],'point':p,
                     'uniqueIndex':str(ref['origin_index'])+'-0',
                     'originPlugin':ref['origin_plugin'],'originIndex':ref['origin_index']}
        return givers[key]
    for i,(town,ru,culture)in enumerate(TOWNS,1):
        code='town%02d'%i
        matches={k:v for k,v in cells.items()if not v['deleted']and(norm(v['name'])==norm(town)or norm(v['name']).startswith(norm(town)+',')or norm(v['name']).startswith(norm(town)+':'))}
        candidates=[]
        for key,rr in refs.items():
            entity=resources.get(key,{})
            if entity.get('type')!='NPC_'or len(rr)!=1 or rr[0]['cell']not in matches:continue
            if re.search(r'dead|corpse|ghost|мертв|труп|скелет',entity.get('name',''),re.I):continue
            score=bool(re.search(r'trader|publican|alchemist|smith|pawnbroker',entity.get('CNAM',''),re.I))*100
            score+=bool(entity.get('script','')in ('','nolore'))*20
            score+=bool(cells[rr[0]['cell']]['interior'])*10
            candidates.append((-score,key,rr[0]))
        if not matches or not candidates:raise ValueError('No verified settlement board anchor: '+town)
        _,key,ref=sorted(candidates)[0]
        # Avoid characters removed, abducted or killed by their original plot.
        preferred={'Hla Oad':'okur','Fort Frostmoth':'jeleen','Solstheim, Thirsk':'bereditte jastal'}
        if town in preferred:
            key=preferred[town];ref=refs[key][0]
        areas[code]={'label':ru,'culture':culture,'cells':{norm(celltext(k)):True for k in matches}}
        giver(ref,code)
        board=point(ref,code,radius=512);board['contact']=resources[key]['name'];board['contactId']=resources[key]['id'];board['giverId']=resources[key]['id']
        if town=='Raven Rock':
            alt=giver(refs['sathyn andrano'][0],code)
            givers[key]['gates']=[{'journal':'co_4','indices':[100]}]
            alt['gates']=[{'journal':'co_4','indices':[110]}]
            board['giverIds']=[resources[key]['id'],alt['id']]
        if town=='Solstheim, Thirsk':
            alt=giver(refs['bereditte jastal_out'][0])
            givers[key]['gates']=[{'journal':'bm_meadhall','indices':[0,10,20,30,70,100,110,120]}]
            alt['gates']=[{'journal':'bm_meadhall','indices':[40,50,60]}]
            board['giverIds']=[resources[key]['id'],alt['id']]
        boards[town]=board;bytown[town]=(code,ru,culture,sorted(candidates))
    def landmark(pattern,seed=0):
        choices=[]
        for ref in actors:
            c=cells[ref['cell']]
            if c['interior']and re.search(pattern,c['name'],re.I)and not c['deleted']:
                choices.append((c['name'],ref['key'],ref))
        if not choices:raise ValueError('No existing landmark: '+pattern)
        return point(sorted(choices)[seed%len(choices)][2])
    quests=[];markers=[]
    def names(items):return ', '.join(resources[norm(k)]['name']+' — '+str(n)+' шт.'for k,n in items.items())
    def reward(seed,gold):return {item('gold_001'):gold,item(REWARDS[seed%len(REWARDS)]):1+(seed%3==0)}
    def step(kind,text,p,**extra):return {'kind':kind,'text':text,'point':p,**extra}
    def qadd(id,title,intro,steps,board,kind,seed,prerequisite=None,hidden=False,discovery=None,discoverItems=None,arc=None):
        if len(steps)>8:raise ValueError('stage range')
        gold=90+(seed%9)*25 if kind=='contract'else 180+(seed%8)*45 if kind=='story'else 140+(seed%7)*35
        r=reward(seed,gold)
        q={'id':id,'title':title,'intro':intro,'summary':' '.join(s['text']for s in steps),'steps':steps,
           'board':board,'kind':kind,'hidden':hidden,'reward':r,'rewardText':names(r),
           'ending':'Поручение выполнено. Дорожные записи и припасы переданы по назначению.',
           'prerequisite':prerequisite,'arc':arc}
        if discovery:q.update(discovery=discovery,discoverItems=discoverItems)
        if steps[-1]['kind']=='choice':
            q['choiceEndings']=['Решение принято: '+steps[-1]['options'][0]+'. Этот итог останется личным воспоминанием о поручении.',
                                'Решение принято: '+steps[-1]['options'][1]+'. Этот итог останется личным воспоминанием о поручении.']
        quests.append({k:v for k,v in q.items()if v is not None})
        for n,s in enumerate(steps,1):
            p=s.get('mapPoint',s['point'])
            markers.append({'quest':id,'stage':n*10,'point':p,'label':title+' — '+s['text']})
    # Six intentionally repeatable TYPES, but each contract itself is one-shot.
    # These are labelled contracts; they are not advertised as handmade stories.
    labels=['Запас на следующую смену','Дорога между остановками','Аптекарская доля',
            'Товар без лишнего спора','Малая опасность у дороги','Книга для сверки']
    for i,(town,ru,culture)in enumerate(TOWNS):
        board=boards[town];neighbor=boards[TOWNS[(i+1)%len(TOWNS)][0]]
        a=item(INGREDIENTS[i%len(INGREDIENTS)]);b=item(INGREDIENTS[(i+3)%len(INGREDIENTS)])
        ordinary={a:3,b:2};book={item(BOOKS[i%len(BOOKS)]):1}
        stem='Местное поручение: '+ru+'. '
        packages=[
          ('Для дорожных работников нужен небольшой запас. Припасы можно купить или собрать обычным способом.',[
            step('handin','Передайте местным припасы: '+names(ordinary)+'.',board,items=ordinary),
            step('report','Подтвердите завершение поставки в поселении '+ru+'.',board)]),
          ('Две соседние остановки хотят получить точное описание пути, а не пересказ о новой опасности.',[
            step('visit','Посетите остановку: '+TOWNS[(i+1)%len(TOWNS)][1]+'.',neighbor),
            step('report','Вернитесь с дорожным отчётом: '+ru+'.',board)]),
          ('В местном запасе не хватает распространённых алхимических материалов. Никаких редких реликвий не требуется.',[
            step('handin','Передайте набор для простых составов: '+names(ordinary)+'.',board,items=ordinary)]),
          ('Небольшую партию обычного товара нужно доставить на другую остановку. Чужие вещи красть не обязательно.',[
            step('handin','Доставьте '+names({a:2})+' в '+TOWNS[(i+1)%len(TOWNS)][1]+'.',neighbor,items={a:2}),
            step('report','Верните отчёт о доставке в '+ru+'.',board)]),
          ('Работники просят помощи с обычными опасными существами. Если подходящих целей уже нет, примут запас сырья для местных нужд.',None),
          ('Для сверки местных записей нужна общедоступная книга. Её достаточно показать: книга останется у вас.',[
            step('possess','Покажите книгу: '+names(book)+'.',board,items=book),
            step('report','Завершите сверку записей в '+ru+'.',board)])]
        # Find an actual common creature near the board's exterior approach.
        exterior=board['key']if board['key'].startswith('exterior:')else None
        ownExterior=[c for c in cells if c in world['cells']and not cells[c]['interior']and norm(cells[c]['name'])==norm(town)]
        if ownExterior:exterior=ownExterior[0]
        creatures=[]
        for ref in actors:
            k=norm(ref['id'])
            if k not in CREATURES or not ref['cell'].startswith('exterior:'):continue
            if exterior:
                xy=cells[exterior]['grid'];uv=cells[ref['cell']]['grid'];distance=(xy[0]-uv[0])**2+(xy[1]-uv[1])**2
            else:distance=100000
            creatures.append((distance,ref['key'],ref))
        if creatures and creatures[0][0]<0:raise AssertionError('distance')
        # A contract can always be completed by its explicitly described supplies.
        targets={};huntCells={};mapPoint=board
        if creatures and exterior:
            distance,_,target=min(creatures)
            if distance<=36:
                targets={norm(target['id']):True};tc=cells[target['cell']]['grid']
                huntCells={norm(celltext(k)):True for k,c in cells.items()if not c['interior']and abs(c['grid'][0]-tc[0])<=1 and abs(c['grid'][1]-tc[1])<=1}
                mapPoint=point(target)
        alternative={item('ingred_rat_meat_01'):3}
        huntText=('Устраните три подходящих существа в районе ориентира, затем вернитесь; либо 'if targets else 'Вместо охоты ')+ 'передайте '+names(alternative)+' для местных нужд в '+ru+'.'
        packages[4]=(packages[4][0],[step('hunt',huntText,board,targets=targets,cells=huntCells,count=3,alternative=alternative,mapPoint=mapPoint)])
        for j,(premise,steps)in enumerate(packages):
            qadd('btw_ad_c%02d_%02d'%(i+1,j+1),ru+': '+labels[j],stem+premise,steps,board,'contract',i*6+j)
    # 18 original storylines × 8 separately completed episodes.
    for a,(title,premise,itinerary,episodes)in enumerate(ARCS):
        for j,(episode,beat)in enumerate(episodes):
            origin=boards[itinerary[j%len(itinerary)]];target=boards[itinerary[(j+1)%len(itinerary)]]
            targetRu=bytown[itinerary[(j+1)%len(itinerary)]][1]
            supply={item(INGREDIENTS[(a+j)%len(INGREDIENTS)]):2+(j%2)}
            if re.search('молот|инструмент',beat,re.I):supply={item('hammer_repair'):1}
            if re.search('камень душ|камни душ',beat,re.I):supply={item('misc_soulgem_petty'):1}
            book={item(BOOKS[a%len(BOOKS)]):1}
            steps=[step('visit','Доберитесь до следующей остановки: '+targetRu+'.',target)]
            if a==14 and j in (0,2,6):
                p=landmark('arkngthand|nchuleft|mzuleft|bethamez',j)
                steps.append(step('visit','Осмотрите доступный участок двемерских руин: '+p['cell']+'. Не трогайте уникальные механизмы.',p))
            if a==12 and j in (0,2,6):
                p=landmark('^Old Mournhold: (Bazaar Sewers|Temple Sewers)$',j)
                steps.append(step('visit','Проверьте проход под городом: '+p['cell']+'.',p))
            if j==6:
                extra=boards[itinerary[(j+2)%len(itinerary)]]
                steps.append(step('visit','Сверьте ещё одну остановку: '+bytown[itinerary[(j+2)%len(itinerary)]][1]+'.',extra))
            if j==7:
                endings=[['Передать получателям','Отдать торговому посреднику'],['От имени всей группы','От своего имени'],
                         ['Передать работникам','Отдать заказчику'],['Оставить дар без подписи','Подписать дар'],
                         ['Передать получателям помощи','Отдать культовому посреднику'],['Открыть ученикам','Оставить внутри гильдии'],
                         ['Передать общине без имён','Оставить посреднику'],['От имени всей группы','От своего имени'],
                         ['Вернуть хранителям общины','Отдать заказчику копии'],['Оставить без подписи','Передать местным помощникам'],
                         ['Передать работникам','Отдать конторе'],['Личный дар','Общий запас'],
                         ['Оставить работникам','Отдать городскому посреднику'],['Передать семье','Оставить дорожному архиву'],
                         ['Открыть местным ученикам','Передать исследователю'],['Передать общине','Оставить посреднику'],
                         ['Оставить дорожным общинам','Передать портовому посреднику'],['Открыть путникам','Передать заказчику']]
                steps.append(step('choice','Выберите, кому доверить итоговую запись.',target,
                                  options=endings[a]))
            elif j==4 or re.search('книг|чтени',beat,re.I):
                steps.append(step('possess','Сверьте сведения с книгой '+names(book)+'. Книга останется у вас.',target,items=book))
                steps.append(step('report','Подтвердите результат сверки.',target))
            elif j in (1,2,3,5):
                steps.append(step('handin','Передайте согласованные припасы: '+names(supply)+'.',target,items=supply))
            else:steps.append(step('report','Зафиксируйте только увиденное и завершите дорожный отчёт.',target))
            qadd('btw_ad_s%02d_%02d'%(a+1,j+1),title+' / '+str(j+1)+'. '+episode,
                 premise+'\n\n'+beat,steps,origin,'story',a*8+j,
                 prerequisite='btw_ad_s%02d_%02d'%(a+1,j)if j else None,arc=title)
    # One hidden vignette per settlement. Owning a common lore book + entering
    # a small verified point reveals it; mere passage through the town does not.
    for i,(town,ru,culture)in enumerate(TOWNS):
        board=boards[town];candidates=bytown[town][3]
        ref=candidates[min(1,len(candidates)-1)][2]
        discovery=point(ref,radius=384)
        if i%4==0:discovery=landmark('ancestral tomb|egg mine|^Old Mournhold: Bazaar Sewers$',i);discovery['radius']=0
        book={item(BOOKS[(i+2)%len(BOOKS)]):1}
        supply={item(INGREDIENTS[(i+5)%len(INGREDIENTS)]):2}
        text='В '+ru+' обнаружилась небольшая подробность, понятная благодаря книге, которую я ношу: '+names(book)+'. '
        variants=[
          'Кто-то оставил место для чужого дара, но не захотел подписывать просьбу. Простые припасы позволят ответить без вторжения в чужую жизнь.',
          'В обычной дорожной записи обнаружилось расхождение. Его можно сверить, не объявляя автора преступником.',
          'Забытый след работы оказался важнее красивой истории о находке. Стоит помочь тем, чья работа обычно незаметна.',
          'Книжный обычай напоминает о долге перед живыми соседями. Никакой реликвии из гробницы для этого не нужно.',
          'Неприметная остановка соединяет две версии одного рассказа. Полезнее проверить путь, чем немедленно выбрать удобную версию.',
          'След маленькой заботы остался без объяснения. Его можно продолжить обычной помощью, не выдумывая чудесного покровительства.']
        steps=[step('possess','Обсудите найденную подробность с '+board['contact']+' и покажите книгу '+names(book)+'.',board,items=book),
               step('handin','Передайте местным небольшую помощь: '+names(supply)+'.',board,items=supply),
               step('choice','Решите, как завершить эту небольшую историю.',board,options=['Оставить помощь без имени','Подписать дорожную запись'])]
        qadd('btw_ad_h%02d'%(i+1),SECRET_TITLES[i]+' — '+ru,text+variants[i%len(variants)],steps,board,'hidden',i,
             hidden=True,discovery=discovery,discoverItems=book)
    assert len(quests)==396 and len({q['id']for q in quests})==396
    # Preserve all old IDs. Add six longer, separately authored investigations.
    from deep_stories_a import DEEP_STORIES as DEEP_A
    from deep_stories_b import DEEP_STORIES as DEEP_B
    deep=DEEP_A+DEEP_B;documents=[]
    for story in deep:
        assert len(story['chapters'])==12
        for doc in story.get('documents',[]):
            assert norm(doc['id']) not in resources
            resources[norm(doc['id'])]={'id':doc['id'],'type':'BOOK','name':doc['title'],'script':'','plugin':'BTWQuestAdventures.esp'}
            documents.append(doc)
    def deep_point(story,j,town,kind=None,text=''):
        if story['key']!='d02'or town!='Mournhold':return boards[town]
        # The lower-city investigation involves real bookseller, healer,
        # smith and trader, rather than making one smith voice every witness.
        order=['sanaso sarothran','daron','galsa andrano','catia sosia',
               'sanaso sarothran','ten-tongues_weerhat','galsa andrano','daron',
               'sanaso sarothran','galsa andrano','ten-tongues_weerhat','sanaso sarothran']
        key=order[j-1]
        if kind=='possess'or re.search('копи|книг|ведомост|письм|подпис|строк',text,re.I):key='sanaso sarothran'
        if kind=='handin'and re.search('лекар|состав|восстанов|ранен',text,re.I):key='galsa andrano'
        if kind=='handin'and re.search('молот|ремонт|инструмент',text,re.I):key='daron'
        ref=refs[key][0];g=giver(ref,bytown['Mournhold'][0]);p=point(ref,bytown['Mournhold'][0],512)
        p.update(contact=g['name'],contactId=g['id'],giverId=g['id'])
        return p
    for story in deep:
        for j,ch in enumerate(story['chapters'],1):
            board=deep_point(story,j,ch['giverTown']);steps=[]
            for raw in ch['steps']:
                raw=dict(raw);town=raw.pop('town');kind=raw.pop('kind');text=raw.pop('text')
                for field in ('items','alternative'):
                    if field in raw:raw[field]={item(k):n for k,n in raw[field].items()}
                steps.append(step(kind,text,deep_point(story,j,town,kind,text),**raw))
            ident='btw_ad_'+story['key']+'_%02d'%j
            qadd(ident,story['title']+' / '+str(j)+'. '+ch['title'],story['premise']+'\n\n'+ch['intro'],
                 steps,board,'deep',j,prerequisite='btw_ad_'+story['key']+'_%02d'%(j-1)if j>1 else None,arc=story['title'])
            q=quests[-1];q['ending']=ch['ending'];q['chapter']=j;q['chain']=story['key']
            hints={'d01':'К последнему разбору мы вернёмся, когда разрешится беда Красной Горы.',
                   'd02':'Для окончательного разбора должен закончиться нынешний конфликт в Морнхолде.',
                   'd03':'Окончательный расчёт придётся отложить, пока на Солстхейме не завершится Охота.'}
            if j==9 and story['key']in hints:q['ending']+=' '+hints[story['key']]
            q['reward']={item(k):n for k,n in ch.get('reward',{'Gold_001':150}).items()};q['rewardText']=names(q['reward'])
            for field in ('grant','branchText','branchReward'):
                if ch.get(field):q[field]=ch[field]
            if q.get('grant'):q['grant']={item(k):n for k,n in q['grant'].items()}
            if q.get('branchReward'):
                q['branchReward']['rewards']=[{item(k):n for k,n in r.items()}for r in q['branchReward']['rewards']]
                q['branchReward']['texts']=[names(r)for r in q['branchReward']['rewards']]
            choices=[s for s in steps if s['kind']=='choice']
            if choices and choices[-1].get('outcomes'):q['choiceEndings']=choices[-1]['outcomes']
            elif q.get('branchText'):q['choiceEndings']=[q['ending']+'\n\n'+t for t in q['branchText']['texts']]
            # Evidence may be reviewed while the native story is in progress;
            # late debriefs respect the player's original journal milestones.
            if story['key']=='d01'and j>=10:q['gates']=[{'journal':'c3_destroydagoth','indices':[20,50]}]
            if story['key']=='d02'and j>=10:q['gates']=[{'journal':'tr_sothasil','indices':[100,110]}]
            if story['key']=='d03'and j>=10:q['gates']=[{'journal':'bm_wildhunt','indices':[100]}]
    assert len(quests)==468 and len({q['id']for q in quests})==468
    # No report or reward can be completed merely by standing anywhere in town.
    # Every non-visit objective has an explicit native NPC and instance.
    for q in quests:
        if q.get('arc')=='Закон на левитацию':q['arc']='Цена разрешения';q['title']=q['title'].replace('Закон на левитацию','Цена разрешения')
        if any('Sabrina Vitellia'in p.get('giverIds',[])for p in [q['board']]+[s['point']for s in q['steps']]):
            q.setdefault('gates',[]).append({'journal':'co_4','indices':[100,110]})
        for s in q['steps']:
            if s['kind']!='visit':assert s['point'].get('giverId'),q['id']
    topic='поручения btw'
    # Recompute labels after the final edits. Each live journal stage has one
    # explicit marker; positions are hints, never authority for NPC interaction.
    markers=[{'quest':q['id'],'stage':i*10,'point':s.get('mapPoint',s['point']),
              'label':q['title']+' — '+s['text']}for q in quests for i,s in enumerate(q['steps'],1)]
    data={'version':1,'areas':areas,'quests':quests,'sources':world['sources'],'topic':topic,'givers':givers,
          'documents':documents,
          'claim':'6 long investigations / 72 chapters; 18 legacy storylines / 144 episodes; 216 local contracts; 36 hidden vignettes. Original fan fiction, not canonical TES quests.'}
    data['digest']=sha(json.dumps(data,ensure_ascii=False,sort_keys=True,separators=(',',':')).encode())
    save(root/'source/content/adventures.json',data)
    save(root/'source/content/adventure_markers.json',markers)
    (root/'server/scripts/custom/btwAdventureCatalog.lua').write_text('return '+lua(data)+'\n',encoding='utf-8')
    native=['/* Generated by adventure_build.py. UTF-8 strings, stable one-shot IDs. */',
            '#define Q_ADV_COUNT '+str(len(quests))+'u','#define Q_ADV_DIGEST "'+data['digest']+'"',
            'static const char*qaTitles[Q_ADV_COUNT]={']
    native += [json.dumps(q['title'],ensure_ascii=True)+','for q in quests];native.append('};')
    gg=sorted(givers.values(),key=lambda g:norm(g['id']))
    native+=['#define Q_GIVER_COUNT '+str(len(gg))+'u']
    for array,values in [('qaGiverIds',[g['id']for g in gg]),('qaGiverNames',[g['name']for g in gg]),('qaQuestGivers',[q['board']['giverId']for q in quests])]:
        native+=['static const char*'+array+'[]={']+[json.dumps(v,ensure_ascii=True)+','for v in values]+['};']
    (root/'source/native/adventure_catalog.h').write_text('\n'.join(native)+'\n',encoding='utf-8')
    records=[]
    for q in quests:
        rows=[(0,q['title'],'QSTN')]
        for i,s in enumerate(q['steps'],1):rows.append((i*10,(q['intro']+'\n\n'if i==1 else 'Предыдущая часть поручения выполнена.\n\n')+s['text'],None))
        rows.append((100,q['ending'],'QSTF'))
        if q.get('choiceEndings'):rows.extend([(110,q['choiceEndings'][0],'QSTF'),(120,q['choiceEndings'][1],'QSTF')])
        records.append(pack_record(b'DIAL',pack_sub(b'NAME',q['id'].encode()+b'\0')+pack_sub(b'DATA',b'\x04')))
        for i,(stage,text,flag)in enumerate(rows):
            ident=q['id']+'x'+str(i)
            body=pack_sub(b'INAM',ident.encode()+b'\0')+pack_sub(b'PNAM',((q['id']+'x'+str(i-1))if i else '').encode()+b'\0')
            body+=pack_sub(b'NNAM',((q['id']+'x'+str(i+1))if i+1<len(rows)else '').encode()+b'\0')
            body+=pack_sub(b'DATA',struct.pack('<ii4b',4,stage,-1,-1,-1,0))+pack_sub(b'NAME',text.encode('cp1251','strict')+b'\0')
            if flag:body+=pack_sub(flag.encode(),b'\x01')
            records.append(pack_record(b'INFO',body))
    records.append(pack_record(b'DIAL',pack_sub(b'NAME',topic.encode('cp1251')+b'\0')+pack_sub(b'DATA',b'\x00')))
    for i,g in enumerate(gg):
        ident='btw_ad_giver%03d'%i
        body=pack_sub(b'INAM',ident.encode()+b'\0')
        body+=pack_sub(b'PNAM',('btw_ad_giver%03d'%(i-1)if i else '').encode()+b'\0')
        body+=pack_sub(b'NNAM',('btw_ad_giver%03d'%(i+1)if i+1<len(gg)else '').encode()+b'\0')
        body+=pack_sub(b'DATA',struct.pack('<ii4b',0,0,-1,-1,-1,0))
        body+=pack_sub(b'ONAM',g['id'].encode('cp1251')+b'\0')
        body+=pack_sub(b'NAME','Поручения записаны здесь. О каждом поговорим отдельно.'.encode('cp1251')+b'\0')
        records.append(pack_record(b'INFO',body))
    template=None
    for source in world['sources']:
        for tag,flags,subs,offset in read_records(plugins/source['file']):
            d=dict(subs)
            if tag==b'DIAL'and norm(decode(d[b'NAME'],'cp1251'))==topic:raise ValueError('Topic collision: '+topic)
            if tag==b'BOOK'and norm(decode(d[b'NAME'],'cp1251'))=='bk_great_houses':template=subs
    assert template is not None
    for doc in documents:
        body=pack_sub(b'NAME',doc['id'].encode()+b'\0')
        for tag,value in template:
            if tag in (b'NAME',b'FNAM',b'TEXT',b'SCRI',b'ENAM',b'DELE'):continue
            if tag==b'BKDT':value=struct.pack('<fiiii',0.1,0,0,-1,0)
            body+=pack_sub(tag,value)
        body+=pack_sub(b'FNAM',doc['title'].encode('cp1251','strict')+b'\0')
        text=doc['text'].replace('&','&amp;').replace('<','&lt;').replace('>','&gt;').replace('\n','<BR>')
        body+=pack_sub(b'TEXT',text.encode('cp1251','strict')+b'\0')
        records.append(pack_record(b'BOOK',body))
    hedr=struct.pack('<fI32s256sI',1.3,0,b'BTWQuest',b'468 private quests with native NPC topics and personal evidence. TES3MP 0.8.1.',len(records))
    header=pack_sub(b'HEDR',hedr)
    for s in world['sources']:
        path=plugins/s['file']
        if not path.exists()or sha(path.read_bytes())!=s['sha256']:raise ValueError('Input hash mismatch: '+s['file'])
        header+=pack_sub(b'MAST',s['file'].encode()+b'\0')+pack_sub(b'DATA',struct.pack('<Q',path.stat().st_size))
    (root/'client/BTWQuestAdventures.esp').write_bytes(pack_record(b'TES3',header)+b''.join(records))
    report={'quests':len(quests),'kinds':dict(Counter(q['kind']for q in quests)),'storylines':24,'deep_chains':6,'deep_chapters':72,'settlements':len(areas),
            'givers':len(givers),'native_topics':1,'evidence_books':len(documents),
            'objectives':sum(len(q['steps'])for q in quests),'markers':len(markers),'catalog_digest':data['digest'],
            'esp_sha256':sha((root/'client/BTWQuestAdventures.esp').read_bytes()),'new_records_only':True}
    save(root/'audit/adventures_summary.json',report)
    pages=['# Каталог заданий BTWQuest 0.7.0','',
           '6 длинных расследований (72 главы), 18 прежних линий (144 эпизода), 216 местных контрактов и 36 скрытых историй. Авторское дополнение, не канон TES.','']
    for q in quests:
        pages+=['## '+q['id']+' — '+q['title'],'',q['intro'],'','Тип: '+q['kind']+'. Награда: '+q['rewardText']+'.',
                'Выдаёт: '+q['board']['contact']+' ('+q['board']['giverId']+'), '+q['board']['cell']+'.','']
        if q.get('prerequisite'):pages+=['Предыдущее задание: '+q['prerequisite']+'.','']
        if q.get('gates'):pages+=['Личные условия журнала: '+json.dumps(q['gates'],ensure_ascii=False)+'.','']
        if q.get('grant'):pages+=['NPC выдаёт при принятии: '+names(q['grant'])+'.','']
        if q.get('branchText'):pages+=['Последствие выбора '+q['branchText']['key']+':']+q['branchText']['texts']+['']
        if q.get('branchReward'):pages+=['Дополнительная награда зависит от '+q['branchReward']['key']+':']+q['branchReward']['texts']+['']
        if q['hidden']:pages+=['Условие открытия: '+q['discovery']['cell']+'; книга '+names(q['discoverItems'])+'.','']
        for i,s in enumerate(q['steps'],1):
            p=s['point'];speaker=p.get('contact','ориентир')
            pages.append(str(i)+'. '+s['text']+' ['+speaker+'; '+p['cell']+']')
            if s['kind']=='choice':pages+=['   Вариант '+str(k)+': '+t for k,t in enumerate(s['options'],1)]
        pages+=['','Итог: '+q['ending'],'']
    (root/'QUESTS_RU.md').write_text('\n'.join(pages)+'\n',encoding='utf-8')
    return report

if __name__=='__main__':
    ap=argparse.ArgumentParser();ap.add_argument('--project',type=Path,default=Path(__file__).resolve().parents[2]);ap.add_argument('--plugins',type=Path);a=ap.parse_args();print(json.dumps(build(a.project,a.plugins),indent=2))
