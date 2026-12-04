"""Temporary SQLite/IPC fixtures; no real providers, email or money."""
import json
import tempfile
from pathlib import Path

from test_boosty_recovery192 import service


def main():
    with tempfile.TemporaryDirectory(prefix='btw-boosty-226-') as tmp:
        root=Path(tmp);bridge=root/'bridge';bridge.mkdir()
        now=1900000000
        mail_calls=[]
        def mail(address,code):
            # Selection response must already be readable, even during SMTP.
            snapshot=json.loads((bridge/'responses.json').read_text())
            assert any(r.get('action')=='select' and r['ok'] for r in snapshot['responses'])
            mail_calls.append((address,len(code)))
        engine=service.Engine(root/'private',send_mail=mail,clock=lambda:now)
        try:
            with engine.db:
                engine.db.executemany('INSERT INTO links VALUES(?,?,?,?)',[
                    ('a.json','A','test@example.invalid',now),
                    ('b.json','B','test@example.invalid',now)])
            req={'id':'game86:fixture:selection','character':'a.json','name':'A','action':'select','target':'b.json'}
            begin={'id':'game86:fixture:email','character':'c.json','name':'C','action':'begin','email':'other@example.invalid'}
            other={'id':'game86:fixture:email2','character':'d.json','name':'D','action':'begin','email':'other2@example.invalid'}
            service.atomic(bridge/'requests.json',{'schema':86,'requests':[begin,other,req],'online':['b.json']})
            result=service.tick(engine,bridge)
            assert [r['action'] for r in result['responses']]==['select','begin']
            assert result['responses'][0]['target']=='b.json' and mail_calls==[('other@example.invalid',6)]
            real_request=engine.request
            engine.request=lambda _r: (_ for _ in ()).throw(OSError('fixture transient'))
            service.atomic(bridge/'requests.json',{'schema':86,'requests':[req]})
            error=service.tick(engine,bridge)['responses'][0]
            assert not error['ok'] and error['id']==req['id']
            engine.request=real_request
            assert service.tick(engine,bridge)['responses'][0]['target']=='b.json'
        finally:
            engine.db.close()
    print('PASS recipient response before mail, bounded email processing and explicit transient error')


if __name__=='__main__':
    main()
