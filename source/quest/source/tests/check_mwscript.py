"""Compile canonical quest sources and INFO results with the actual TES3MP compiler.

Usage: check_mwscript.py --upstream /path/TES3MP-0.8.1 --plugins /path/masters
       [--compiler /path/compile_mwscript] [--review-all]
Upstream is supplied separately and checked against the pinned source SHA256s.
This is a compiler/ID check, not game execution or a multiplayer playthrough.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from quest_catalog import records, norm


def text(data):
    return data.rstrip(b'\0').decode('cp1251', 'strict')


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--upstream', required=True, type=Path)
    parser.add_argument('--plugins', required=True, type=Path)
    parser.add_argument('--compiler', type=Path,
                        help='Reuse a compiler built from the pinned upstream sources')
    parser.add_argument('--unified',action='store_true',help='Compile all effective scripts/results from BTWQuest.esp')
    parser.add_argument('--alternatives',action='store_true',help='Compile the actual alternative ESP scripts/results')
    parser.add_argument('--policy',action='store_true',help='Compile the actual new policy ESP scripts/results')
    parser.add_argument('--review-all', action='store_true',
                        help='Include preserved originals from the 273 review and its extra dependencies')
    parser.add_argument('--originals', action='store_true',
                        help='Check original review scripts before applying changes')
    parser.add_argument('--output', type=Path,
                        help='Optional compiler log destination; the standard summary is still written')
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    upstream = json.loads((root / 'validation/mwscript_upstream.json').read_text())
    for name, expected in upstream['sha256'].items():
        assert digest(args.upstream / name) == expected, 'Upstream source changed: ' + name
    plan = json.loads((root / 'source/quests/reviewed_rules.json').read_text())
    ids = {'player'}
    journals = set()
    globals_ = {}
    locals_ = {}
    refs = {}
    # Iterate in the validated master load order. Later records override earlier members.
    for master in plan['masters']+([{'file':'BTWQuest.esp','sha256':digest(root/'client/BTWQuest.esp')}] if args.unified else []):
        path = root/'client/BTWQuest.esp' if master['file']=='BTWQuest.esp' else args.plugins / master['file']
        assert digest(path) == master['sha256'], 'Master source changed: ' + str(path)
        for tag, flags, subs, offset in records(path):
            data = dict(subs)
            if flags & 0x20 or b'DELE' in data:
                continue
            if tag == b'SCPT':
                name = norm(text(data[b'SCHD'][:32]))
                ids.add(name)
                locals_[name] = [(norm(n), t[0].lower()) for t, n in re.findall(
                    r'^\s*(short|long|float)\s+([^\s;]+)', text(data.get(b'SCTX', b'')), re.I | re.M)]
            elif b'NAME' in data:
                name = norm(text(data[b'NAME']))
                ids.add(name)
                if tag == b'GLOB':
                    globals_[name] = text(data[b'FNAM'])
                if tag == b'DIAL' and data.get(b'DATA') == b'\x04':
                    journals.add(name)
                if b'SCRI' in data:
                    refs[name] = norm(text(data[b'SCRI']))
    with tempfile.TemporaryDirectory(prefix='btwquest_compiler_') as temporary:
        temp = Path(temporary)
        context = temp / 'context.tsv'
        rows = ['I\t' + n for n in ids] + ['J\t' + n for n in journals]
        rows += ['G\t' + n + '\t' + t for n, t in globals_.items()]
        for name, variables in locals_.items():
            rows += ['M\t' + name + '\t' + n + '\t' + t + '\t0' for n, t in variables]
        for name, script in refs.items():
            rows += ['M\t' + name + '\t' + n + '\t' + t + '\t1'
                     for n, t in locals_.get(script, [])]
        context.write_text('\n'.join(sorted(rows)) + '\n', encoding='utf-8')
        executable = args.compiler.resolve() if args.compiler else temp / 'compile_mwscript'
        if not args.compiler:
            cpp = sorted(f for f in (args.upstream / 'components/compiler').glob('*.cpp')
                         if f.name != 'streamerrorhandler.cpp')
            cpp.append(args.upstream / 'components/misc/messageformatparser.cpp')
            subprocess.run(['g++', '-std=c++17', '-O1', '-I' + str(args.upstream),
                            str(root / 'source/tests/compile_mwscript.cpp'),
                            *map(str, cpp), '-o', str(executable)], check=True)
        assert executable.is_file(), 'Compiler executable is missing: ' + str(executable)
        # Canonical patches always win over originals. The setdefault also picks up all
        # preserved candidates and the 18 extra dependency originals without duplicates.
        files = {norm(rule['script']): root / 'source/quests' / (rule['script'] + '.mwscript')
                 for rule in plan['rules']}
        original_files = sorted((root / 'source/review273/originals').glob('*.mwscript'))
        if args.originals:
            files = {norm(path.stem): path for path in original_files}
        elif args.review_all:
            for path in original_files:
                files.setdefault(norm(path.stem), path)
        for path in files.values():
            assert path.is_file(), 'Compiler input is missing: ' + str(path)
        info_files = []
        if not args.originals and plan.get('dialogue_rules'):
            wanted = {(norm(rule['topic']), str(rule['info'])) for rule in plan['dialogue_rules']}
            topic = None
            for tag, flags, subs, offset in records(root / ('client/BTWQuest.esp' if args.unified else 'source/legacy_plugins/BTWQuestSimple.esp.bin')):
                data = dict(subs)
                if tag == b'DIAL':
                    topic = norm(text(data[b'NAME']))
                elif tag == b'INFO' and (topic, text(data[b'INAM'])) in wanted:
                    result = text(data.get(b'BNAM', b''))
                    if not result:
                        continue
                    actor = norm(text(data.get(b'ONAM', b'')))
                    declarations = [{'s': 'short', 'l': 'long', 'f': 'float'}[t] + ' ' + n
                                    for n, t in locals_.get(refs.get(actor, ''), [])]
                    # INFO code shares its filtered NPC script locals. Nothing is attached
                    # to the live game: these wrappers exist only in this temporary folder.
                    target = temp / ('info_' + str(len(info_files)) + '_' + text(data[b'INAM']) + '.mwscript')
                    target.write_text('Begin BTW_InfoCheck\n' + '\n'.join(declarations)
                                      + '\n' + result + '\nEnd\n', encoding='utf-8')
                    info_files.append(target)
        if args.policy or args.alternatives or args.unified:
            files={};info_files=[]
            for tag,flags,subs,offset in records(root/'client'/('BTWQuest.esp' if args.unified else 'BTWQuestAlternatives.esp' if args.alternatives else 'BTWQuestPolicy.esp')):
                data=dict(subs)
                if tag==b'SCPT':
                    name=norm(text(data[b'SCHD'][:32]));path=temp/('policy_'+name+'.mwscript')
                    path.write_text(text(data[b'SCTX']),encoding='utf-8');files[name]=path
                elif tag==b'INFO':
                    result=text(data.get(b'BNAM',b''))
                    if not result:continue
                    actor=norm(text(data.get(b'ONAM',b'')))
                    declarations=[{'s':'short','l':'long','f':'float'}[t]+' '+n for n,t in locals_.get(refs.get(actor,''),[])]
                    path=temp/('policy_info_'+text(data[b'INAM'])+'.mwscript')
                    path.write_text('Begin BTW_InfoCheck\n'+'\n'.join(declarations)+'\n'+result+'\nEnd\n',encoding='utf-8');info_files.append(path)
        result = subprocess.run([str(executable), str(context),
                                 *[str(files[name]) for name in sorted(files)], *map(str, info_files)],
                                text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        log = args.output or root / ('validation/mwscript_unified_compile.txt' if args.unified else 'validation/mwscript_alternatives_compile.txt' if args.alternatives else 'validation/mwscript_policy_compile.txt' if args.policy else 'validation/mwscript_compile.txt')
        log.parent.mkdir(parents=True, exist_ok=True)
        log.write_text(result.stdout, encoding='utf-8')
        match = re.search(r'; (\d+) failed\s*$', result.stdout)
        assert match, 'Compiler did not produce its completion report; inspect ' + str(log)
        summary = {'upstream_commit': upstream['commit'],
                   'compiler_sha256': digest(executable),
                   'scripts': len(files),
                   'includes_preserved_reviewed_candidates': bool(args.review_all),
                   'dialogue_result_wrappers': len(info_files),
                   'compiler_inputs': len(files) + len(info_files),
                   'failed': int(match.group(1)),
                   'mode': 'Actual pinned TES3MP compiler; no interpreter/world/game execution'}
        (root / ('validation/mwscript_unified_compile_summary.json' if args.unified else 'validation/mwscript_alternatives_compile_summary.json' if args.alternatives else 'validation/mwscript_policy_compile_summary.json' if args.policy else 'validation/mwscript_compile_summary.json')).write_text(
            json.dumps(summary, indent=2) + '\n', encoding='utf-8')
        print(result.stdout)
        if result.returncode or summary['failed']:
            raise SystemExit('MWScript compilation failed; inspect ' + str(log))


if __name__ == '__main__':
    main()
