import importlib.util
import json
from pathlib import Path
import tempfile
import threading
import time
import unittest
from urllib.request import urlopen
from urllib.parse import urlencode

spec=importlib.util.spec_from_file_location("service",Path(__file__).parents[3]/"server/nameguard_service/name_service.py")
service=importlib.util.module_from_spec(spec);spec.loader.exec_module(service)

class Tests(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory();self.root=Path(self.tmp.name);(self.root/"player").mkdir()
        self.index=service.Index(self.root)
    def tearDown(self):self.tmp.cleanup()
    def put(self,name):(self.root/"player"/name).write_text("KEEP_ORIGINAL",encoding="utf-8")
    def test_russian_english_and_yo(self):
        for n in ["Арранус.json","ALICE.json","Ёж.json"]:self.put(n)
        for n in ["арраНус","aLiCe","ёЖ"]:self.assertEqual(self.index.query(n),"EXISTS")
        self.assertEqual(self.index.query("Еж"),"FREE")
        self.assertEqual((self.root/"player/Арранус.json").read_text(),"KEEP_ORIGINAL")
    def test_canonical_existing_spelling(self):
        self.put("Арранус.json")
        for name in ("аррАнус", "АРРАНУС", "Арранус"):
            self.assertEqual(self.index.lookup(name), ("EXISTS", "Арранус"))
        self.assertEqual(self.index.lookup("New"), ("FREE", None))
    def test_conflict(self):
        self.put("Арранус.json");self.put("арранус.json")
        self.assertEqual(self.index.query("АРРАНУС"),"CONFLICT")
    def test_backup_only_occupied(self):
        self.put("Арранус.json.btw-backup")
        self.assertEqual(self.index.query("арраНус"),"EXISTS")
        doc=json.loads(self.index.output.read_text());self.assertEqual(doc["entries"]["арранус"],"Арранус.json")
    def test_create_detected_and_removed_not_stuck(self):
        self.assertEqual(self.index.query("New"),"FREE");self.put("nEW.json")
        self.assertEqual(self.index.query("New"),"EXISTS")
    def test_bad_names(self):
        for n in ["", " leading", "x ","../evil","con","LPT1","x\0y","x\ny","А"*32,"😀"]:
            self.assertEqual(self.index.query(n),"INVALID",n)
        self.assertEqual(self.index.query("Я"*31),"FREE")
    def test_unchanged_directory_reuses_index(self):
        self.put("Арранус.json");self.index.refresh()
        before=self.index.output.stat().st_mtime_ns;revision=self.index.revision
        for _ in range(20):self.assertEqual(self.index.query("АРРАНУС"),"EXISTS")
        self.assertEqual(before,self.index.output.stat().st_mtime_ns)
        self.assertEqual(revision,self.index.revision)
    def test_symlink_fails_closed(self):
        self.put("Real.json");(self.root/"player/Other.json").symlink_to(self.root/"player/Real.json")
        with self.assertRaises(OSError):self.index.query("Free")
    def test_missing_folder_fails_closed(self):
        (self.root/"player").rmdir()
        with self.assertRaises(OSError):self.index.query("Free")
    def test_http_utf8_sequence_and_no_account_data(self):
        self.put("Арранус.json");server=service.Server(("127.0.0.1",0),self.index)
        thread=threading.Thread(target=server.serve_forever,daemon=True);thread.start()
        try:
            with urlopen(f"http://127.0.0.1:{server.server_port}/v1/name?"+urlencode({"seq":"77","name":"арраНус"}),timeout=2)as r:
                self.assertEqual(r.read(),b"BTWNAMES1 77 EXISTS\n");self.assertEqual(r.headers["Cache-Control"],"no-store")
            with urlopen(f"http://127.0.0.1:{server.server_port}/v1/name?"+urlencode({"seq":"78","name":"аррАнус","canonical":"1"}),timeout=2)as r:
                self.assertEqual(r.read(), ("BTWNAMES1 78 EXISTS "+"Арранус".encode().hex()+"\n").encode())
            self.assertEqual((self.root/"player/Арранус.json").read_text(),"KEEP_ORIGINAL")
        finally:server.shutdown();server.server_close();thread.join()

if __name__=="__main__":unittest.main()
