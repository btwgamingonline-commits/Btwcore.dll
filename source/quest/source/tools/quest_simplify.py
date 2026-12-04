"""Build reviewed TES3MP 0.8.1 SCTX overrides; never edit the supplied masters.

OpenMW/TES3MP compiles SCTX, not vanilla SCDT. Emit empty SCDT and update
SCHD accordingly. Rules pin the effective original SCTX bytes and every edited
line. A later ESP override or changed source is an error, not a silent merge.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
from quest_catalog import records, norm, lua


def sha(data):
    return hashlib.sha256(data).hexdigest()


def sub(tag, value):
    return struct.pack('<4sI', tag, len(value)) + value


def record(tag, payload, flags=0):
    return struct.pack('<4sIII', tag, len(payload), 0, flags) + payload


def transform(source, rule):
    raw = source.rstrip(b'\0')
    if sha(raw) != rule['source_sha256']:
        raise ValueError('source changed: ' + rule['script'])
    text = raw.decode('cp1251', 'strict')
    lines = text.splitlines(keepends=True)
    seen = set()
    for edit in rule['edits']:
        number = edit['line']
        if number in seen or not 1 <= number <= len(lines):
            raise ValueError('duplicate/out-of-range edit: ' + rule['script'])
        seen.add(number)
        old = lines[number-1].rstrip('\r\n')
        if old != edit['before']:
            raise ValueError('anchor changed: ' + rule['script'] + ':' + str(number))
        tail = lines[number-1][len(old):]
        lines[number-1] = edit['after'] + tail
    result = ''.join(lines).encode('cp1251', 'strict')
    # Keep all locals, their types and declaration order; savegame locals remain valid.
    import re
    declarations = lambda t: re.findall(r'^\s*(short|long|float)\s+([^\s;]+)', t, re.I|re.M)
    if declarations(text) != declarations(result.decode('cp1251')):
        raise ValueError('local declarations changed: ' + rule['script'])
    return result


def transform_info(subs, rule):
    """Change only explicitly pinned INFO fields, preserving chain links and bytes."""
    payload = b''.join(sub(tag, data) for tag, data in subs)
    identity = rule['topic'] + ':' + str(rule['info'])
    if sha(payload) != rule['source_sha256']:
        raise ValueError('INFO source changed: ' + identity)
    protected = {tag: data for tag, data in subs if tag in (b'INAM', b'PNAM', b'NNAM')}
    result = list(subs)
    drops = set()
    for anchor in rule.get('remove_filters', []):
        matches = [i for i, (tag, data) in enumerate(result)
                   if tag == b'SCVR' and data.rstrip(b'\0').decode('cp1251') == anchor]
        if len(matches) != 1:
            raise ValueError('SCVR anchor not unique: ' + identity + ': ' + anchor)
        index = matches[0]
        if index + 1 >= len(result) or result[index + 1][0] not in (b'INTV', b'FLTV'):
            raise ValueError('SCVR lacks numeric value: ' + identity + ': ' + anchor)
        if len(result[index + 1][1]) != 4:
            raise ValueError('SCVR numeric value is invalid: ' + identity + ': ' + anchor)
        if index in drops:
            raise ValueError('Duplicate SCVR removal: ' + identity)
        drops.update((index, index + 1))
    result = [entry for i, entry in enumerate(result) if i not in drops]
    for field, edits in ((b'NAME', rule.get('edits_text', [])),
                         (b'BNAM', rule.get('edits_result', []))):
        for edit in edits:
            before, after = edit['before'], edit['after']
            before.encode('cp1251', 'strict')
            after.encode('cp1251', 'strict')
            positions = [i for i, (tag, _) in enumerate(result) if tag == field]
            if not positions:
                if field == b'BNAM' and before == '':
                    result.append((b'BNAM', after.encode('cp1251', 'strict') + b'\0'))
                    continue
                raise ValueError('INFO field missing: ' + identity + ': ' + field.decode())
            if len(positions) != 1 or before == '':
                raise ValueError('INFO empty/nonunique anchor: ' + identity)
            index = positions[0]
            raw = result[index][1]
            current = raw.rstrip(b'\0').decode('cp1251', 'strict')
            if current == before:
                changed = after
            elif current.count(before) == 1:
                changed = current.replace(before, after, 1)
            else:
                raise ValueError('INFO text anchor changed/nonunique: ' + identity + ': ' + field.decode())
            nul_count = len(raw) - len(raw.rstrip(b'\0'))
            result[index] = (field, changed.encode('cp1251', 'strict') + b'\0' * nul_count)
    if {tag: data for tag, data in result if tag in (b'INAM', b'PNAM', b'NNAM')} != protected:
        raise ValueError('INFO chain links changed: ' + identity)
    return b''.join(sub(tag, data) for tag, data in result)


def _check_text(result, rule):
    text = result.decode('cp1251').replace('\r\n', '\n')
    for check in rule.get('checks', []):
        kind, wanted = check['kind'], check['text'].replace('\r\n', '\n')
        if kind == 'contains' and wanted not in text:
            raise ValueError('Required patched text missing: ' + rule['script'])
        if kind == 'not_contains' and wanted in text:
            raise ValueError('Forbidden patched text remains: ' + rule['script'])
        if kind not in ('contains', 'not_contains'):
            raise ValueError('Unknown text check: ' + rule['script'])


def _pack_original(tag, entry, replacement=None):
    # Preserve the opaque header word as well as flags. The record's full
    # subrecord sequence is reused; only requested INFO/SCPT values change.
    plugin, flags, subs, path, offset = entry
    with path.open('rb') as stream:
        stream.seek(offset + 8)
        unknown = struct.unpack('<I', stream.read(4))[0]
    selected = replacement if replacement is not None else subs
    payload = selected if isinstance(selected, bytes) else b''.join(sub(name, value) for name, value in selected)
    return struct.pack('<4sIII', tag, len(payload), unknown, flags) + payload


def build(plugins, rules_path, out):
    out = Path(out)
    plan = json.loads(Path(rules_path).read_text(encoding='utf-8'))
    if plan['schema'] != 1 or plan['target'] != 'TES3MP 0.8.1':
        raise ValueError('unsupported rules')
    effective, dials, infos, masters = {}, {}, {}, []
    for path in map(Path, plugins):
        masters.append({'file': path.name, 'size': path.stat().st_size, 'sha256': sha(path.read_bytes())})
        topic = None
        for tag, flags, subs, offset in records(path):
            data = dict(subs)
            deleted = bool(flags & 0x20) or b'DELE' in data
            entry = (path.name, flags, subs, path, offset)
            if tag == b'SCPT':
                key = norm(data[b'SCHD'][:32].rstrip(b'\0').decode('cp1251'))
                if deleted:
                    effective.pop(key, None)
                else:
                    effective[key] = entry
            elif tag == b'DIAL':
                topic = norm(data[b'NAME'].rstrip(b'\0').decode('cp1251'))
                if deleted:
                    dials.pop(topic, None)
                else:
                    dials[topic] = entry
            elif tag == b'INFO':
                if topic is None:
                    raise ValueError('INFO without preceding DIAL: ' + path.name)
                key = (topic, data[b'INAM'].rstrip(b'\0').decode('cp1251'))
                if deleted:
                    infos.pop(key, None)
                else:
                    infos[key] = entry
    if masters != plan['masters']:
        raise ValueError('load order or input bytes differ from reviewed profile')
    # Hash the effective sources even when deliberately preserved. These entries
    # must never silently fall out of the supplied plugin/load-order evidence.
    for row in plan.get('candidate_review', []) + plan.get('supplemental_reviews', []):
        source = effective[norm(row['script'])]
        data = dict(source[2])
        if source[0] != row['plugin'] or sha(data[b'SCTX'].rstrip(b'\0')) != row['source_sha256']:
            raise ValueError('Effective reviewed source changed: ' + row['script'])
        if row['status'] == 'reviewed_preserved' and row.get('edits'):
            raise ValueError('Preserved source contains edits: ' + row['script'])
    payloads, report = [], []
    for rule in plan['rules']:
        entry = effective[norm(rule['script'])]
        plugin, flags, subs, path, offset = entry
        data = dict(subs)
        if plugin != rule['plugin']:
            raise ValueError('effective source changed: ' + rule['script'])
        patched = transform(data[b'SCTX'], rule)
        _check_text(patched, rule)
        new_subs = []
        for tag, value in subs:
            if tag == b'SCTX':
                value = patched + b'\0'
            elif tag == b'SCDT':
                value = b''
            elif tag == b'SCHD':
                value = value[:44] + struct.pack('<I', 0) + value[48:]
            new_subs.append((tag, value))
        payloads.append(_pack_original(b'SCPT', entry, new_subs))
        report.append({**rule, 'patched_sha256': sha(patched)})
        destination = out / 'source/quests' / (rule['script'] + '.mwscript')
        destination.parent.mkdir(parents=True, exist_ok=True)
        destination.write_text(patched.decode('cp1251'), encoding='utf-8', newline='')
    dialogue_report = []
    grouped = {}
    for rule in plan.get('dialogue_rules', []):
        key = (norm(rule['topic']), str(rule['info']))
        if key not in infos:
            raise ValueError('Effective INFO missing: ' + repr(key))
        if infos[key][0] != rule['plugin']:
            raise ValueError('Effective INFO plugin changed: ' + repr(key))
        changed = transform_info(infos[key][2], rule)
        grouped.setdefault(key[0], []).append((infos[key], changed))
        dialogue_report.append({**rule, 'patched_sha256': sha(changed)})
    for topic in sorted(grouped):
        if topic not in dials:
            raise ValueError('Effective DIAL header missing: ' + topic)
        payloads.append(_pack_original(b'DIAL', dials[topic]))
        for entry, changed in grouped[topic]:
            payloads.append(_pack_original(b'INFO', entry, changed))
    # Preserve the existing 0.6 HEDR description and author rather than rewriting lore text.
    hedr = struct.pack('<fI32s256sI', 1.3, 0, b'BTWQuest',
                       b'Reviewed event triggers for TES3MP 0.8.1; SCTX runtime compiler required.', len(payloads))
    header = sub(b'HEDR', hedr)
    for master in masters:
        header += sub(b'MAST', master['file'].encode('cp1251') + b'\0')
        header += sub(b'DATA', struct.pack('<Q', master['size']))
    output = out / 'client/BTWQuestSimple.esp'
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_bytes(record(b'TES3', header) + b''.join(payloads))
    result = {'version': '0.7.0', 'target': plan['target'], 'plugin': output.name,
              'sha256': sha(output.read_bytes()), 'scripts': len(report),
              'edits': sum(len(row['edits']) for row in report), 'rules': report,
              'infos': len(dialogue_report), 'dialogue_rules': dialogue_report,
              'candidate_review': plan.get('candidate_review', []),
              'supplemental_reviews': plan.get('supplemental_reviews', []),
              'excluded': plan['excluded'], 'calendar_changes': False,
              'scope': 'Reviewed scripts and pinned INFO overrides only; shared world actions retain TES3MP authority.'}
    (out / 'audit').mkdir(parents=True, exist_ok=True)
    (out / 'audit/quest_simplification.json').write_text(
        json.dumps(result, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    server = out / 'server/scripts/custom'
    server.mkdir(parents=True, exist_ok=True)
    settings = {'version': 7, 'plugin': output.name, 'sha256': result['sha256'],
                'scripts': [row['script'] for row in report if row.get('private_locals', True)],
                'patched_scripts': [row['script'] for row in report],
                'dialogue_overrides': len(dialogue_report)}
    (server / 'btwQuestSimpleProfile.lua').write_text('return ' + lua(settings) + '\n', encoding='utf-8')
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('plugins', nargs='+', type=Path)
    parser.add_argument('--rules', required=True, type=Path)
    parser.add_argument('--out', required=True, type=Path)
    args = parser.parse_args()
    result = build(args.plugins, args.rules, args.out)
    print(json.dumps({k: v for k, v in result.items()
                      if k not in ('rules', 'excluded', 'candidate_review', 'supplemental_reviews', 'dialogue_rules')}, indent=2))


if __name__ == '__main__':
    main()
