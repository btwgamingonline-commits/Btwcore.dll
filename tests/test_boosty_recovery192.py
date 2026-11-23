"""Tests the local bridge with temporary databases and synthetic receipts."""
import importlib.util
import json
import sqlite3
import tempfile
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location("boosty_service", ROOT / "backend/boosty86/service.py")
service = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(service)


def main():
    with tempfile.TemporaryDirectory(prefix="btw-boosty-check-") as directory:
        root = Path(directory)
        now = [1_900_000_000]
        engine = service.Engine(root / "private", clock=lambda: now[0])
        with engine.db:
            engine.query("INSERT INTO links VALUES(?,?,?,?)", ("character", "Character", "test@example.invalid", now[0]))
            engine.query("INSERT INTO targets VALUES(?,?)", ("test@example.invalid", "character"))
        event = {
            "id": "test-01", "eventType": "recurrent", "createdAt": now[0], "amount": 990,
            "currency": "RUB", "levelId": 2977569, "status": "pending",
            "user": {"id": 123, "email": "test@example.invalid"},
        }
        key = engine.import_event(event)
        assert engine.snapshot([], ["character"])["grants"] == []
        engine.import_event(dict(event, status="settled"))
        assert engine.snapshot([], ["character"])["grants"] == [
            {"id": key, "character": "character", "count": 2, "refId": "gift_01"}
        ]
        for _ in range(2):
            engine.import_event(dict(event, status="refund"))
        assert engine.snapshot([], ["character"])["grants"] == []
        assert engine.query("SELECT state FROM payments WHERE id=?", (key,)).fetchone()[0] == "review_dispatched"
        engine.request({"id": "game86:test:ack", "character": "character", "action": "ack", "payment": key})
        assert engine.query("SELECT state FROM payments WHERE id=?", (key,)).fetchone()[0] == "review_delivered"
        engine.import_event(dict(event, status="settled"))
        assert engine.snapshot([], ["character"])["grants"] == []
        engine.db.close()
        engine = service.Engine(root / "private", clock=lambda: now[0])
        assert engine.snapshot([], ["character"])["grants"] == []

        online = [f"character{i}" for i in range(600)]
        values = [(f"fixture:{i}", online[i % 600] if i % 3 == 0 else "offline", now[0]+i, '{"fixture":true}')
                  for i in range(12_000)]
        with engine.db:
            engine.db.executemany(
                "INSERT INTO payments(id,character,created,state,boxes,raw) VALUES(?,?,?,'queued',2,?)", values)
        traced = []
        engine.db.set_trace_callback(traced.append)
        grants = engine.snapshot([], online)["grants"]
        engine.db.set_trace_callback(None)
        assert len(grants) == 500 and len(traced) == 2 and all("SELECT *" not in query for query in traced)
        assert [r["id"] for r in grants] == [f"fixture:{i}" for i in range(0, 1500, 3)]
        assert engine.snapshot([], [])["grants"] == []

        bridge = root / "bridge"
        service.atomic(bridge / "requests.json", {"schema": 86, "online": [], "requests": []})
        first = service.tick(engine, bridge)
        assert first is not None and first["grants"] == []
        for _ in range(20):
            now[0] += 2
            assert service.tick(engine, bridge, first) is first
        response = bridge / "responses.json"
        assert json.loads(response.read_text())["updated"] == first["updated"]
        now[0] += 21
        assert service.tick(engine, bridge, first)["updated"] == now[0]
        engine.db.close()
        print("PASS settlement and refund replay, SQLite restart, 12000 entries in two bounded queries, idle outbox")
        print(f"SQLite {sqlite3.sqlite_version}")


if __name__ == "__main__":
    main()
