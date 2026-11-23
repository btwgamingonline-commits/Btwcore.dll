"""Assemble the individually reviewed 273 temporal candidates and dependencies.

No bulk timer substitution is performed. Only explicit anchored `patched` rules
are emitted; preserved candidates remain evidence in the audit and hash checks.
"""
import argparse
from collections import Counter
import csv
import hashlib
import json
from pathlib import Path
import re
import shutil
from quest_catalog import norm
from quest_simplify import transform


def read(path):
    return json.loads(path.read_text(encoding='utf-8'))


def write(path, value):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(value, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')


def validate_review(row, originals, expected_plugin=None):
    name = norm(row.get('script', ''))
    if not name or row.get('status') not in ('patched', 'reviewed_preserved'):
        raise ValueError('Invalid script/status: ' + repr(row))
    for key in ('plugin', 'category', 'reason_ru'):
        if not isinstance(row.get(key), str) or not row[key].strip():
            raise ValueError('Missing ' + key + ': ' + name)
    if expected_plugin is not None and row['plugin'] != expected_plugin:
        raise ValueError('Plugin differs from candidate group: ' + name)
    if not re.fullmatch(r'[0-9a-f]{64}', row.get('source_sha256', '')):
        raise ValueError('Invalid source hash: ' + name)
    source_path = originals / (name + '.mwscript')
    source = source_path.read_bytes().decode('utf-8').encode('cp1251', 'strict')
    if hashlib.sha256(source.rstrip(b'\0')).hexdigest() != row['source_sha256']:
        raise ValueError('Original source hash differs: ' + name)
    edits = row.get('edits')
    if not isinstance(edits, list) or bool(edits) != (row['status'] == 'patched'):
        raise ValueError('Status/edits mismatch: ' + name)
    patched = transform(source, row)
    result = patched.decode('cp1251').replace('\r\n', '\n')
    for check in row.get('checks', []):
        kind, value = check['kind'], check['text'].replace('\r\n', '\n')
        if kind == 'contains' and value not in result:
            raise ValueError('Required text missing: ' + name + ': ' + value)
        if kind == 'not_contains' and value in result:
            raise ValueError('Forbidden text remains: ' + name + ': ' + value)
        if kind not in ('contains', 'not_contains'):
            raise ValueError('Unknown review check: ' + name)
    return name


def assemble(root):
    root = Path(root)
    rules_path = root / 'source/quests/reviewed_rules.json'
    base_path = rules_path.with_name('reviewed_rules_base069.json')
    if not base_path.exists():
        current = read(rules_path)
        if len(current['rules']) != 69 or len(current.get('excluded', [])) != 273:
            raise ValueError('Need the original 69-rule profile to create base069')
        shutil.copyfile(rules_path, base_path)
    base = read(base_path)
    if base.get('schema') != 1 or base.get('target') != 'TES3MP 0.8.1' or len(base['rules']) != 69:
        raise ValueError('Invalid baseline69 profile')
    folder = root / 'source/review273'
    originals = folder / 'originals'
    reviews = folder / 'reviews'
    expected = {norm(x['script']): x['plugin'] for x in base['excluded']}
    if len(expected) != 273:
        raise ValueError('Baseline excluded set is not exactly273')
    candidates = []
    seen = set()
    for group in ('base', 'tr_1', 'tr_2', 'tr_3'):
        declared = read(folder / (group + '.json'))
        declared_map = {norm(x['script']): x['plugin'] for x in declared}
        group_rows = read(reviews / (group + '.json'))
        row_keys = [norm(x.get('script', '')) for x in group_rows]
        if len(declared_map) != len(declared) or len(set(row_keys)) != len(row_keys):
            raise ValueError('Duplicate candidate in group: ' + group)
        if set(row_keys) != set(declared_map):
            raise ValueError('Incomplete or foreign review group: ' + group)
        for row in group_rows:
            name = norm(row['script'])
            if name not in expected or declared_map[name] != expected[name] or name in seen:
                raise ValueError('Unexpected/duplicate baseline candidate: ' + name)
            validate_review(row, originals, expected[name])
            candidates.append(row)
            seen.add(name)
    if seen != set(expected):
        raise ValueError('Unreviewed baseline candidates: ' + repr(sorted(set(expected) - seen)))
    supplemental = []
    baseline_names = {norm(x['script']) for x in base['rules']}
    for path in sorted(reviews.glob('*_extra.json')):
        for row in read(path):
            name = validate_review(row, originals)
            if name in seen or name in baseline_names:
                raise ValueError('Duplicate supplementary script: ' + name)
            seen.add(name)
            supplemental.append(row)
    dialogues = []
    info_seen = set()
    for path in sorted(reviews.glob('*_dialogues.json')):
        for row in read(path):
            key = (norm(row.get('topic', '')), str(row.get('info', '')))
            if not all(key) or key in info_seen:
                raise ValueError('Missing/duplicate dialogue key: ' + repr(key))
            for field in ('plugin', 'reason_ru'):
                if not isinstance(row.get(field), str) or not row[field].strip():
                    raise ValueError('Missing INFO ' + field + ': ' + repr(key))
            if not re.fullmatch(r'[0-9a-f]{64}', row.get('source_sha256', '')):
                raise ValueError('Invalid INFO source hash: ' + repr(key))
            if not any(row.get(field) for field in ('remove_filters', 'edits_text', 'edits_result')):
                raise ValueError('INFO has no requested change: ' + repr(key))
            dialogues.append(row)
            info_seen.add(key)
    merged = dict(base)
    merged['rules'] = list(base['rules']) + [dict(row, private_locals=False)
        for row in candidates + supplemental if row['status'] == 'patched']
    merged['excluded'] = []
    merged['candidate_review'] = candidates
    merged['supplemental_reviews'] = supplemental
    merged['dialogue_rules'] = dialogues
    counts = Counter(row['status'] for row in candidates)
    extras = Counter(row['status'] for row in supplemental)
    summary = {'total': len(candidates), 'patched': counts['patched'],
               'reviewed_preserved': counts['reviewed_preserved'], 'unreviewed': 0,
               'supplemental_scripts': len(supplemental), 'supplemental_patched': extras['patched'],
               'supplemental_preserved': extras['reviewed_preserved'],
               'info_overrides': len(dialogues), 'patched_scripts': len(merged['rules']),
               'edits': sum(len(row['edits']) for row in merged['rules'])}
    if summary != {'total': 273, 'patched': 167, 'reviewed_preserved': 106, 'unreviewed': 0,
                   'supplemental_scripts': 18, 'supplemental_patched': 17, 'supplemental_preserved': 1,
                   'info_overrides': 82, 'patched_scripts': 253, 'edits': 1914}:
        raise ValueError('Incomplete or unexpected final review: ' + repr(summary))
    summary.update({'candidates': len(candidates),
                    'decisions': {'patched': counts['patched'], 'reviewed_preserved': counts['reviewed_preserved']},
                    'dialogue_overrides': len(dialogues), 'patched_scripts_total': len(merged['rules']),
                    'unreviewed_candidates': 0, 'source_hashes_and_line_anchors_verified': True})
    write(rules_path, merged)
    audit = {'version': '0.7.0', 'target': base['target'], 'summary': summary,
             'candidate_review': candidates, 'supplemental_reviews': supplemental,
             'dialogue_rules': dialogues, 'candidates': candidates,
             'supplemental': supplemental, 'dialogues': dialogues}
    write(root / 'audit/candidate273_review.json', audit)
    table = root / 'audit/candidate273_review.csv'
    with table.open('w', encoding='utf-8-sig', newline='') as stream:
        writer = csv.writer(stream)
        writer.writerow(['scope', 'script', 'plugin', 'status', 'category', 'edits', 'reason_ru'])
        for scope, rows in (('candidate273', candidates), ('supplemental', supplemental)):
            for row in rows:
                writer.writerow([scope, row['script'], row['plugin'], row['status'], row['category'],
                                 len(row['edits']), row['reason_ru']])
    md = ['# Индивидуальный аудит оставшихся273 скриптов', '',
          'Исправлены167; сохранены106 с объяснением; непроверенных0. '
          'Дополнительно рассмотрены18 зависимостей и82 точечных INFO.', '',
          '| Скрипт | Решение | Правок | Обоснование |', '|---|---|---:|---|']
    for row in candidates + supplemental:
        md.append('| ' + ' | '.join([row['script'], row['status'], str(len(row['edits'])),
                                     row['reason_ru'].replace('|', '\\|').replace('\n', ' ')]) + ' |')
    (root / 'audit/candidate273_review.md').write_text('\n'.join(md) + '\n', encoding='utf-8')
    return summary


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, default=Path(__file__).resolve().parents[2])
    args = parser.parse_args()
    print(json.dumps(assemble(args.root), ensure_ascii=False, indent=2))


if __name__ == '__main__':
    main()
