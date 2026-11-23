"""Gameplay definitions for the current balance pass. Node IDs are stable."""

def tune(catalog):
    def row(c,n):
        return catalog[c-1][n-1]

    def ranks(first,last):
        return [(first*9+(last-first)*i+4)//9 for i in range(10)]

    def effect(id,first,last,arg=-1):
        return dict(effect=id,arg=arg,magnitude=first,levelStep=0,levels=ranks(first,last))

    def effects(c,n,*entries,seconds=None,cooldown=None,passive=False,only_player=False):
        d=row(c,n)
        if only_player and not d['active'] and not d['mechanicOnly'] and not d.get('playerOnlyPassive'):
            d.setdefault('bossPassive',{k:d[k] for k in ('effect','arg','magnitude','levelStep')})
        d.update(entries[0])
        d['effects']=list(entries)
        if seconds is not None:
            d['duration']=seconds if isinstance(seconds,int) else seconds[0]
            if isinstance(seconds,list):
                d['durationLevels']=seconds
        if cooldown is not None:
            d['cooldown']=cooldown
        if passive:
            d.update(active=False,bookCast=False,mechanicOnly=False,duration=0,cooldown=0,passiveOnly211=True)
        if only_player:
            d['playerOnlyPassive']=True

    row(1,3).update(duration=1200)
    for c,n in ((4,9),(5,18)):
        row(c,n).update(duration=1200,durationLevels=[1200]*10)

    effects(1,5,effect(94,18,72),effect(95,8,44),only_player=True)
    effects(1,6,effect(82,120,1000),only_player=True)
    effects(1,9,effect(80,100,850),only_player=True)
    for c,n in ((1,16),(1,26)):
        d=row(c,n)
        if n==16:
            d['projectileEffects'][0].update(magnitudeLevels=ranks(25,85),duration=24)
        else:
            for entry in d['projectileEffects']:
                entry['duration']=12
                entry['magnitudeLevels']=ranks(25,100) if entry['effect']!=20 else ranks(35,170)

    effects(2,18,effect(3,150,1200),seconds=12,cooldown=36)
    effects(2,19,*(effect(id,10,45) for id in (90,91,92,97)),passive=True,only_player=True)
    row(2,6).update(maxLevel=2,refundExcessRanks=True)
    ward=row(2,18)
    ward.update(effect=0,magnitude=0,mechanicOnly=True,bookCast=True,bookOnly=True,
                activationLight=True,ratioLevels=list(reversed(ranks(80,300))))
    ward.pop('effects',None)
    ward.pop('levels',None)
    debuff=row(2,20)
    for key in ('effects','levels','passiveOnly211','playerOnlyPassive','bossPassive'):
        debuff.pop(key,None)
    debuff.update(name='Беззащитность',effect=0,magnitude=0,bookCast=True,bookOnly=True,
                  projectile=True,baseCost=35,cooldown=0,areaLevels=[5]*10,
                  projectileEffects=[dict(effect=id, magnitudeLevels=[25*r for r in range(1,11)],
                                          duration=12,arg=-1) for id in (28,29,30)])

    # Fixed progressions are shared by the combat handlers and description generator.
    row(1,15)['onHit']=dict(levels=[5*i for i in range(1,11)])
    row(4,3)['onHit']=dict(effect=45,levels=[1]*10,durationLevels=[1]*7+[2]*3,
                           chanceLevels=ranks(10,35),cooldown=8,weaponSkill='Bluntweapon')
    row(4,5)['onHit']=dict(effect=38,levels=ranks(35,170),duration=3,chanceLevels=ranks(16,50),weaponSkill='Axe')
    row(4,6)['onHit']=dict(effect=25,levels=ranks(30,165),duration=4,chanceLevels=ranks(16,50),weaponSkill='Spear')
    row(5,2)['onHit']=dict(effect=15,levels=ranks(10,50),duration=3)
    row(5,10)['onHit']=dict(effect=15,levels=[10*i for i in range(1,11)],duration=3,
                           chanceLevels=[10*i for i in range(1,11)])
    row(5,12).update(bookCast=True,bookOnly=True,active=False,duration=1200,
                     ratioLevels=list(reversed(ranks(80,300))))
    effects(5,3,effect(3,180,1450),only_player=True)
    effects(5,5,effect(80,180,1350),only_player=True)
    row(5,5).update(effect=0,magnitude=0,mechanicOnly=True,guardDamage216=True,passiveOnly211=True)
    row(5,5).pop('effects',None)
    effects(5,16,effect(68,30,80),seconds=ranks(6,12),cooldown=45)
    row(5,17).update(name='Стихийные щиты',durationLevels=[10]*10)
    effects(5,17,*(effect(id,50,500) for id in (4,5,6)),seconds=10)
    effects(5,19,effect(79,30,300,2),effect(99,10,10),only_player=True)
    effects(5,20,effect(67,100,100),seconds=ranks(6,30),cooldown=60)

    hands=row(6,1)
    hands['maxLevel']=10
    hands['damagePercentTenths']=[50*i for i in range(1,11)]
    # Players who previously received a rank refund keep their points and rank.
    hands.pop('refundExcessRanks',None)
    effects(6,9,effect(79,4,40,6),effect(83,40,280,1),only_player=True)

    # Guaranteed self-only carrier for the book spell. The server consumes this
    # one-second engine event and applies its own effect/duration.
    row(3,26)['activationLight']=True
    row(5,12)['activationLight']=True


    for c,n in ((4,17),(5,14),(5,18)):
        d=row(c,n)
        d['levels']=[2*value for value in d['levels']]
        if d['magnitude']:
            d['magnitude']*=2
    effects(6,2,effect(77,16,88),passive=True)
    for c,n,id in ((5,6,90),(5,8,91),(5,15,92),(6,5,90)):
        effects(c,n,effect(id,20,200),only_player=True)
    effects(6,18,*(effect(id,20,200) for id in (90,91,92,97)))

    def restoration(d,c):
        d.update(leechHealth=c!=2,leechMagicka=c in (2,5),passiveOnly211=True)
        return d

    row(5,12)['bookOnly']=True
    for c,group in enumerate(catalog,1):
        if c==8:
            restoration(row(8,6),c)
            continue
        d=dict(name='Связь с Нирном' if c==2 else 'Вампиризм',
               effect=0,arg=-1,magnitude=0,levelStep=0,duration=0,cooldown=0,
               active=False,mechanicOnly=True,bookCast=False,maxLevel=10)
        if c==3:
            # This slot held a retired summon command. Give new ranks a
            # separate family, leaving old character records unclaimed.
            d.update(id='btw_skill_3_016',castId='btw_cast_3_016',noLegacyRank=True)
            group[15]=restoration(d,c)
        else:
            group.append(restoration(d,c))

    def balance(c,n):
        d=row(c,n)
        for key in ('effects','levels','playerOnlyPassive'):
            d.pop(key,None)
        d.update(name='Баланс боя',effect=0,magnitude=0,levelStep=0,active=False,mechanicOnly=True,
                 bookCast=False,maxLevel=1,passiveOnly211=True,battleBalance215=True,refundExcessRanks=True)

    for c,n in ((1,6),(2,19),(4,16),(5,13),(8,16),(9,15)):
        balance(c,n)
    for c in (6,7):
        catalog[c-1].append({k:v for k,v in row(1,6).items() if k != 'bossPassive'})
        balance(c,len(catalog[c-1]))
    # Keep learned ranks of the retired summon command in a separate family.
    catalog[2][17]={k:v for k,v in row(1,6).items() if k != 'bossPassive'}
    row(3,18).update(id='btw_skill_3_018',castId='btw_cast_3_018',noLegacyRank=True)
    row(1,5)['name']='Избранник Альмсиви'
    row(1,5)['effects'].extend(effect(id,5,5) for id in (90,91,92,97,99))
    row(1,9)['name']='Магический потенциал'
    effects(1,9,effect(76,5,200),passive=True,only_player=True)
    row(1,10).update(groupBuff='healer_confession',bookCast=True,active=False,mechanicOnly=True,
                     effect=0,levels=list(range(12,121,12)),allParty=True,duration=1200,cooldown=30)
    for n in (1,7):
        row(1,n)['cooldownLevels']=[30-2*r for r in range(1,11)]
    row(1,7).update(levels=ranks(100,2000),magickaLevels=ranks(100,20000))
    row(1,16)['projectileEffects'].extend(
        dict(effect=21,arg=armor,duration=24,magnitudeLevels=[50*r for r in range(1,11)])
        for armor in (21,2,3))
    row(1,18)['projectileEffects'][0].update(magnitudeLevels=[30,24,23,22,21,21,21,20,20,20],
                                              duration=1,durationLevels=list(range(1,11)))
    for entry in row(1,26)['projectileEffects']:
        entry['effect']={65:53,66:54}.get(entry['effect'],entry['effect'])
        entry['magnitudeLevels']=[2*x for x in entry['magnitudeLevels']]
    row(2,18)['duration']=1200
    row(3,15).update(name='Тайный слуга',explosionLevels=ranks(100,1000),explosionRadius=350)
    row(3,28)['name']='Светоч'
    row(3,5)['summonMagnitude215']=ranks(350,20000)
    row(3,8)['summonMagnitude215']=[300*r for r in range(1,11)]
    row(3,6).update(name='Кровная связь',bloodBond216=True)
    row(3,7).update(summonMagnitude215=[60*r for r in range(1,11)],trapGuard216=True)
    rhythm=dict(name='Рабочий ритм',effect=0,arg=-1,magnitude=0,levelStep=0,duration=0,cooldown=0,
                active=False,mechanicOnly=True,bookCast=False,maxLevel=10,passiveOnly211=True,strengthDamage215=True)
    catalog[3].append(dict(rhythm))
    row(6,2).update(rhythm)
    row(6,2).pop('levels',None)
    row(6,2).pop('effects',None)
    row(8,4).update(agilityDamage215=True,passiveOnly211=True)
    row(6,4)['name']='Закалённые доспехи'
    effects(6,4,effect(83,40,400,2),effect(83,40,400,3),passive=True)
    effects(6,6,effect(83,20,200,8),passive=True)
    row(6,9)['enchantCost215']=True
    effects(6,18,*(effect(id,5,50) for id in (90,91,92,97)),passive=True)
    row(7,15).update(ammo215=True,bookCast=True,bookOnly=True,activationLight=True,cooldown=5)
    effects(9,7,effect(75,7,70),effect(83,20,200,16),passive=True)
    effects(9,10,effect(76,8,120),passive=True)
    resistance=next(i for i,d in enumerate(catalog[8],1) if d['name']=='Эликсир сопротивления')
    effects(9,resistance,*(effect(id,5,50) for id in (90,91,92,97)),passive=True)
