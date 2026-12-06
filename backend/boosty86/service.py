"""BTW Boosty 86: owner-only income polling, verified email links, durable IPC.
Python 3.11+, standard library only. No payment/card/password data on clients.
"""
from __future__ import annotations
import argparse, contextlib, decimal, email.message, getpass, hashlib, hmac, http.client, http.server
import json, logging, math, os, re, secrets, smtplib, sqlite3, ssl, tempfile, threading, time
import urllib.error, urllib.parse, urllib.request
from pathlib import Path

LOG=logging.getLogger('btw.boosty')
PAID={'subscribe','recurrent','donation_target','donation_post','donation_dialog','buy_post','buy_bundle'}
BAD={'refund','chargeback','cancelled','canceled','failed','hold','pending'}
SETTLED={'','paid','success','succeeded','completed','complete','settled','confirmed'}

class MailError(Exception):
    def __init__(self,status,message):
        super().__init__(message)
        self.status=status

def canonical(v): return json.dumps(v,ensure_ascii=False,sort_keys=True,separators=(',',':'))
def provider_id(value):
    if type(value) is int and value > 0:
        return str(value)
    if isinstance(value,str) and 0 < len(value) <= 153 and value.strip() == value and value.isprintable():
        return value
    return ''

def norm_email(v):
    v=str(v).strip().lower()
    if len(v)>254 or not re.fullmatch(r'[a-z0-9.!#$%&\x27*+/=?^_`{|}~-]+@[a-z0-9.-]+\.[a-z0-9-]+',v): raise ValueError('Некорректная почта')
    return v

def atomic(path:Path,value):
    path.parent.mkdir(parents=True,exist_ok=True)
    tmp=path.with_name('.'+path.name+'.'+secrets.token_hex(8))
    try:
        fd=os.open(tmp,os.O_WRONLY|os.O_CREAT|os.O_EXCL,0o600)
        with os.fdopen(fd,'w',encoding='utf-8')as f:
            f.write(canonical(value));f.flush();os.fsync(f.fileno())
        os.replace(tmp,path)
    finally:
        if tmp.exists():tmp.unlink()

def read_json(p,default=None):
    try:return json.loads(Path(p).read_text(encoding='utf-8'))
    except FileNotFoundError:return default

def money(v):
    try:
        n=decimal.Decimal(str(v))
        if not n.is_finite()or n<=0 or n>10000000 or n.as_tuple().exponent < -2:raise ValueError()
        return int(n*100)
    except(decimal.InvalidOperation,ValueError):raise ValueError('Неизвестная сумма платежа')

def boxes(kopecks,minimum=24900,unit=50000):
    # Integer HALF_UP: 990 -> 1000, 1990 -> 2000, 3990 -> 4000.
    return 0 if kopecks<minimum else max(1,(kopecks*2+unit)//(unit*2))

class Boosty:
    """Pinned internal owner API; schema changes become review, not fabricated grants."""
    API='https://api.boosty.to'
    def __init__(self,auth_path):self.path=Path(auth_path);self.tokens=read_json(self.path,{});self.unsaved=False
    def request(self,path,params=None,retry=True):
        if self.unsaved:atomic(self.path,self.tokens);self.unsaved=False
        if not self.tokens.get('access_token'):raise RuntimeError('Boosty credentials are not configured')
        url=self.API+path+('?' +urllib.parse.urlencode(params)if params else '')
        req=urllib.request.Request(url,headers={'User-Agent':'BTWBoosty/86','Accept':'application/json'})
        req.add_unredirected_header('Authorization','Bearer '+self.tokens['access_token'])
        try:
            with urllib.request.urlopen(req,timeout=20)as r:return json.load(r)
        except urllib.error.HTTPError as e:
            if e.code==401 and retry:self.refresh();return self.request(path,params,False)
            raise RuntimeError('Boosty HTTP '+str(e.code))from None
    def refresh(self):
        body=urllib.parse.urlencode({'device_id':self.tokens.get('device_id',''),'device_os':'web','grant_type':'refresh_token','refresh_token':self.tokens.get('refresh_token','')}).encode()
        req=urllib.request.Request(self.API+'/oauth/token/',data=body,headers={'Content-Type':'application/x-www-form-urlencoded','User-Agent':'BTWBoosty/86'})
        try:
            with urllib.request.urlopen(req,timeout=20)as r:data=json.load(r)
        except Exception:raise RuntimeError('Boosty token refresh failed')from None
        if not data.get('access_token')or not data.get('refresh_token'):raise RuntimeError('Unexpected Boosty token response')
        self.tokens.update(data);self.unsaved=True;atomic(self.path,self.tokens);self.unsaved=False # persist before any more requests
    def events(self,since):
        who=self.request('/v1/user/current')
        if who.get('blogUrl')!='btw-gaming':raise RuntimeError('Credentials do not own btw-gaming')
        offset=None;seen=set();total=0;until=int(time.time())
        for _ in range(100):
            q={'from':since,'to':until,'limit':100}
            if offset is not None:q['offset']=offset
            page=self.request('/v1/blog/stat/btw-gaming/events',q)
            rows=page.get('data');extra=page.get('extra',{})
            if not isinstance(rows,list) or not isinstance(extra,dict):raise RuntimeError('Unknown Boosty events envelope')
            yield from rows;total+=len(rows)
            nxt=extra.get('offset')
            if not rows or extra.get('isLast')is True or(total>=extra.get('total',10**12)):return
            if nxt is None or str(nxt)in seen:raise RuntimeError('Incomplete Boosty pagination')
            seen.add(str(nxt));offset=nxt
        raise RuntimeError('Boosty pagination exceeds 100 pages; narrow the initial period')

class Engine:
    def __init__(self,root:Path,send_mail=None,clock=time.time):
        self.root=Path(root);self.root.mkdir(parents=True,exist_ok=True);self.clock=clock
        policy=read_json(self.root/'rewards.json',{})
        minimum=policy.get('minimum_rub',249)
        if policy.get('schema',1)==1 and minimum==250 and policy.get('box_unit_rub',500)==500:minimum=249
        self.minimum=money(minimum);self.unit=money(policy.get('box_unit_rub',500))
        self.amount_basis=policy.get('amount_basis','gross');self.amount_currency=policy.get('amount_currency','RUB')
        if self.amount_basis not in ('gross','net'):raise ValueError('amount_basis: gross or net required')
        self.fee=decimal.Decimal(str(policy['fee_percent']))if policy.get('fee_percent')is not None else None
        if self.fee is not None and(not self.fee.is_finite()or not 0<=self.fee<100):raise ValueError('fee_percent must be in [0,100)')
        self.levels=read_json(Path(__file__).with_name('subscription_levels.json'),{})
        self.levels.update(policy.get('subscription_levels',{}))
        self.db=sqlite3.connect(self.root/'boosty.sqlite3',check_same_thread=False)
        self.db.row_factory=sqlite3.Row;self.db.execute('PRAGMA journal_mode=WAL');self.db.execute('PRAGMA synchronous=FULL')
        self.db.executescript('''
        CREATE TABLE IF NOT EXISTS links(character TEXT PRIMARY KEY,name TEXT NOT NULL,email TEXT NOT NULL,verified INTEGER NOT NULL);
        CREATE TABLE IF NOT EXISTS targets(email TEXT PRIMARY KEY,character TEXT NOT NULL);
        CREATE TABLE IF NOT EXISTS challenges(character TEXT PRIMARY KEY,email TEXT NOT NULL,hash TEXT NOT NULL,salt TEXT NOT NULL,expires INTEGER NOT NULL,attempts INTEGER NOT NULL,created INTEGER NOT NULL);
        CREATE TABLE IF NOT EXISTS requests(id TEXT PRIMARY KEY,body_hash TEXT NOT NULL,response TEXT NOT NULL,created INTEGER NOT NULL);
        CREATE TABLE IF NOT EXISTS payments(id TEXT PRIMARY KEY,user_id TEXT,email TEXT,username TEXT,amount INTEGER,created INTEGER,kind TEXT,state TEXT NOT NULL,character TEXT,boxes INTEGER NOT NULL,raw TEXT NOT NULL,reason TEXT);
        CREATE TABLE IF NOT EXISTS audit(id INTEGER PRIMARY KEY,at INTEGER NOT NULL,action TEXT NOT NULL,payment TEXT,detail TEXT);
        CREATE TABLE IF NOT EXISTS aliases(alias TEXT PRIMARY KEY,payment TEXT NOT NULL);
        CREATE TABLE IF NOT EXISTS settings(key TEXT PRIMARY KEY,value INTEGER NOT NULL);
        CREATE INDEX IF NOT EXISTS boosty_payment_wait ON payments(email,state);
        CREATE INDEX IF NOT EXISTS boosty_payment_live ON payments(character,created,id) WHERE state='queued';
        CREATE INDEX IF NOT EXISTS boosty_link_email ON links(email,character);
        CREATE INDEX IF NOT EXISTS boosty_audit_otp ON audit(action,detail,at);
        CREATE TRIGGER IF NOT EXISTS boosty_audit_allocation
        AFTER UPDATE OF state ON payments
        WHEN NEW.state='queued' AND OLD.state IN('waiting_link','waiting_target')
        BEGIN
            INSERT INTO audit(at,action,payment,detail)
            VALUES(CAST(strftime('%s','now') AS INTEGER),'allocated',NEW.id,NEW.character);
        END;
        ''');self.lock=threading.RLock();self.send_mail=send_mail or smtp_mail
        with self.db:
            fields={x['name']for x in self.query('PRAGMA table_info(payments)')}
            for name,kind in [('nominal','INTEGER'),('calc_basis','TEXT'),('currency','TEXT')]:
                if name not in fields:self.query('ALTER TABLE payments ADD COLUMN '+name+' '+kind)
            self.query("INSERT OR IGNORE INTO settings VALUES('activated',?)",(self.now(),))
            self.activated=self.query("SELECT value FROM settings WHERE key='activated'").fetchone()[0]
            waiting=self.query("""
                SELECT DISTINCT p.email FROM payments p JOIN links l ON l.email=p.email
                WHERE p.state IN ('waiting_link','waiting_target')
            """).fetchall()
            for row in waiting:
                self.allocate(row['email'])
    def now(self):return int(self.clock())
    def query(self,sql,args=()):return self.db.execute(sql,args)
    def audit(self,action,payment,detail=''):self.query('INSERT INTO audit(at,action,payment,detail)VALUES(?,?,?,?)',(self.now(),action,payment,detail))
    def reward_for(self,row,amount):
        if amount<=0:raise ValueError('Нет положительной оплаты')
        level=row.get('levelId');kind=row.get('eventType');currency=row.get('currency',self.amount_currency)
        if kind in ('subscribe','recurrent')and level is not None:
            tier=self.levels.get(str(level))
            if not tier:raise ValueError('Неизвестный уровень подписки: сверить levelId')
            nominal=money(tier['rub']);basis='subscription_level'
        else:
            if currency!='RUB':raise ValueError('Неизвестный курс: требуется RUB или подтверждённый уровень подписки')
            nominal=amount;basis=self.amount_basis
            if basis=='net':
                if self.fee is None:raise ValueError('Для суммы после комиссии задайте fee_percent; процент не угадывается')
                nominal=int((decimal.Decimal(amount)*100/(100-self.fee)).quantize(decimal.Decimal('1'),rounding=decimal.ROUND_HALF_UP))
        count=boxes(nominal,self.minimum,self.unit)
        if not count:raise ValueError('Сумма ниже минимальной цены награды')
        if count>20000:raise ValueError('Превышен лимит 20000 шкатулок')
        return count,nominal,basis,currency
    def pricing(self):
        tariffs=sorted({money(t['rub'])for t in self.levels.values()})
        label=', '.join(f'{n//100} руб. - {boxes(n,self.minimum,self.unit)}'for n in tariffs)
        return dict(minimumRub=self.minimum/100,unitRub=self.unit/100,label=label,rounding='nearest',amountBasis=self.amount_basis)
    def import_event(self,row):
        """Only the authenticated OWNER poller calls this method, never client IPC/HTTP."""
        if not isinstance(row,dict):raise ValueError('Invalid income row')
        raw=canonical(row);user=row.get('user');kind=str(row.get('eventType',''));reason=''
        if not isinstance(user,dict):user={}
        status=str(row.get('status','')).lower().strip()
        # Prefer a provider payment id. Composite subscription events stay visible
        # for owner review when the provider does not expose a stable receipt id.
        ident=next((value for field in ('transactionId','paymentId','id')
                    if (value:=provider_id(row.get(field)))),None)
        key='boosty:'+ident if ident is not None else 'review:'+hashlib.sha256(raw.encode()).hexdigest()
        try:email=norm_email(user.get('email',''))
        except ValueError:email='';reason='В доходе Boosty отсутствует почта плательщика'
        try:amount=money(row.get('amount'))
        except ValueError:amount=0;reason='Нет положительной подтверждённой суммы'
        created=row.get('createdAt');uid=provider_id(user.get('id'))
        if type(created) not in (int,float) or created<=0 or created>self.now()+300 or not math.isfinite(created):
            reason='Неизвестная дата платежа';created=0
        if not uid:reason='Нет ID пользователя Boosty'
        if kind not in PAID:reason='Неизвестный или неоплаченный тип события: '+kind
        if status not in SETTLED:reason='Статус платежа требует проверки'
        if ident is None:reason='Нет постоянного ID платежа: подтвердите чек в кабинете автора'
        count=0;nominal=None;basis='review';currency=row.get('currency',self.amount_currency)
        try:count,nominal,basis,currency=self.reward_for(row,amount)
        except ValueError as e:reason=str(e)
        if created<self.activated:reason='Платёж до включения новой выдачи: сверить старые награды'
        if not isinstance(currency,str):currency='';reason='Неизвестный формат валюты'
        state='review'if reason else'waiting_link'
        with self.lock,self.db:
            alias=self.query('SELECT payment FROM aliases WHERE alias=?',(key,)).fetchone()
            if alias:key=alias[0]
            old=self.query('SELECT * FROM payments WHERE id=?',(key,)).fetchone()
            if old:
                if status not in SETTLED:
                    if old['state'] not in ('review_delivered','review_dispatched','revoked'):
                        if old['state'] in ('queued','delivered'):
                            state='review_dispatched' if old['state']=='queued' else 'review_delivered'
                        else:
                            state='revoked' if status in BAD and status not in ('pending','hold') else 'review'
                        statusReason='Статус платежа требует проверки'
                        self.query("UPDATE payments SET state=?,reason=?,raw=? WHERE id=?",(state,statusReason,raw,key))
                        if old['state']!=state:self.audit('payment_review',key,state)
                elif any(old[k]!=v for k,v in [('user_id',uid),('email',email),('amount',amount),('created',int(created))]):
                    state={'delivered':'review_delivered','queued':'review_dispatched'}.get(old['state'],old['state'])
                    if state in ('waiting_link','waiting_target','review'):state='review'
                    self.query("UPDATE payments SET state=?,reason='Изменились реквизиты платежа' WHERE id=?",(state,key))
                elif not reason and ident is not None and (old['state']in ('waiting_link','waiting_target')or
                    (old['state']=='review'and old['reason'] in ('Сумма ниже минимальной цены награды','Статус платежа требует проверки'))):
                    # These states were never published as grants. Queued/delivered
                    # receipts cannot be repriced: the game may have saved them.
                    self.query("UPDATE payments SET boxes=?,nominal=?,calc_basis=?,currency=?,state='waiting_link',reason='',raw=? WHERE id=?",
                               (count,nominal,basis,currency,raw,key))
                    self.allocate(email)
                elif reason and old['state']=='review':
                    self.query("UPDATE payments SET raw=?,reason=? WHERE id=?",(raw,reason,key))
                return key
            self.query('INSERT INTO payments(id,user_id,email,username,amount,created,kind,state,character,boxes,raw,reason)VALUES(?,?,?,?,?,?,?,?,?,?,?,?)',(key,uid,email,str(user.get('name','')),amount,int(created),kind,state,None,count,raw,reason))
            self.query('UPDATE payments SET nominal=?,calc_basis=?,currency=?WHERE id=?',(nominal,basis,currency,key))
            self.audit('income_seen',key)
            if not reason:self.allocate(email)
        return key
    def allocate(self,email):
        # The selected character must still own a verified link to this payer.
        # Reserve the recipient once; subsequent selection affects new payments.
        self.query("""
            WITH chosen AS (
                SELECT target.character
                FROM targets AS target JOIN links AS link
                ON link.character=target.character AND link.email=target.email
                WHERE target.email=:email
            ), recipient AS (
                SELECT character FROM chosen
                UNION ALL
                SELECT MIN(character) FROM links WHERE email=:email
                HAVING COUNT(*)=1 AND NOT EXISTS(SELECT 1 FROM chosen)
            )
            UPDATE payments
            SET character=(SELECT character FROM recipient),
                state=CASE
                    WHEN EXISTS(SELECT 1 FROM recipient) THEN 'queued'
                    WHEN EXISTS(SELECT 1 FROM links WHERE email=:email) THEN 'waiting_target'
                    ELSE 'waiting_link'
                END
            WHERE email=:email AND state IN('waiting_link','waiting_target')
        """,{'email':email})
    def status(self,character):
        link=self.query('SELECT * FROM links WHERE character=?',(character,)).fetchone()
        if not link:return {'state':'unlinked','message':'Привяжите почту Boosty через игру.','pricing':self.pricing()}
        names=[dict(x)for x in self.query('SELECT character,name FROM links WHERE email=?ORDER BY name',(link['email'],))]
        target=self.query('SELECT t.character FROM targets t JOIN links l ON l.character=t.character AND l.email=t.email WHERE t.email=?',(link['email'],)).fetchone()
        recipient=target[0] if target else names[0]['character'] if len(names)==1 else ''
        pending=self.query("SELECT COUNT(*) FROM payments WHERE email=? AND state IN ('waiting_target','queued')",(link['email'],)).fetchone()[0]
        return {'state':'linked','pricing':self.pricing(),'email':link['email'],'characters':names,'target':recipient,
                'pendingPayments':pending,'message':'Выберите персонажа для следующих выплат.'}
    def request(self,r):
        rid=r.get('id');character=r.get('character');name=r.get('name');action=r.get('action')
        if r.get('expires',self.now()+1)<self.now():raise ValueError('Expired request')
        if not isinstance(rid,str)or not re.fullmatch('[a-zA-Z0-9:_-]{12,180}',rid)or not isinstance(character,str)or not character or len(character)>255:raise ValueError('Invalid game request')
        digest=hashlib.sha256(canonical(r).encode()).hexdigest()
        with self.lock,self.db:
            old=self.query('SELECT * FROM requests WHERE id=?',(rid,)).fetchone()
            if old:
                if old['body_hash']!=digest:raise ValueError('Reused request id')
                return json.loads(old['response'])
            result={'id':rid,'character':character,'ok':True,'action':action}
            try:
                if action=='begin':
                    email=norm_email(r.get('email',''));last=self.query('SELECT created FROM challenges WHERE character=?',(character,)).fetchone()
                    if last and self.now()-last[0]<60:raise ValueError('Новый код можно запросить через минуту.')
                    # Global email throttling prevents many characters spamming one address.
                    email_hash=hashlib.sha256(email.encode()).hexdigest()
                    n=self.query("SELECT COUNT(*) FROM audit WHERE action='otp_sent'AND detail=?AND at>?",(email_hash,self.now()-3600)).fetchone()[0]
                    if n>=5:raise ValueError('Слишком много запросов кода на эту почту.')
                    code=f'{secrets.randbelow(1000000):06d}';salt=secrets.token_hex(16);hashed=hashlib.sha256((salt+code).encode()).hexdigest()
                    self.send_mail(email,code);self.audit('otp_sent',None,email_hash) # never sent in a game response or written in cleartext
                    self.query('INSERT OR REPLACE INTO challenges VALUES(?,?,?,?,?,?,?)',(character,email,hashed,salt,self.now()+600,0,self.now()))
                    result['state']='code_sent';result['message']='Код отправлен на почту. Введите его в игре (10 минут).'
                elif action=='verify':
                    c=self.query('SELECT * FROM challenges WHERE character=?',(character,)).fetchone()
                    if not c or c['expires']<self.now()or c['attempts']>=5:raise ValueError('Код истёк. Запросите новый.')
                    self.query('UPDATE challenges SET attempts=attempts+1 WHERE character=?',(character,))
                    if not hmac.compare_digest(c['hash'],hashlib.sha256((c['salt']+str(r.get('code',''))).encode()).hexdigest()):raise ValueError('Неверный код.')
                    oldlink=self.query('SELECT email FROM links WHERE character=?',(character,)).fetchone()
                    if oldlink and oldlink[0]!=c['email']:
                        self.query('DELETE FROM targets WHERE email=?AND character=?',(oldlink[0],character))
                    self.query('INSERT OR REPLACE INTO links VALUES(?,?,?,?)',(character,str(name or character),c['email'],self.now()))
                    self.query('DELETE FROM challenges WHERE character=?',(character,));self.audit('email_verified',None,character)
                    if oldlink and oldlink[0]!=c['email']:self.allocate(oldlink[0])
                    self.allocate(c['email']);result.update(self.status(character))
                elif action=='select':
                    link=self.query('SELECT email FROM links WHERE character=?',(character,)).fetchone();target=r.get('target')
                    owned=link and self.query('SELECT character FROM links WHERE character=?AND email=?',(target,link[0])).fetchone()
                    if not owned:raise ValueError('Персонаж не связан с вашей подтверждённой почтой.')
                    self.query('INSERT OR REPLACE INTO targets VALUES(?,?)',(link[0],target));self.allocate(link[0]);result.update(self.status(character))
                elif action=='status':result.update(self.status(character))
                elif action=='ack':
                    p=self.query('SELECT * FROM payments WHERE id=?',(r.get('payment'),)).fetchone()
                    if p and p['character']==character and p['state'] in ('queued','review_dispatched'):
                        state='delivered' if p['state']=='queued' else 'review_delivered'
                        self.query("UPDATE payments SET state=? WHERE id=?",(state,p['id']))
                        self.audit(state,p['id'],character)
                else:raise ValueError('Неизвестный запрос')
            except MailError as e:
                result.update(ok=False,state='mail_error',mailStatus=e.status,message=str(e))
                LOG.warning('Boosty verification mail failed (%s)',e.status)
            except ValueError as e:result.update(ok=False,message=str(e))
            # Cache the outcome of this attempt. A deliberate retry uses a new request.
            self.query('INSERT INTO requests VALUES(?,?,?,?)',(rid,digest,canonical(result),self.now()))
            return result
    def snapshot(self,responses,online=None):
        characters=sorted({name for name in (online or ()) if isinstance(name,str) and name and len(name)<=255})
        eligible=[]
        with self.lock:
            for at in range(0,len(characters),500):
                names=characters[at:at+500]
                slots=','.join('?' for _ in names)
                eligible.extend(self.query(f"""
                    SELECT id,character,boxes,created FROM payments
                    WHERE state='queued' AND character IN ({slots})
                    ORDER BY created,id LIMIT 500
                """,names))
        eligible.sort(key=lambda row:(row['created'] or 0,row['id']))
        grants=[{'id':row['id'],'character':row['character'],'count':row['boxes'],'refId':'gift'}
                for row in eligible[:500]]
        return {'schema':86,'responses':responses,'grants':grants,'updated':self.now()}
    def review(self,payment,receipt):
        # Only an owner, after comparing the actual receipt in Boosty's dashboard.
        if not re.fullmatch(r'[a-zA-Z0-9._:-]{2,153}',receipt):raise ValueError('Нужен настоящий ID чека Boosty')
        with self.lock,self.db:
            p=self.query("SELECT * FROM payments WHERE id=?AND state='review'",(payment,)).fetchone()
            if not p or not p['email']or not p['user_id']or not p['created']:raise ValueError('Недостаточно данных платежа')
            row=json.loads(p['raw'])
            payer=row.get('user')
            if not isinstance(payer,dict) or not provider_id(payer.get('id')) or row.get('eventType')not in PAID or str(row.get('status','')).lower().strip()not in SETTLED:
                raise ValueError('Платёж не подлежит выдаче')
            count,nominal,basis,currency=self.reward_for(row,p['amount'])
            key='boosty:'+receipt
            if payment!=key and self.query('SELECT 1 FROM payments WHERE id=?',(key,)).fetchone():raise ValueError('Этот чек уже существует')
            self.query("UPDATE payments SET id=?,state='waiting_link',reason='',boxes=?,nominal=?,calc_basis=?,currency=? WHERE id=?",(key,count,nominal,basis,currency,payment))
            if key!=payment:self.query('INSERT OR REPLACE INTO aliases VALUES(?,?)',(payment,key))
            self.audit('owner_receipt_confirmed',key,payment);self.allocate(p['email'])
    def dashboard(self,offset=0,limit=500):
        offset=max(0,int(offset));limit=max(1,min(500,int(limit)))
        with self.lock:
            total=self.query('SELECT COUNT(*)FROM payments').fetchone()[0]
            return {'offset':offset,'total':total,'more':offset+limit<total,'payments':[dict(p)for p in self.query('SELECT id,user_id,email,username,amount,nominal,calc_basis,currency,created,kind,state,character,boxes,reason FROM payments ORDER BY created DESC,id DESC LIMIT ? OFFSET ?',(limit,offset))], 'links':[dict(p)for p in self.query('SELECT * FROM links')], 'notice':'Если персонаж не закреплён, привяжите почту и выберите его через Boosty в игре.'}

def smtp_settings():
    host=os.environ.get('BTW_SMTP_HOST','').strip()
    sender=os.environ.get('BTW_SMTP_FROM','').strip()
    user=os.environ.get('BTW_SMTP_USER','')
    password=os.environ.get('BTW_SMTP_PASSWORD','')
    port_value=os.environ.get('BTW_SMTP_PORT','').strip()
    mode=os.environ.get('BTW_SMTP_SECURITY','').strip().lower()
    mode=mode or ('ssl' if port_value=='465' else 'starttls')
    try:
        port=int(port_value or ('465' if mode=='ssl' else '587'))
    except ValueError:
        port=0
    if not host or not sender or mode not in ('ssl','starttls') or not 1<=port<=65535 or bool(user)!=bool(password):
        raise MailError('configuration','На игровом сервере требуется настройка отправки писем Boosty.')
    return host,port,sender,user,password,mode

def smtp_mail(address,code):
    host,port,sender,user,password,mode=smtp_settings()
    msg=email.message.EmailMessage()
    try:
        msg['From']=sender
        msg['To']=address
        msg['Subject']='Morrowind BTW — подтверждение почты Boosty'
    except ValueError:
        raise MailError('configuration','На игровом сервере требуется настройка адреса отправителя.') from None
    msg.set_content('Код привязки почты к персонажу BTW: '+code+'\nДействует 10 минут. Если вы не запрашивали привязку, проигнорируйте письмо.')
    context=ssl.create_default_context()
    try:
        connection=(smtplib.SMTP_SSL(host,port,timeout=15,context=context) if mode=='ssl'
                    else smtplib.SMTP(host,port,timeout=15))
        try:
            if mode=='starttls':connection.starttls(context=context)
            if user:connection.login(user,password)
            if connection.send_message(msg):
                raise MailError('recipient','Почтовый сервер отклонил адрес. Проверьте его и запросите код снова.')
        finally:
            # The DATA reply decides acceptance. A lost QUIT must not undo it.
            with contextlib.suppress(OSError):
                connection.close()
    except smtplib.SMTPAuthenticationError:
        raise MailError('authentication','Почтовый сервер отклонил вход службы Boosty. Сообщите администратору.') from None
    except smtplib.SMTPRecipientsRefused:
        raise MailError('recipient','Почтовый сервер отклонил адрес. Проверьте его и запросите код снова.') from None
    except (ssl.SSLError,smtplib.SMTPNotSupportedError):
        raise MailError('tls','Почтовый сервер не подтвердил защищённое соединение. Сообщите администратору.') from None
    except (OSError,smtplib.SMTPException):
        raise MailError('transport','Почтовый сервер не подтвердил отправку. Запросите код повторно.') from None

def reconcile_income(engine,api,since):
    # Complete pagination before importing. Spill long histories to private
    # temporary storage so the daemon retains only one decoded page in memory.
    seen=rejected=0
    with tempfile.SpooledTemporaryFile(max_size=512*1024,mode='w+t',encoding='utf-8') as spool:
        for row in api.events(since):
            spool.write(canonical(row)+'\n')
            seen+=1
        spool.seek(0)
        for line in spool:
            try:engine.import_event(json.loads(line))
            except ValueError:rejected+=1
    return seen,rejected

def health_status(health,now):
    data=health.copy()
    sync=data.get('lastSync')
    echo=data.get('gameEcho')
    data['gameRoundTrip']=type(echo) is int and 0<=now-echo<=180
    data['ready']=bool(data.get('provider')=='connected' and type(sync) is int and 0<=now-sync<=300
                       and data.get('smtpConfigured') and data['gameRoundTrip'])
    return data

def tick(engine,bridge,previous=None,health=None):
    response_path=bridge/'responses.json'
    try:req=read_json(bridge/'requests.json',{'requests':[]})
    except (json.JSONDecodeError,OSError):return previous # game writer may be replacing its queue
    if not isinstance(req,dict) or req.get('schema',86)!=86:return previous
    responses=[]
    rows=req.get('requests')or[]
    if not isinstance(rows,list):return previous
    if health is not None and req.get('schema')==86:
        echo=req.get('backendSeen')
        if type(echo) is int and 0<echo<=engine.now():health['gameEcho']=echo
    def process(r):
        try:
            response=engine.request(r)
            responses.append(response)
            if health is not None and response.get('action')=='begin':
                if response.get('state')=='code_sent':health['smtpStatus']='accepted'
                elif response.get('state')=='mail_error':health['smtpStatus']=response['mailStatus']
        except Exception as e:
            LOG.error('Game request deferred (%s)',type(e).__name__)
            # Do not cache a success or acknowledge a payment after errors.
            # Return a bounded, non-sensitive failure to an open game dialog.
            if isinstance(r,dict) and isinstance(r.get('id'),str) and isinstance(r.get('character'),str) and r.get('action') in ('status','select','begin','verify'):
                responses.append({'id':r['id'],'character':r['character'],'action':r['action'],
                                  'ok':False,'message':'Boosty временно недоступен. Повторите запрос.'})
    online=req.get('online')
    def publish(old):
        result=engine.snapshot(list(responses),online if isinstance(online,list)else [])
        if old and old['responses']==result['responses'] and old['grants']==result['grants'] \
            and result['updated']-old['updated']<60 and response_path.is_file():
            return old
        atomic(response_path,result)
        return result
    mail=[]
    for r in rows[:100]:
        if isinstance(r,dict) and r.get('action')=='begin':mail.append(r)
        else:process(r)
    if mail:
        # A slow SMTP call must not hold already computed recipient/status
        # replies or grants in memory. Publish them before sending at most one
        # new/cached email challenge per bridge tick.
        previous=publish(previous)
        process(mail[0])
    return publish(previous)

class Handler(http.server.BaseHTTPRequestHandler):
    def log_message(self,*a):pass
    def auth(self):return hmac.compare_digest(self.headers.get('Authorization',''),'Bearer '+self.server.key)
    def send(self,status,value,mime='application/json'):
        body=(value if isinstance(value,str)else canonical(value)).encode();self.send_response(status);self.send_header('Content-Type',mime+'; charset=utf-8');self.send_header('Cache-Control','no-store');self.send_header('X-Content-Type-Options','nosniff');self.end_headers();self.wfile.write(body)
    def do_GET(self):
        if self.path=='/':return self.send(200,(Path(__file__).with_name('dashboard.html')).read_text(),'text/html')
        if not self.auth():return self.send(401,{'error':'Авторизация владельца обязательна'})
        parsed=urllib.parse.urlsplit(self.path)
        if parsed.path=='/api/health':return self.send(200,health_status(getattr(self.server,'health',{}),int(time.time())))
        if parsed.path=='/api/income':
            try:offset=int(urllib.parse.parse_qs(parsed.query).get('offset',['0'])[0])
            except ValueError:return self.send(400,{'error':'Invalid offset'})
            if not 0<=offset<=100000000:return self.send(400,{'error':'Invalid offset'})
            data=self.server.engine.dashboard(offset);data['health']=health_status(getattr(self.server,'health',{}),int(time.time()));return self.send(200,data)
        self.send(404,{})
    def do_POST(self):
        if not self.auth():return self.send(401,{})
        if self.path!='/api/confirm':return self.send(404,{})
        try:
            n=int(self.headers.get('Content-Length','0'))
            if not 0<n<=4096:raise ValueError('Invalid request length')
            value=json.loads(self.rfile.read(n));self.server.engine.review(value['payment'],value['receipt']);self.send(200,{'ok':True})
        except(ValueError,KeyError,TypeError):self.send(400,{'error':'Проверьте платёж и уникальный ID чека'})

def check_local(private_dir,port):
    key=read_json(private_dir/'admin.json',{}).get('token')
    if not isinstance(key,str) or len(key)<32:raise ValueError('Локальный ключ кабинета недоступен')
    with contextlib.closing(http.client.HTTPConnection('127.0.0.1',port,timeout=5)) as conn:
        conn.request('GET','/api/health',headers={'Authorization':'Bearer '+key})
        response=conn.getresponse()
        if response.status!=200:raise ValueError('Код HTTP '+str(response.status))
        data=json.loads(response.read(8192))
    return {field:data.get(field) for field in
            ('provider','lastSync','rows','rejected','smtpConfigured','smtpStatus','gameEcho','gameRoundTrip','ready')}

def main():
    ap=argparse.ArgumentParser();ap.add_argument('--server-root',type=Path);ap.add_argument('--private-dir',type=Path,required=True);ap.add_argument('--port',type=int,default=8786);ap.add_argument('--configure',action='store_true');ap.add_argument('--import-auth',type=Path);ap.add_argument('--once',action='store_true');ap.add_argument('--check',action='store_true',help='Read daemon health on loopback');args=ap.parse_args()
    if args.check:
        if args.configure or args.import_auth or args.once:ap.error('--check is read-only')
        try:data=check_local(args.private_dir,args.port)
        except (ValueError,OSError,http.client.HTTPException) as e:raise SystemExit('Состояние бэкенда недоступно ('+type(e).__name__+')') from None
        print(canonical(data));raise SystemExit(0 if data['ready'] else 2)
    if not args.server_root:ap.error('--server-root is required')
    os.umask(0o077);args.private_dir.mkdir(parents=True,exist_ok=True);os.chmod(args.private_dir,0o700)
    # Exclude a running daemon BEFORE changing a rotating session.
    lock_file=(args.private_dir/'daemon.lock').open('a+')
    if os.name=='posix':
        import fcntl
        try:fcntl.flock(lock_file,fcntl.LOCK_EX|fcntl.LOCK_NB)
        except BlockingIOError:raise SystemExit('Остановите btw-boosty перед настройкой: backend уже работает')
    elif os.name=='nt':
        import msvcrt
        lock_file.seek(0);lock_file.write('0');lock_file.flush();lock_file.seek(0)
        try:msvcrt.locking(lock_file.fileno(),msvcrt.LK_NBLCK,1)
        except OSError:raise SystemExit('Backend уже работает: остановите его перед настройкой')
    else:raise SystemExit('Unsupported operating system')
    if args.configure or args.import_auth:
        auth=read_json(args.import_auth)if args.import_auth else {k:getpass.getpass(k+': ')for k in ['access_token','refresh_token','device_id']}
        required=['access_token','refresh_token','device_id']
        if not isinstance(auth,dict)or any(not isinstance(auth.get(k),str)or not 1<=len(auth[k])<=4096 for k in required):raise SystemExit('Нужны access_token, refresh_token и device_id из вашей авторской сессии')
        atomic(args.private_dir/'auth.json',{k:auth[k]for k in required})
        admin=read_json(args.private_dir/'admin.json',{})
        if not isinstance(admin.get('token'),str)or len(admin['token'])<32:atomic(args.private_dir/'admin.json',{'token':secrets.token_urlsafe(32)})
        print('Сессия сохранена. Код доступа к кабинету — в admin.json; действующий код сохранён.');return
    key=read_json(args.private_dir/'admin.json',{}).get('token')
    if not key or len(key)<32:raise SystemExit('Сначала выполните --configure или --import-auth')
    root=args.server_root.resolve();bridge=root/'data/custom/btw_boosty86';bridge.mkdir(parents=True,exist_ok=True);os.chmod(bridge,0o700)
    engine=Engine(args.private_dir);api=Boosty(args.private_dir/'auth.json')
    try:
        smtp_settings()
        smtp_configured=True
    except MailError as error:
        smtp_configured=False
        LOG.warning('Boosty verification mail unavailable (%s)',error.status)
    server=http.server.ThreadingHTTPServer(('127.0.0.1',args.port),Handler);server.engine=engine;server.key=key;server.health={'provider':'starting','lastSync':None,'gameEcho':None,'rows':0,'rejected':0,'message':'','smtpConfigured':smtp_configured,'smtpStatus':'untested' if smtp_configured else 'configuration'}
    threading.Thread(target=server.serve_forever,daemon=True).start()
    stop_event=threading.Event()
    def poll():
        backoff=120
        while not stop_event.is_set():
            try:
                rows,rejected=reconcile_income(engine,api,int(time.time())-90*86400)
                backoff=120
                server.health.update(provider='partial' if rejected else 'connected',lastSync=int(time.time()),rows=rows,rejected=rejected,message='')
                LOG.info('Boosty income reconciled: %d rows, %d unreadable',rows,rejected)
            except Exception as e:
                reason=str(e)if isinstance(e,RuntimeError)else type(e).__name__
                server.health.update(provider='error',message=reason);LOG.error('Boosty reconciliation deferred (%s)',reason);backoff=min(1800,backoff*2)
            stop_event.wait(backoff)
    stop=args.private_dir/'stop.request'
    stop.unlink(missing_ok=True)
    poll_thread=threading.Thread(target=poll,daemon=True)
    if not args.once:poll_thread.start()
    previous=None
    while True:
        try:previous=tick(engine,bridge,previous,server.health)
        except OSError as error:LOG.error('Game IPC unavailable (%s)',type(error).__name__)
        if args.once or stop.exists():break
        time.sleep(2)
    stop_event.set();server.shutdown();server.server_close()
    if poll_thread.is_alive():poll_thread.join(timeout=25)
    if not poll_thread.is_alive():engine.db.close()

if __name__=='__main__':logging.basicConfig(level=logging.INFO);main()
