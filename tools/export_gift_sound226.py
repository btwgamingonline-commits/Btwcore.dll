"""Export the project's existing confirmation PCM (clip 6) for legacy clients.

The current Core plays the embedded copy. TES3MP 0.8.1 PlaySpeech expects a
path relative to Sound/, so older clients can use this WAV without WinMM.
"""
import hashlib
import re
import struct
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def export(source, output):
    match = re.search(r'static const short audioSource121_6\[(\d+)\]=\{(.*?)\};', source, re.S)
    if not match:
        raise ValueError('Embedded purchase confirmation clip not found')
    samples = [int(x) for x in re.findall(r'-?\d+', match.group(2))]
    assert len(samples) == int(match.group(1)) and 0 < len(samples) <= 110250
    pcm = struct.pack('<%dh' % len(samples), *samples)
    output = Path(output)
    output.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(output), 'wb') as sound:
        sound.setnchannels(1)
        sound.setsampwidth(2)
        sound.setframerate(22050)
        sound.writeframes(pcm)
    return hashlib.sha256(pcm).hexdigest(), hashlib.sha256(output.read_bytes()).hexdigest()


if __name__ == '__main__':
    header = ROOT/'source/audio119/pcm121.h'
    dest = ROOT/'client/Data Files/Sound/btw_gift/confirm.wav'
    pcm, wav = export(header.read_text(), dest)
    print('Gift confirmation PCM SHA-256:', pcm)
    print('WAV SHA-256:', wav)
