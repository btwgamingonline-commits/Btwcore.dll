"""Run actual Lua shop + auction and the Python/SQLite backend with synthetic receipts."""
import http.server
import importlib
import json
import subprocess
import sys
import tempfile
import threading
import time
from pathlib import Path
from test_boosty_recovery192 import service, ROOT

def run(runtime, folder):
    now=int(time.time());data=folder/"game";private=folder/"private"
    for d in ("custom/btw_boosty86","custom/MarketPlace","player"):
        (data/d).mkdir(parents=True)
    service.atomic(data/"custom/quests_items.json",[{"refId":"fixture_quest"}])
    codes={}
    engine=service.Engine(private,send_mail=codes.__setitem__,clock=lambda:now)
    bridge=data/"custom/btw_boosty86"
    health=dict(provider="connected",lastSync=now,smtpConfigured=True)
    def backend(): return service.tick(engine,bridge,health=health)
    def restart():
        lua=importlib.import_module("lupa."+runtime).LuaRuntime(unpack_returned_tuples=True)
        return lua.execute((ROOT/"tests/boosty_game210.lua").read_text(),str(ROOT),str(data),now)
    game=restart()
    def command(op,*args): return json.loads(game(now,op,*args))
    def amount(s,ref): return sum(i["count"] for i in s["inventory"] if i["refId"]==ref)
    token="a"*64;email="btw-test@example.invalid"
    try:
        assert "Проверить покупки" in command("open",token)["menu"]["buttons"]
        assert "[[BTWSHOP:OPEN:"+token+"]]" in "".join(command("gui",25180,0)["messages"])
        assert not backend()["grants"]
        now+=3;backend();command("tick");backend()
        assert service.health_status(health,now)["gameRoundTrip"]
        command("open",token);backend();assert "Привязать" in command("tick")["menu"]["buttons"]
        assert command("gui",25180,1)["menu"]["id"]==25181
        command("gui",25181,email);backend()
        assert command("tick")["menu"]["id"]==25182 and len(codes[email])==6
        command("gui",25182,codes[email]);backend();assert email in command("tick")["menu"]["text"]
        assert command("gui",25180,0)["menu"]["id"]==25183
        command("gui",25183,0);backend();assert "Fixture" in command("tick")["menu"]["text"]
        assert "[[BTWSHOP:OPEN:"+token+"]]" in "".join(command("gui",25180,3)["messages"])
        purchase=dict(eventType="recurrent",id="test-210",createdAt=now,status="paid",currency="RUB",amount=990,levelId=2977569,user={"email":email,"id":42})
        bad=engine.import_event(dict(purchase,id="empty-payer",user={"email":email,"id":None}))
        assert engine.query("SELECT state FROM payments WHERE id=?",(bad,)).fetchone()[0]=="review"
        class Incomplete:
            def events(self,since):
                yield purchase
                raise RuntimeError("incomplete fixture page")
        try:service.reconcile_income(engine,Incomplete(),0)
        except RuntimeError:pass
        else:raise AssertionError("incomplete pagination accepted")
        assert not engine.snapshot([],["fixture.json"])["grants"]
        class Complete:
            def events(self,since):
                yield purchase;yield purchase;yield None
        assert service.reconcile_income(engine,Complete(),0)==(3,1)
        assert len(backend()["grants"])==1
        first=command("tick")
        assert amount(first,"gift_01")==2 and len(first["items"])==2 and first["receipts"]["boosty86|payment:boosty:test-210"]
        assert amount(command("tick"),"gift_01")==2
        game=restart();now+=4;command("fence");backend()
        assert amount(command("tick"),"gift_01")==2
        assert not backend()["grants"]
        assert engine.query("SELECT state FROM payments WHERE id='boosty:test-210'").fetchone()[0]=="delivered"
        assert command("gift")["menu"]["id"]==25184
        opened=command("gui",25184,0)
        assert amount(opened,"gift_01")==1 and all(5<=amount(opened,r)<=8 for r in ("gold_001","clas_pieces","w_wave_orb","arm_orb","aaa_nerevar_fallen_39_2"))
        assert amount(command("gui",25184,0),"gift_01")==1
        srv=http.server.ThreadingHTTPServer(("127.0.0.1",0),service.Handler)
        srv.key="x"*48;srv.health=dict(health,lastSync=int(time.time()),gameEcho=int(time.time()))
        service.atomic(private/"admin.json",{"token":srv.key})
        worker=threading.Thread(target=srv.serve_forever,daemon=True);worker.start()
        try:
            args=[sys.executable,str(ROOT/"backend/boosty86/service.py"),"--private-dir",str(private),"--port",str(srv.server_port),"--check"]
            result=subprocess.run(args,capture_output=True,text=True)
            assert result.returncode==0 and json.loads(result.stdout)["ready"] and email not in result.stdout and srv.key not in result.stdout
            srv.health.update(provider="error")
            assert subprocess.run(args,capture_output=True).returncode==2
            assert not service.health_status(health,now+181)["gameRoundTrip"]
        finally:srv.shutdown();worker.join();srv.server_close()
    finally:engine.db.close()

if __name__=="__main__":
    for runtime in ("lua51","luajit21"):
        with tempfile.TemporaryDirectory() as temp:run(runtime,Path(temp))
        print("PASS",runtime,"site with/without backend, link, selection, duplicate receipt, persistent inventory, restart before ACK, five resources, owner health")
