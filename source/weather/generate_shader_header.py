"""Embed editable GLSL in the DLL; no runtime shader-file reads."""
from pathlib import Path
import json

root = Path(__file__).resolve().parent
out = ['/* Generated from the editable vertex/fragment shaders. Do not edit. */']
for name, path in [('weather_vertex', 'shaders/clouds.vert'), ('weather_fragment', 'shaders/clouds.frag')]:
    text = (root / path).read_text(encoding='utf-8')
    out += ['static const char ' + name + '[] =', *[json.dumps(line + '\n') for line in text.splitlines()], ';']
(root / 'shader_source.h').write_text('\n'.join(out) + '\n', encoding='utf-8')
