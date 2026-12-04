"""Run the released event, Boosty and auction scripts with the SQLite service."""
import importlib
import json
import tempfile
import time
from pathlib import Path

from test_boosty_recovery192 import ROOT, service


def run(runtime, events_path, events_first, folder):
    now = int(time.time())
    data = folder / 'game'
    bridge = data / 'custom/btw_boosty86'
    for directory in (bridge, data / 'custom/MarketPlace', data / 'player'):
        directory.mkdir(parents=True)
    service.atomic(data / 'custom/quests_items.json', [{'refId': 'fixture_quest'}])
    codes = {}
    engine = service.Engine(folder / 'private', send_mail=codes.__setitem__, clock=lambda: now)
    email = 'btw-test@example.invalid'
    token = 'a' * 64

    def restart():
        lua = importlib.import_module('lupa.' + runtime).LuaRuntime(unpack_returned_tuples=True)
        return lua.execute((ROOT / 'tests/boosty_game210.lua').read_text(),
                           str(ROOT), str(data), now, events_path, events_first)

    def command(op, *args):
        return json.loads(game(now, op, *args))

    def backend():
        return service.tick(engine, bridge)

    def amount(state, ref):
        return sum(row['count'] for row in state['inventory'] if row['refId'] == ref)

    def payment_state():
        return engine.query('SELECT state FROM payments WHERE id=?', (payment,)).fetchone()[0]

    try:
        with engine.db:
            names = [('fixture.json', 'Fixture'), ('a.json', 'Alpha'),
                     ('b.json', 'Beta'), ('c.json', 'Charlie')]
            engine.db.executemany('INSERT INTO links VALUES(?,?,?,?)',
                                  [(key, name, email, now) for key, name in names])
        payment = engine.import_event({'id': 'fixture-payment', 'eventType': 'recurrent',
                                       'createdAt': now, 'amount': 990, 'currency': 'RUB',
                                       'status': 'paid', 'levelId': 2977569,
                                       'user': {'id': 42, 'email': email}})
        assert payment_state() == 'waiting_target'

        game = restart()
        backend()
        command('tick')
        command('open', token)
        assert backend()['grants'] == []
        assert command('tick')['menu']['id'] == 25180
        menu = command('gui', 25180, 0).get('menu')
        assert menu and menu['id'] == 25183, 'CombinedEvents blocked the Boosty recipient dialog'
        assert 'Alpha' in menu['text'] and 'Далее' in menu['buttons']
        page = command('gui', 25183, 3)['menu']
        assert 'Fixture' in page['text'] and 'Страница 2 из 2' in page['text']
        command('gui', 25183, 0)
        response = backend()
        assert response['responses'][0]['target'] == 'fixture.json'
        assert [grant['count'] for grant in response['grants']] == [2]
        result = command('tick')
        assert 'Получатель сохранён: Fixture' in result['menu']['text']
        assert email not in result['menu']['text']
        assert amount(result, 'gift') == 2 and len(result['items']) == 2
        assert result['receipts']['boosty86|payment:boosty:fixture-payment']

        game = restart()
        now += 4
        command('fence')
        backend()
        assert amount(command('tick'), 'gift') == 2
        assert not backend()['grants'] and payment_state() == 'delivered'

        command('open', token)
        backend()
        command('tick')
        assert command('gui', 25180, 1)['menu']['id'] == 25181
        command('gui', 25181, email)
        backend()
        assert command('tick')['menu']['id'] == 25182 and len(codes[email]) == 6
        command('gui', 25182, codes[email])
        backend()
        assert 'Почта Boosty подтверждена' in command('tick')['menu']['text']
        assert command('gui', 25180, 2)['menu']['id'] == 25184
        opened = command('gui', 25184, 0)
        assert amount(opened, 'gift') == 1
        assert all(10 <= amount(opened, ref) <= 14 for ref in (
            'gold_001', 'clas_pieces', 'w_wave_orb', 'arm_orb', 'aaa_nerevar_fallen_39_2'))
        assert amount(command('gui', 25184, 0), 'gift') == 1
    finally:
        engine.db.close()


if __name__ == '__main__':
    for runtime in ('lua51', 'luajit21'):
        for path in ('scripts/custom/CombinedEvents.lua', 'scripts/CombinedEvents.lua', 'server/CombinedEvents.lua'):
            for first in (True, False):
                with tempfile.TemporaryDirectory() as temp:
                    run(runtime, path, first, Path(temp))
                print(f'PASS {runtime} {path} events_first={first}')
