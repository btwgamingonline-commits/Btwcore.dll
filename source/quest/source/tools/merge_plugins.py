"""TES3/OpenMW merge: last record wins, INFO identity is (DIAL, INAM).

The five supplied patches contain no CELL/LAND/PGRD or numeric local references.
Reject those records rather than silently losing FRMR/MVRF master provenance.
Original game/expansion masters remain dependencies, never embedded or edited.
"""
import argparse, collections, hashlib, json, struct, zlib
from pathlib import Path
from quest_catalog import records, pack_sub, pack_record

ORDER = ['BTWQuestSimple.esp', 'BTWQuestAdventures.esp', 'BTWQuestControl.esp',
         'BTWQuestPolicy.esp', 'BTWQuestAlternatives.esp']
SUPPORTED = {b'SCPT', b'DIAL', b'INFO', b'GLOB', b'BOOK', b'MISC', b'CLOT',
             b'WEAP', b'INGR', b'ALCH', b'ARMO', b'APPA', b'LOCK', b'LIGH', b'REPA'}

def text(raw):
    return raw.rstrip(b'\0').decode('cp1251', 'strict')

def repair_script(subs):
    d = dict(subs)
    h = d[b'SCHD']
    if len(h) != 52:
        raise ValueError('SCHD must be 52 bytes')
    counts = struct.unpack_from('<III', h, 32)
    cv = d.get(b'SCVR', b'')
    names = [s for s in cv.replace(b'\r', b'\0').split(b'\0') if s]
    if len(names) != sum(counts):
        raise ValueError(('locals/name count mismatch', text(h[:32]), counts, names))
    new = h[:44] + struct.pack('<II', len(d.get(b'SCDT', b'')), len(cv))
    return [(k, new if k == b'SCHD' else v) for k, v in subs], h != new

def build(root, input_dir=None):
    root = Path(root)
    input_dir = Path(input_dir) if input_dir else root/'source/legacy_plugins'
    masters = collections.OrderedDict()
    normal, topics = collections.OrderedDict(), collections.OrderedDict()
    repairs, inputs, overrides = [], [], 0
    authored_topics=set()
    merged_names = {n.casefold() for n in ORDER}
    for name in ORDER:
        path = input_dir/(name+".bin")
        if not path.exists(): path = input_dir/name
        data = path.read_bytes()
        inputs.append({'file': name, 'size': len(data), 'sha256': hashlib.sha256(data).hexdigest()})
        topic = None
        rows = list(records(path))
        declared = struct.unpack_from('<I', dict(rows[0][2])[b'HEDR'], 296)[0]
        if declared != len(rows)-1:
            raise ValueError((name, 'HEDR count', declared, len(rows)-1))
        for tag, flags, subs, offset in rows:
            d = dict(subs)
            if tag == b'TES3':
                for i, (k, v) in enumerate(subs):
                    if k != b'MAST' or text(v).casefold() in merged_names:
                        continue
                    if subs[i+1][0] != b'DATA' or len(subs[i+1][1]) != 8:
                        raise ValueError('MAST/DATA pairing')
                    key = text(v).casefold()
                    if key in masters and masters[key] != (v, subs[i+1][1]):
                        raise ValueError(('master differs', text(v)))
                    masters[key] = (v, subs[i+1][1])
                continue
            if tag not in SUPPORTED:
                raise ValueError(('needs reference-aware merge', tag, name, offset))
            if tag == b'SCPT':
                subs, changed = repair_script(subs)
                if changed:
                    repairs.append({'plugin': name, 'script': text(d[b'SCHD'][:32]),
                                    'before': struct.unpack_from('<II', d[b'SCHD'], 44),
                                    'after': struct.unpack_from('<II', dict(subs)[b'SCHD'], 44)})
                key = (tag, text(d[b'SCHD'][:32]).casefold())
            elif tag == b'DIAL':
                topic = text(d[b'NAME']).casefold()
                if name=='BTWQuestAdventures.esp':authored_topics.add(topic)
                entry = topics.setdefault(topic, {'record': None, 'infos': collections.OrderedDict()})
                entry['record'] = (tag, flags, subs)
                continue
            elif tag == b'INFO':
                if topic is None:
                    raise ValueError('INFO without DIAL')
                infos = topics[topic]['infos']
                key = text(d[b'INAM'])
                overrides += key in infos
                infos[key] = (tag, flags, subs)
                continue
            else:
                key = (tag, text(d[b'NAME']).casefold())
            overrides += key in normal
            normal[key] = (tag, flags, subs)

    def pack(row):
        tag, flags, ss = row
        raw = b''.join(pack_sub(k, v) for k, v in ss)
        return struct.pack('<4sIII', tag, len(raw), 0, flags) + raw

    output = [pack(row) for row in normal.values()]
    closed = 0
    for topic, entry in topics.items():
        output.append(pack(entry['record']))
        infos = entry['infos']
        # Complete authored topics must have one closed, reciprocal INFO chain.
        authored = topic in authored_topics
        if authored and infos:
            heads = [k for k,r in infos.items() if not text(dict(r[2]).get(b'PNAM', b''))]
            if len(heads) != 1:
                raise ValueError(('authored chain heads', topic, heads))
            order, seen, current, previous = [], set(), heads[0], ''
            while current:
                if current in seen or current not in infos:
                    raise ValueError(('authored INFO cycle/missing', topic, current))
                row = infos[current]; d = dict(row[2])
                if text(d.get(b'PNAM', b'')) != previous:
                    raise ValueError(('INFO reciprocal link', topic, current))
                seen.add(current); order.append(row); previous = current
                current = text(d.get(b'NNAM', b''))
            if len(seen) != len(infos):
                raise ValueError(('unreachable INFO', topic))
            closed += 1
        else:
            order = infos.values()  # external master links retained byte-for-byte
        output.extend(pack(r) for r in order)
    h = pack_sub(b'HEDR', struct.pack('<fI32s256sI', 1.3, 0, b'Morrowind BTW',
        b'BTWQuest 0.7.4 unified TES3MP/OpenMW patch; original game masters required.', len(output)))
    for v, size in masters.values():
        h += pack_sub(b'MAST', v) + pack_sub(b'DATA', size)
    result = pack_record(b'TES3', h) + b''.join(output)
    target = root/'client/BTWQuest.esp'; target.write_bytes(result)
    crc = f'{zlib.crc32(result):08X}'
    (root/'server/data/requiredDataFiles.BTWQuest.example.json').write_text(
        json.dumps([{'BTWQuest.esp': ['0x'+crc]}], indent=2)+'\n')
    report = {'version': '0.7.4', 'loadOrder': ORDER, 'inputs': inputs,
              'output': target.name, 'size': len(result), 'crc32': crc,
              'sha256': hashlib.sha256(result).hexdigest(), 'recordCount': len(output),
              'recordTypes': dict(collections.Counter(r[0].decode() for r in normal.values())),
              'topics': len(topics), 'infos': sum(len(e['infos']) for e in topics.values()),
              'closedAuthoredTopics': closed, 'deduplicatedOverrides': overrides,
              'scriptHeaderRepairs': repairs, 'masters': [text(v) for v, _ in masters.values()]}
    (root/'validation/merge_074.json').write_text(json.dumps(report, ensure_ascii=False, indent=2)+'\n')
    print(json.dumps({k:v for k,v in report.items() if k not in ('inputs','scriptHeaderRepairs')}, ensure_ascii=False))
    return report

if __name__ == '__main__':
    ap=argparse.ArgumentParser(); ap.add_argument('--root', type=Path, default=Path(__file__).resolve().parents[2])
    ap.add_argument('--inputs', type=Path); args=ap.parse_args(); build(args.root, args.inputs)
