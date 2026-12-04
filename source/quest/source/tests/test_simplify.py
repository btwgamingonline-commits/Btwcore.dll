"""Patch integrity and selected state transitions; not a game interpreter test."""
import ast
from collections import defaultdict
import hashlib
import json
from pathlib import Path
import re
import shlex
import struct
import sys
import unittest
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from quest_catalog import records, norm
from quest_simplify import transform
ROOT=Path(__file__).resolve().parents[2]
PLAN=json.loads((ROOT/'source/quests/reviewed_rules.json').read_text())


class Return(Exception):pass


def strip_commas(text):
    """MWScript permits separators except inside quoted strings."""
    return re.sub(r',(?=(?:[^\"]*\"[^\"]*\")*[^\"]*$)', ' ', text)


class FrameModel:
    """Bounded IF/SET/JOURNAL fixtures with injected native world facts.

    Native actions are recorded, not executed. Compiler checks run separately;
    this model does not claim to reproduce the game or multiplayer transport.
    """
    def __init__(self, script, journal=None, cell='', distance=5000,
                 position=(0, 0, 0)):
        self.script = norm(script)
        text = (ROOT/'source/quests'/(self.script+'.mwscript')).read_text()
        self.lines = [strip_commas(re.split(
            r';(?=(?:[^\"]*\"[^\"]*\")*[^\"]*$)', line, 1)[0]).strip()
            for line in text.splitlines()]
        self.local_types = {norm(name): kind.lower() for kind, name in
                            re.findall(r'^\s*(short|long|float)\s+([\w.]+)',
                                       text, re.I | re.M)}
        self.vars = defaultdict(float, {'day': 1, 'dayspassed': 10,
                                       'gamehour': 12, 'getsecondspassed': 0.01})
        self.journal = defaultdict(int, {norm(k): v for k, v in (journal or {}).items()})
        self.cell = cell
        self.distance = distance
        self.position = dict(zip('xyz', position))
        self.actions = []
        self.stopped = False

    def set_var(self, name, value):
        name = norm(name)
        kind = self.local_types.get(name)
        if kind == 'short':
            value = (int(value) + 32768) % 65536 - 32768
        elif kind == 'long':
            value = (int(value) + 2147483648) % 4294967296 - 2147483648
        elif kind == 'float':
            value = float(value)
        self.vars[name] = value

    def expr(self, text):
        text = strip_commas(text)
        text = re.sub(r'(?:"Player"|Player)\s*->\s*IsWerewolf\b',
                      str(self.vars['iswerewolf']), text, flags=re.I)
        text = re.sub(r'\bGetPCRank\s+("[^"]*"|[\w_]+)', '-1', text, flags=re.I)
        text = re.sub(r'\b(GetJournalIndex|GetPCCell|GetDeadCount)\s+("[^"]*"|[\w_]+)',
                      lambda m: str(self.journal[norm(m[2].strip('"'))]
                                    if m[1].lower() == 'getjournalindex' else
                                    int(norm(m[2].strip('"')) == norm(self.cell))
                                    if m[1].lower() == 'getpccell' else 0),
                      text, flags=re.I)
        text = re.sub(r'\bGetDistance\s+("[^"]*"|[\w.]+)',
                      str(self.distance), text, flags=re.I)
        text = re.sub(r'(?:(?:"Player"|Player)\s*->\s*)?\bGetPos\s+([XYZ])\b',
                      lambda m: str(self.position[m[1].lower()]), text, flags=re.I)
        text = re.sub(r'\b[A-Za-z_][\w.]*\b',
                      lambda m: str(self.vars[norm(m[0])]), text)
        tree = ast.parse(text.strip(), mode='eval')
        for node in ast.walk(tree):
            if not isinstance(node, (ast.Expression, ast.Compare, ast.Constant,
                                     ast.BinOp, ast.UnaryOp, ast.USub, ast.Add,
                                     ast.Sub, ast.Mult, ast.Div, ast.Eq, ast.NotEq,
                                     ast.Lt, ast.LtE, ast.Gt, ast.GtE)):
                raise ValueError('unsupported fixture expression: '+text)
        return eval(compile(tree, '<fixture>', 'eval'), {'__builtins__': {}}, {})

    def frame(self):
        if self.stopped:
            return
        stack = []
        try:
            for line in self.lines:
                line = strip_commas(line).strip()
                if not line:
                    continue
                m = re.match(r'^(if|elseif)\s*\((.*)\)', line, re.I)
                if m:
                    if m[1].lower() == 'if':
                        parent = all(s['active'] for s in stack)
                        active = parent and bool(self.expr(m[2]))
                        stack.append({'parent': parent, 'taken': active, 'active': active})
                    else:
                        state = stack[-1]
                        active = state['parent'] and not state['taken'] and bool(self.expr(m[2]))
                        state['active'] = active
                        state['taken'] |= active
                    continue
                if line.lower() == 'else':
                    state = stack[-1]
                    state['active'] = state['parent'] and not state['taken']
                    state['taken'] = True
                    continue
                if line.lower() == 'endif':
                    if stack:
                        stack.pop()
                    continue
                if not all(state['active'] for state in stack):
                    continue
                if line.lower() == 'return':
                    raise Return()
                m = re.match(r'set\s+([\w.]+)\s+to\s+(.*)', line, re.I)
                if m:
                    self.set_var(m[1], self.expr(m[2]))
                    continue
                command = line.split(None, 1)[0].lower()
                if command == 'journal':
                    args = shlex.split(line)
                    self.journal[norm(args[1])] = int(args[2])
                    self.actions.append(line)
                elif command == 'stopscript':
                    args = shlex.split(line)
                    self.actions.append(line)
                    if len(args) == 2 and norm(args[1]) == self.script:
                        self.stopped = True
                elif command not in ('short', 'float', 'long', 'begin', 'end'):
                    self.actions.append(line)
        except Return:
            pass


class Checks(unittest.TestCase):
    def test_record_scope_and_source_integrity(self):
        plugin = list(records(ROOT/'source/legacy_plugins/BTWQuestSimple.esp.bin'))
        tags = [entry[0] for entry in plugin]
        self.assertTrue(set(tags) <= {b'TES3', b'SCPT', b'DIAL', b'INFO'})
        self.assertEqual(tags.count(b'TES3'), 1)
        self.assertEqual(tags[0], b'TES3')
        self.assertEqual(tags.count(b'SCPT'), len(PLAN['rules']))
        self.assertEqual(tags.count(b'INFO'), len(PLAN['dialogue_rules']))
        rules = {norm(rule['script']): rule for rule in PLAN['rules']}
        seen = set()
        for tag, _, subs, _ in plugin:
            if tag != b'SCPT':
                continue
            data = dict(subs)
            name = norm(data[b'SCHD'][:32].rstrip(b'\0').decode('cp1251'))
            self.assertNotIn(name, seen)
            seen.add(name)
            result = data[b'SCTX'].rstrip(b'\0')
            text = result.decode('cp1251')
            self.assertEqual(result, text.encode('cp1251'))
            self.assertEqual(int.from_bytes(data[b'SCHD'][44:48], 'little'), 0)
            self.assertEqual(data[b'SCDT'], b'')
            self.assertEqual(text, (ROOT/'source/quests'/(name+'.mwscript')).read_bytes().decode('utf-8'))
            declarations = {norm(name) for _, name in re.findall(
                r'^\s*(short|long|float)\s+([^\s;]+)', text, re.I | re.M)}
            for clock in ['day', 'dayspassed', 'gamehour', 'month', 'year', 'timescale']:
                if clock not in declarations:
                    self.assertNotRegex(text, r'(?im)^\s*set\s+'+clock+r'\s+to\b')
            for edit in rules[name]['edits']:
                self.assertIn(edit['after'].replace('\r\n', '\n'),
                              text.replace('\r\n', '\n'))
        self.assertEqual(seen, set(rules))

        review = ROOT/'source/review273/reviews'
        load = lambda path: json.loads(path.read_text())
        main = [row for name in ['base', 'tr_1', 'tr_2', 'tr_3']
                for row in load(review/(name+'.json'))]
        extras = [row for path in sorted(review.glob('*_extra.json')) for row in load(path)]
        dialogues = [row for path in sorted(review.glob('*_dialogues.json')) for row in load(path)]
        script_key = lambda row: norm(row['script'])
        info_key = lambda row: (norm(row['topic']), row['info'])
        self.assertEqual(len(main), 273)
        self.assertEqual(len({script_key(row) for row in main}), 273)
        self.assertEqual(sorted(PLAN['candidate_review'], key=script_key),
                         sorted(main, key=script_key))
        self.assertEqual(sorted(PLAN['supplemental_reviews'], key=script_key),
                         sorted(extras, key=script_key))
        self.assertEqual(sorted(PLAN['dialogue_rules'], key=info_key),
                         sorted(dialogues, key=info_key))

    def test_changed_source_or_anchor_fails_closed(self):
        rule={'script':'test','source_sha256':hashlib.sha256(b'Begin t\nEnd').hexdigest(),
              'edits':[{'line':2,'before':'WRONG','after':'End'}]}
        with self.assertRaises(ValueError):transform(b'Begin t\nEnd',rule)
        with self.assertRaises(ValueError):transform(b'changed',rule)

    def test_stronghold_same_day_and_single_journal(self):
        m=FrameModel('strong_build_start_h')
        m.frame();self.assertEqual(m.journal['hh_stronghold'],55);self.assertEqual(m.vars['stronghold'],1)
        m.frame();m.frame();self.assertTrue(m.stopped)
        self.assertEqual(sum(x.lower().startswith('journal')for x in m.actions),1)
        self.assertEqual(m.vars['day'],1)

    def test_stronghold_waits_for_leaving_affected_cell(self):
        m=FrameModel('strong_build_start_h',cell='Odai Plateau')
        m.frame();self.assertEqual(m.journal['hh_stronghold'],0)
        m.cell='Balmora';m.frame();self.assertEqual(m.journal['hh_stronghold'],55)

    def test_eddie_requires_active_stage(self):
        for script,q in [('fasteddiering','ht_eddiering'),('fasteddieamulet','ht_eddieamulet')]:
            m=FrameModel(script,{q:0});m.frame();self.assertEqual(m.journal[q],0)
            m=FrameModel(script,{q:50});m.frame();self.assertEqual(m.journal[q],70)

    def test_blade_repair_requires_start_flag(self):
        m=FrameModel('bladefixscript');m.frame();self.assertEqual(m.vars['bladefix'],0)
        m.vars['bladefix']=1;m.frame();self.assertEqual(m.vars['bladefix'],2)

    def test_colony_preserves_previous_quest_guard(self):
        m=FrameModel('colonytimer');m.frame();self.assertEqual(m.vars['colonystate'],2)
        for _ in range(4):m.frame()
        self.assertEqual(m.vars['colonystate'],2)
        m.journal['co_2']=90;m.frame();self.assertEqual(m.vars['colonystate'],3)

    def test_delivery_deadline_does_not_fail_quest(self):
        m=FrameModel('colonyreporttimer',{'co_9':10})
        m.vars['initialized']=1;m.vars['timer']=100000;m.vars['starthour']=0
        for _ in range(4):m.frame()
        self.assertEqual(m.journal['co_9'],10)

    def test_tr_timer_finishes_without_calendar_advance(self):
        m=FrameModel('tr_m1_fw_tg6_timer')
        m.frame();self.assertEqual(m.journal['tr_m1_fw_tg6_stone'],0)
        m.frame();self.assertEqual(m.journal['tr_m1_fw_tg6_stone'],105)
        self.assertTrue(m.stopped);self.assertEqual(m.vars['dayspassed'],10)

    def test_firemoth_retains_side_effects_and_finished_guard(self):
        m=FrameModel('tr_fm_rebuildwait7_sc');m.frame();m.frame()
        self.assertEqual(m.journal['tr_m3_il_firemothrebuilt'],100)
        self.assertIn('StartScript TR_FM_RebuildMoveNPCs_sc',m.actions)
        m=FrameModel('tr_fm_rebuildwait7_sc',{'tr_m3_il_firemothrebuilt':150});m.frame();m.frame()
        self.assertEqual(m.journal['tr_m3_il_firemothrebuilt'],150)

    def test_assassins_scene_finishes_with_ai_completion_unavailable(self):
        m=FrameModel('barassscript',{'tr_assassins':80},distance=100)
        for _ in range(32):m.frame()
        self.assertEqual(m.vars['creepstate'],17)
        self.assertEqual(m.journal['tr_assassins'],85)
        self.assertEqual(sum('->StartCombat Player' in x for x in m.actions),3)
        previous=list(m.actions);m.frame();self.assertEqual(previous,m.actions)
        m=FrameModel('barassscript',{'tr_assassins':79},distance=100)
        for _ in range(32):m.frame()
        self.assertFalse(any('StartCombat' in x for x in m.actions))

    def test_karrod_requires_explicit_duel_and_ends_without_ai_wait(self):
        m=FrameModel('karrodmovement',{'tr_champion':20})
        m.vars['doonce']=1;m.vars['karrodfightstart']=2
        for _ in range(4):m.frame()
        self.assertFalse(any('StartCombat' in x for x in m.actions))
        m.vars['karrodfightstart']=3
        for _ in range(6):m.frame()
        self.assertEqual(sum('->StartCombat Player' in x for x in m.actions),1)
        self.assertTrue(m.stopped)
        self.assertEqual(sum('->Position ' in x for x in m.actions),6)


    def test_info_transform_pins_payload_filters_links_and_cp1251(self):
        from quest_simplify import transform_info

        def payload(subs):
            return b''.join(struct.pack('<4sI', tag, len(value))+value
                            for tag, value in subs)

        def unpack(data):
            self.assertIsInstance(data, bytes)
            at, result = 0, []
            while at < len(data):
                self.assertGreaterEqual(len(data)-at, 8)
                tag, size = struct.unpack_from('<4sI', data, at)
                at += 8
                self.assertLessEqual(at+size, len(data))
                result.append((tag, data[at:at+size]))
                at += size
            return result

        text = 'Вернитесь завтра, когда подготовитесь.'
        result = 'set ready to 0\r\n'
        clock = '02sX3GameHour'
        quest = '14JX0TR_TestQuest'
        original = [
            (b'INAM', b'12345\0'), (b'PNAM', b'previous\0'),
            (b'NNAM', b'following\0'), (b'DATA', bytes(12)),
            (b'ONAM', b'TR_TestNPC\0'),
            (b'NAME', text.encode('cp1251')+b'\0'),
            (b'SCVR', clock.encode('ascii')+b'\0'),
            (b'INTV', struct.pack('<i', 21)),
            (b'SCVR', quest.encode('ascii')+b'\0'),
            (b'INTV', struct.pack('<i', 10)),
            (b'BNAM', result.encode('cp1251')+b'\0')]
        rule = {
            'topic': 'поручение', 'info': '12345', 'plugin': 'Test.esm',
            'source_sha256': hashlib.sha256(payload(original)).hexdigest(),
            'remove_filters': [clock],
            'edits_text': [{'before': 'завтра', 'after': 'сейчас'}],
            'edits_result': [{'before': 'ready to 0', 'after': 'ready to 1'}]}
        changed = unpack(transform_info(original, rule))
        expected = original[:6]+original[8:]
        expected = [(tag, value.replace('завтра'.encode('cp1251'),
                                       'сейчас'.encode('cp1251')) if tag == b'NAME'
                     else value.replace(b'ready to 0', b'ready to 1')
                     if tag == b'BNAM' else value)
                    for tag, value in expected]
        self.assertEqual(changed, expected)
        data = dict(changed)
        for tag in [b'INAM', b'PNAM', b'NNAM', b'DATA', b'ONAM']:
            self.assertEqual(data[tag], dict(original)[tag])
        self.assertEqual(data[b'NAME'].rstrip(b'\0').decode('cp1251'),
                         'Вернитесь сейчас, когда подготовитесь.')
        self.assertEqual(data[b'BNAM'].rstrip(b'\0').decode('cp1251'),
                         'set ready to 1\r\n')
        for bad in [
                {**rule, 'source_sha256': '0'*64},
                {**rule, 'remove_filters': ['02sX3MissingClock']},
                {**rule, 'edits_text': [{'before': 'нет такого текста', 'after': 'x'}]},
                {**rule, 'edits_result': [{'before': 'missing command', 'after': 'x'}]},
                {**rule, 'edits_result': [{'before': '', 'after': 'Journal q 10'}]}]:
            with self.subTest(invalid_rule=bad):
                with self.assertRaises(ValueError):
                    transform_info(original, bad)

        # The two Jana alternatives have no BNAM: create one, not an interleaving replace.
        absent = [(tag, value) for tag, value in original if tag != b'BNAM']
        added_rule = {**rule,
                      'source_sha256': hashlib.sha256(payload(absent)).hexdigest(),
                      'edits_result': [{'before': '', 'after': 'Journal TR_TestQuest 20'}]}
        added = unpack(transform_info(absent, added_rule))
        self.assertEqual(dict(added)[b'BNAM'], b'Journal TR_TestQuest 20\0')
        self.assertEqual(sum(tag == b'BNAM' for tag, _ in added), 1)

    def test_follow_completion_and_destination_coincide_only_once(self):
        for script, quest, stage, cell in [
                ('HuleeyaFollow', 'a1_7huleeyainformant', 20,
                 "Vivec, Jobasha's Rare Books"),
                ('MirpalFollow', 'b2_ahemmusasafe', 40,
                 'Ald Daedroth, Inner Shrine')]:
            with self.subTest(script=script):
                model = FrameModel(script, {quest: 10}, cell=cell, distance=100)
                model.vars.update(getcurrentaipackage=3, getaipackagedone=1,
                                  gethealth=100, timer=3)
                for _ in range(5):
                    model.frame()
                self.assertEqual(model.journal[quest], stage)
                self.assertEqual(sum(action.lower().startswith('journal')
                                     for action in model.actions), 1)
                self.assertEqual(sum(bool(re.match(r'player\s*->\s*modreputation\b',
                                                    action, re.I))
                                     for action in model.actions), 1)
        self.assertEqual(shlex.split(strip_commas('Say "а, б", 1')),
                         ['Say', 'а, б', '1'])

    def test_assaba_coordinates_use_native_values_after_short_overflow(self):
        for xpos, expected_stage in [(84000, 30), (82000, 25)]:
            with self.subTest(x=xpos):
                model = FrameModel('AssabaScript', {'il_rescuehermit': 25},
                                   position=(xpos, -3500, 100))
                model.vars.update(getcurrentaipackage=3, getaipackagedone=0,
                                  gethealth=100, timer=3)
                model.frame()
                self.assertEqual(model.local_types['xpos'], 'short')
                self.assertEqual(model.vars['xpos'], (xpos+32768) % 65536-32768)
                self.assertEqual(model.journal['il_rescuehermit'], expected_stage)
                for _ in range(4):
                    model.frame()
                self.assertEqual(sum(action.lower().startswith('journal')
                                     for action in model.actions),
                                 int(expected_stage == 30))

    def test_veloth_vision_teleport_happens_once_after_falling(self):
        model = FrameModel('TR_m3_HH_GM_VelothVision_scr')
        model.vars.update(disableonce=5, talktimer=2, timer_limit=100000)
        for _ in range(5):
            model.frame()
        self.assertEqual(model.vars['disableonce'], 6)
        positions = [action for action in model.actions
                     if re.match(r'player\s*->\s*positioncell\b', action, re.I)]
        self.assertEqual(len(positions), 1)
        self.assertIn("Necrom, Catacombs: Shrine of Veloth's Passage", positions[0])

    def test_interrupted_werewolf_fade_restores_only_owned_controls(self):
        for script in ['WereChangeScript', 'WereChange2Script']:
            with self.subTest(script=script):
                model = FrameModel(script)
                model.vars.update(pcwerewolf=0, makewolf=1, fadecontrol=0,
                                  timer=4, timer2=3, sleeping=1)
                model.frame()
                for key in ['makewolf', 'fadecontrol', 'timer', 'timer2', 'sleeping']:
                    self.assertEqual(model.vars[key], 0)
                model.frame()
                self.assertEqual(sum(action.lower() == 'enableplayercontrols'
                                     for action in model.actions), 1)
                self.assertEqual(sum(action.lower().startswith('fadein ')
                                     for action in model.actions), 1)
                inactive = FrameModel(script)
                inactive.vars.update(pcwerewolf=0, makewolf=0, fadecontrol=0)
                inactive.frame()
                self.assertFalse(any(action.lower() == 'enableplayercontrols'
                                     for action in inactive.actions))
                self.assertFalse(any(action.lower().startswith('fadein ')
                                     for action in inactive.actions))

    def test_werewolf_owned_untransform_finishes_across_night_boundary(self):
        for script in ['WereChangeScript', 'WereChange2Script']:
            with self.subTest(script=script):
                model = FrameModel(script)
                model.vars.update(pcwerewolf=1, makewolf=0, fadecontrol=1,
                                  timer2=4.9, gamehour=21.1, iswerewolf=1,
                                  getsecondspassed=0.2)
                model.frame()
                self.assertEqual(model.vars['fadecontrol'], 2)
                self.assertEqual(sum(bool(re.match(r'player\s*->\s*undowerewolf\b',
                                                    action, re.I))
                                     for action in model.actions), 1)
                self.assertFalse(model.stopped)  # StopScript werehungerScript is not this script.
                for _ in range(40):
                    model.frame()
                self.assertEqual(model.vars['fadecontrol'], 0)
                self.assertEqual(sum(bool(re.match(r'player\s*->\s*undowerewolf\b',
                                                    action, re.I))
                                     for action in model.actions), 1)
                self.assertEqual(sum(action.lower() == 'enableplayercontrols'
                                     for action in model.actions), 1)


if __name__=='__main__':unittest.main()
