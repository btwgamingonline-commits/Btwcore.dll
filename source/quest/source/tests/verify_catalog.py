"""Verify all exported source-byte roundtrips and input hashes, not samples."""
import argparse
import hashlib
import json
from pathlib import Path

def main():
    ap=argparse.ArgumentParser();ap.add_argument('project',type=Path);ap.add_argument('plugins',type=Path)
    args=ap.parse_args();audit=args.project/'audit'
    assert not(args.project/'.btwquest_catalog_in_progress').exists(),'Catalog generation has not finished'
    summary=json.loads((audit/'summary.json').read_text(encoding='utf-8'))
    fragments=cyrillic=0
    with (audit/'text_roundtrip.jsonl').open(encoding='utf-8')as f:
        for line in f:
            row=json.loads(line);raw=bytes.fromhex(row['source_hex'])
            assert raw.decode(row['encoding'],'strict')==row['text']
            assert row['text'].encode(row['encoding'],'strict')==raw
            fragments+=1;cyrillic+=any('\u0400'<=x<='\u04ff'for x in row['text'])
    assert fragments==summary['text_roundtrip']['fragments']
    assert cyrillic==summary['text_roundtrip']['cyrillic_fragments']
    for source in summary['sources']:
        assert hashlib.sha256((args.plugins/source['file']).read_bytes()).hexdigest()==source['sha256']
    entities=json.loads((audit/'entities.json').read_text(encoding='utf-8'))
    placements=json.loads((audit/'placements.json').read_text(encoding='utf-8'))
    assert len(placements)==summary['dependencies']['placements']
    ascii_lower=str.maketrans('ABCDEFGHIJKLMNOPQRSTUVWXYZ','abcdefghijklmnopqrstuvwxyz')
    for ref in placements:
        assert ref['id'].translate(ascii_lower) in entities
        assert not ref['deleted']
    print('PASS',fragments,'text roundtrips;',cyrillic,'Cyrillic fragments;',len(placements),'placements; original input SHA-256 unchanged')

if __name__=='__main__':main()
