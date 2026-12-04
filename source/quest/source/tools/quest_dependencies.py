"""Read-only dependency graph and TES3 placement index, no third-party modules.

Uses the same strict decoder as quest_catalog. Coordinates are plugin placements,
not the current multiplayer state. Does not execute or rewrite MWScript.
"""
from collections import defaultdict, deque, Counter
import base64
import hashlib
import json
import math
import struct

ENTITY_TAGS = {b'NPC_', b'CREA', b'CONT', b'ACTI', b'DOOR', b'STAT', b'MISC',
               b'WEAP', b'ARMO', b'CLOT', b'REPA', b'APPA', b'LOCK', b'PROB',
               b'INGR', b'BOOK', b'ALCH', b'LIGH', b'LEVI', b'LEVC', b'SPEL'}

def finite_vector(value):
    if len(value) != 24:
        raise ValueError('position DATA must have 6 floats')
    values = list(struct.unpack('<6f', value))
    if not all(math.isfinite(x) for x in values):
        raise ValueError('nonfinite position')
    return {'position': values[:3], 'rotation_radians': values[3:]}

class DependencyIndex:
    def __init__(self, decode, norm, tokenize, encoding, scoped_references=False):
        self.decode, self.norm, self.tokenize, self.encoding = decode, norm, tokenize, encoding
        self.entities, self.references, self.cells, self.bytecode = {}, {}, {}, {}
        self.scoped_references = scoped_references
        self.masters, self.plugin = [], ''
        self.warnings = []
        self.moves = {}
        self.terrain=set()

    def text(self, value):
        text = self.decode(value, self.encoding)
        # Decoder errors are never replaced with '?' or U+FFFD.
        if text.encode(self.encoding) != value.rstrip(b'\0'):
            raise ValueError('text does not round-trip in source encoding')
        return text

    def refkey(self, raw):
        slot = raw >> 24
        origin = self.masters[slot-1] if 0 < slot <= len(self.masters) else self.plugin
        index = raw & 0xffffff if 0 < slot <= len(self.masters) else raw
        return self.norm(origin) + ':' + str(index), origin, index

    def consume(self, tag, flags, subs, offset, plugin):
        if tag == b'TES3':
            self.plugin = plugin
            self.masters = [self.text(v) for k, v in subs if k == b'MAST']
            return
        if tag == b'CELL':
            self.cell(subs, offset, flags)
            return
        d = dict(subs)
        if tag==b'LAND'and b'INTV'in d and len(d[b'INTV'])==8:
            point=struct.unpack('<ii',d[b'INTV'])
            if b'DELE'in d or flags&0x20:self.terrain.discard(point)
            else:self.terrain.add(point)
        if tag == b'SCPT' and b'SCHD' in d:
            key = self.norm(self.text(d[b'SCHD'][:32]))
            self.bytecode[key] = {'compiled_base64': base64.b64encode(d.get(b'SCDT', b'')).decode(),
                                  'locals_base64': base64.b64encode(d.get(b'SCVR', b'')).decode()}
        if tag not in ENTITY_TAGS or b'NAME' not in d:
            return
        ident = self.text(d[b'NAME']); key = self.norm(ident)
        if b'DELE' in d or flags & 0x20:
            self.entities.pop(key, None)
            return
        inventory, spells = [], []
        for k, v in subs:
            if k == b'NPCO':
                if len(v) != 36:
                    raise ValueError('NPCO must have count and 32-byte id')
                inventory.append({'id': self.text(v[4:]), 'count': struct.unpack('<i', v[:4])[0]})
            elif k == b'NPCS':
                spells.append(self.text(v))
        entity = {'id': ident, 'type': tag.decode(), 'plugin': plugin, 'offset': offset,
                  'name': self.text(d.get(b'FNAM', b'')), 'script': self.text(d.get(b'SCRI', b'')),
                  'inventory': inventory, 'spells': spells}
        if tag == b'NPC_':
            entity.update({name: self.text(d.get(k, b'')) for k, name in
                           [(b'RNAM', 'race'), (b'CNAM', 'class'), (b'ANAM', 'faction')]})
        if tag in (b'LEVI', b'LEVC'):
            member_tag = b'INAM' if tag == b'LEVI' else b'CNAM'
            entity['leveled_members'] = [self.text(v) for k, v in subs if k == member_tag]
        self.entities[key] = entity

    def cell(self, subs, offset, flags):
        # CELL header DATA is not the DATA at the end of each CellRef.
        split = next((i for i, (k, v) in enumerate(subs) if k in (b'FRMR', b'MVRF')), len(subs))
        header = dict(subs[:split])
        if b'DATA' not in header or len(header[b'DATA']) != 12:
            raise ValueError('CELL header DATA must have flags,x,y')
        bits, x, y = struct.unpack('<Iii', header[b'DATA'])
        name = self.text(header.get(b'NAME', b'')); interior = bool(bits & 1)
        key = 'interior:' + self.norm(name) if interior else f'exterior:{x},{y}'
        cell = {'key': key, 'name': name, 'interior': interior,
                'grid': None if interior else [x, y], 'plugin': self.plugin,
                'region': self.text(header.get(b'RGNN', b'')), 'offset': offset,
                'deleted': b'DELE' in header or bool(flags & 0x20)}
        self.cells[key] = cell
        current = None
        def finish():
            if current is not None:
                storage=(key+'|'if self.scoped_references else '')+current['key']
                old=self.references.get(storage,{})
                value={**old,**current}
                if not value['id']and old.get('id'):value['id']=old['id']
                self.references[storage]=value
        i = split
        while i < len(subs):
            tag, value = subs[i]; i += 1
            if tag == b'MVRF':
                finish(); current = None
                if len(value) != 4:
                    raise ValueError('MVRF must have 4 bytes')
                moved_key, _, _ = self.refkey(struct.unpack('<I', value)[0])
                if i < len(subs) and subs[i][0] == b'CNDT':
                    if len(subs[i][1]) != 8:
                        raise ValueError('CNDT must have grid x,y')
                    target = list(struct.unpack('<ii', subs[i][1])); i += 1
                    storage=(key+'|'if self.scoped_references else '')+moved_key
                    self.moves[storage] = {'key': f'exterior:{target[0]},{target[1]}', 'grid': target}
            elif tag == b'FRMR':
                finish()
                if len(value) != 4:
                    raise ValueError('FRMR must have 4 bytes')
                refkey, origin, index = self.refkey(struct.unpack('<I', value)[0])
                current = {'key': refkey, 'origin_plugin': origin, 'origin_index': index,
                           'override_plugin': self.plugin, 'cell': key, 'id': '', 'deleted': cell['deleted']}
            elif current is not None:
                if tag == b'NAME': current['id'] = self.text(value)
                elif tag == b'DATA': current.update(finite_vector(value))
                elif tag == b'DELE': current['deleted'] = True
                elif tag == b'DODT': current['door_destination'] = finite_vector(value)
                elif tag == b'XSCL': current['scale'] = struct.unpack('<f', value)[0]
                elif tag in (b'ANAM', b'CNAM', b'BNAM', b'KNAM', b'TNAM', b'DNAM'):
                    names = {b'ANAM':'owner', b'CNAM':'faction', b'BNAM':'global', b'KNAM':'key_id',
                             b'TNAM':'trap_spell', b'DNAM':'destination_cell'}
                    current[names[tag]] = self.text(value)
        finish()

    def referenced(self, text, known):
        # Exact known identifiers only; quoted strings are kept as one token.
        # This is a conservative static graph, not an MWScript interpreter.
        result = set()
        for line in text.splitlines():
            for token in self.tokenize(line):
                key = self.norm(token)
                if key in known: result.add(key)
                if '.' in key and key.split('.', 1)[0] in known:
                    result.add(key.split('.', 1)[0])
        return result

    def operations(self, locator, text):
        """Preserve location/kill/item operations, including nonliteral operands.

        Numbered lines and original source remain authoritative. We deliberately
        do not turn dynamic variable operands into invented world coordinates.
        """
        result = []
        commands = {'positioncell','position','placeitem','placeitemcell','placeatpc','placeatme',
                    'setpos','getpos','aifollow','aifollowcell','aiescort','aiescortcell','aitravel',
                    'getdeadcount','getitemcount','additem','removeitem','getjournalindex','journal',
                    'setjournalindex','startscript','stopscript','getpccell','cellchanged'}
        for number, line in enumerate(text.splitlines(), 1):
            ts = self.tokenize(line)
            low = [self.norm(t) for t in ts]
            for i, command in enumerate(low):
                if command not in commands: continue
                target = ts[i-2] if i >= 2 and ts[i-1] == '->' else None
                operation = {'source':locator, 'line':number, 'command':command,
                             'target':target, 'operands':ts[i+1:], 'source_text':line}
                if command in {'placeitem','placeitemcell','placeatpc','placeatme','getdeadcount',
                               'getitemcount','additem','removeitem'} and len(ts)>i+1:
                    operation['referenced_id']=ts[i+1]
                # The x/y/z/rot format is verified against TES3MP MWScript
                # opcodes; nonliteral values are kept only as source operands.
                args = ts[i+1:]
                try:
                    if command in ('position','positioncell') and len(args)>=4:
                        xyz = [float(v) for v in args[:3]]; angle=float(args[3])
                        if all(math.isfinite(v) for v in xyz+[angle]):
                            operation['literal_position']=xyz
                            operation['rotation_argument']=angle
                            if target is not None:
                                operation['rotation_z_degrees']=angle if self.norm(target)=='player'else angle/60
                            else:operation['rotation_units']='degrees_for_player_arcminutes_for_other_references'
                            if command=='positioncell' and len(args)>=5: operation['cell_name']=args[4]
                except ValueError: pass
                result.append(operation)
        return result

    def export(self, out, dialogs, scripts, quests, globals_set, audit):
        out = out / 'audit'
        known = set(self.entities) | set(scripts)
        actor_scripts = defaultdict(set)
        for key, entity in self.entities.items():
            if entity['script']: actor_scripts[self.norm(entity['script'])].add(key)
        script_deps = {k: self.referenced(v['source'], known) for k, v in scripts.items()}
        adjacency = defaultdict(set)
        for k, values in script_deps.items(): adjacency[k] |= values | actor_scripts[k]
        for key, entity in self.entities.items():
            if entity['script']: adjacency[key].add(self.norm(entity['script']))
            adjacency[key] |= {self.norm(v['id']) for v in entity['inventory']}
            adjacency[key] |= {self.norm(v) for v in entity.get('leveled_members', []) + entity['spells']}
        origins = {}
        direct_by_quest = defaultdict(set)
        referenced_quests = set(q['key'] for q in quests)
        for key, script in scripts.items():
            refs = self.referenced(script['source'], referenced_quests)
            for q in refs: direct_by_quest[q].add(key)
        for key, dialog in dialogs.items():
            if dialog.get('deleted'): continue
            for info in dialog['infos'].values():
                if info['deleted']: continue
                origin = 'INFO:' + dialog['id'] + ':' + info['id']
                deps = self.referenced(info['script'], known)
                if info['actor']: deps.add(self.norm(info['actor']))
                for condition in info['conditions']:
                    if condition['name'] in known: deps.add(condition['name'])
                origins[origin] = deps
        placement_by_id = defaultdict(list)
        for storage,ref in self.references.items():
            if storage in self.moves:
                ref['moved_target'] = self.moves[storage]
                ref['cell'] = self.moves[storage]['key']
            if not ref['deleted'] and ref['id']:
                placement_by_id[self.norm(ref['id'])].append(ref)
        selected, selected_scripts, quest_graph = set(), set(), []
        for q in quests:
            seeds = set(direct_by_quest[q['key']])
            for origin in q['evidence']:
                if origin.startswith('SCPT:'): seeds.add(self.norm(origin[5:]))
                else: seeds |= origins.get(origin, set())
            visited, queue = set(), deque(sorted(seeds))
            while queue:
                key = queue.popleft()
                if key in visited: continue
                visited.add(key)
                queue.extend(sorted(adjacency.get(key, set()) - visited))
            entities = sorted(visited & set(self.entities))
            scpts = sorted(visited & set(scripts))
            selected.update(entities); selected_scripts.update(scpts)
            graph = {'quest': q['id'], 'direct_ids': sorted(seeds), 'entity_ids': entities,
                     'script_ids': scpts, 'placement_count': sum(len(placement_by_id[k]) for k in entities),
                     'nonliteral_dependencies': 'Dynamic expressions and native extension functions require runtime review.'}
            quest_graph.append(graph)
            q['dependency_graph'] = {'entities': len(entities), 'scripts': len(scpts),
                                     'placements': graph['placement_count']}
        entities = {k: self.entities[k] for k in sorted(selected)}
        exported_scripts = {k: dict(scripts[k], **self.bytecode.get(k, {})) for k in sorted(selected_scripts)}
        placements = [r for key in sorted(selected) for r in placement_by_id[key]]
        used_cells = {r['cell'] for r in placements}
        objects = {'entities.json': entities, 'placements.json': placements,
                   'cells.json': {k:self.cells[k] for k in sorted(used_cells) if k in self.cells},
                   'quest_dependencies.json': quest_graph, 'scripts.json': exported_scripts}
        operations=[]
        for key, script in exported_scripts.items(): operations.extend(self.operations('SCPT:'+key,script['source']))
        for dialog in dialogs.values():
            if dialog.get('deleted'): continue
            for info in dialog['infos'].values():
                if not info['deleted']:
                    operations.extend(self.operations('INFO:'+dialog['id']+':'+info['id'],info['script']))
        objects['script_operations.json']=operations
        unresolved=[]
        for op in operations:
            ident=op.get('referenced_id')
            if ident and self.norm(ident) not in self.entities and self.norm(ident)!='player':
                unresolved.append({'id':ident,'source':op['source'],'line':op['line'],'command':op['command']})
            target=op.get('target')
            if target and self.norm(target) not in self.entities and self.norm(target)!='player':
                unresolved.append({'id':target,'source':op['source'],'line':op['line'],'command':'explicit_target'})
        objects['unresolved_ids.json']=unresolved
        for name, value in objects.items():
            (out / name).write_text(json.dumps(value, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
        audit['dependencies'] = {'entities': len(entities), 'scripts': len(exported_scripts),
                                 'placements': len(placements), 'cells': len(used_cells),
                                 'entity_types': dict(Counter(e['type'] for e in entities.values())),
                                 'positions_are': 'Static plugin placements; live server changes are not included.',
                                 'scope': 'Conservative transitive static closure, not proof that every dynamic dependency is known.'}
        audit['dependencies']['script_operations']=len(operations)
        audit['dependencies']['unresolved_id_uses']=len(unresolved)
        # Store original bytes for every extracted text fragment in a separate
        # JSONL for reversible audits without bloating the DLL/server profile.
        n, russian = 0, 0
        with (out / 'text_roundtrip.jsonl').open('w', encoding='utf-8', newline='\n') as f:
            def emit(locator, field, text):
                nonlocal n, russian
                raw = text.encode(self.encoding, 'strict')
                assert raw.decode(self.encoding, 'strict') == text
                n += 1; russian += any('\u0400' <= ch <= '\u04ff' for ch in text)
                f.write(json.dumps({'record':locator, 'field':field, 'text':text,
                                    'source_hex':raw.hex(), 'encoding':self.encoding}, ensure_ascii=False) + '\n')
            for dialog in dialogs.values():
                if dialog.get('deleted'): continue
                emit('DIAL:' + dialog['id'], 'id', dialog['id'])
                for info in dialog['infos'].values():
                    if not info['deleted']:
                        for field in ('text','script','actor'):
                            emit('INFO:' + info['id'], field, info[field])
            for key, script in exported_scripts.items(): emit('SCPT:' + key, 'source', script['source'])
            for key, entity in entities.items():
                for field in ('id','name','script'): emit('ENTITY:' + key, field, entity[field])
        audit['text_roundtrip'] = {'fragments':n, 'cyrillic_fragments':russian, 'failures':0,
                                   'source_encoding':self.encoding, 'output_encoding':'UTF-8',
                                   'unicode_normalization':False, 'replacement_decoding':False}
        from quest_markers import build_markers
        build_markers(self,dialogs,scripts,quests,out.parent,audit)
        return audit
