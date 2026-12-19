"""R40 receive-only effects prototype. No radio access without --live."""
import argparse
import contextlib
import hashlib
import math
import os
import socket
import struct
import tempfile
import time
from collections import deque
from pathlib import Path

import k4_listen as dvr

RATE = 12000
SLOT = Path('/var/local/dvr/m8')
PRIME = 24 * 128
CHUNK = 6 * 128
LEAD = .155


class Mixer:
    def __init__(self):
        self.clips = {}
        self.pending = deque(maxlen=16)
        self.voices = []

    def load(self, name, path):
        data = dvr.from_wav(path)
        self.clips[name] = tuple(((x & 0xffffff) ^ 0x800000) - 0x800000
                                 for x, in struct.iter_unpack('<I', data[4:]))

    def trigger(self, name):
        self.pending.append(self.clips[name])

    def render(self, size):
        for _ in range(len(self.pending)):
            self.voices.append((self.pending.popleft(), 0))
        self.voices = self.voices[-8:]
        out = [0] * size
        for clip, pos in self.voices:
            for i, x in enumerate(clip[pos:pos+size]):
                out[i] += x
        self.voices = [(clip, pos+size) for clip, pos in self.voices
                       if pos+size < len(clip)]
        return dvr.encode(max(-520000, min(520000, x)) for x in out)


@contextlib.contextmanager
def ram_slot(root, slot, gain=1):
    if gain not in (1,2,3):
        raise ValueError('Expected a gain of 1, 2 or 3')
    with tempfile.TemporaryDirectory(dir=str(root), prefix='k4fx-') as folder:
        target = Path(folder)/'audio'
        staging = Path(folder)/'next'
        def publish(data):
            dvr.validate(data)
            if gain!=1:
                data=amplify(data,gain)
            with staging.open('xb') as f:
                f.write(data)
            os.replace(staging, target)
            if os.readlink(slot) != str(target) or not slot.samefile(target):
                raise RuntimeError('Slot changed')
        target.write_bytes(dvr.encode([0]*128))
        os.symlink(target, slot)
        try:
            yield publish
        finally:
            if slot.is_symlink() and os.readlink(slot) == str(target):
                slot.unlink()


def amplify(data,gain):
    # Validated peaks <= 2**19. Even 3x stays below 19% of 24-bit full scale.
    pcm=bytearray(data)
    for offset in range(4,len(pcm),4):
        word,=struct.unpack_from('<I',pcm,offset)
        sample=((word & 0xffffff)^0x800000)-0x800000
        struct.pack_into('<I',pcm,offset,0x20000000 | ((sample*gain)&0xffffff))
    return bytes(pcm)


def status(s, play=False):
    s.sendall((b'DAML80;' if play else b'') + b'DA;TQ;')
    reply = b''
    while reply.count(b';') < 2:
        part = s.recv(128)
        if not part or len(reply) > 256:
            raise RuntimeError('CAT framing error')
        reply += part
    state, tx, extra = reply.split(b';')
    if extra or tx != b'TQ0' or not (state == b'DA0' or state.startswith(b'DAPS')):
        raise RuntimeError(reply)
    return state.decode()


def demo():
    m = Mixer()
    for name, hz, duration, sweep, peak in [
            ('bass',330,.65,0,160000), ('zap',1400,.18,-5200,170000),
            ('bell',740,.42,0,150000)]:
        length = int(RATE*duration)
        m.clips[name] = tuple(int(peak * min(1,i/60) * (1-i/length) *
            math.sin(2*math.pi*(hz*i/RATE + sweep*(i/RATE)**2/2)))
            for i in range(length))
    return m


def demo_events(m, i):
    if i < 21 and i%12 in (0,6):
        m.trigger('bass')
    if i < 26 and i%12 in (1,3,5,7):
        m.trigger('zap')
    if i < 23 and i%12 == 4:
        m.trigger('bell')


def run(m, count=30, live=False, events=None):
    """Bounded worker. Trigger from another thread or a nonblocking event callback."""
    if not 1 <= count <= 900:
        raise ValueError('Expected 1 to 900 chunks')
    with contextlib.ExitStack() as stack:
        if live:
            if hashlib.sha256(Path('/usr/sbin/ksrv').read_bytes()).hexdigest() != dvr.R40:
                raise RuntimeError('Unexpected firmware')
            if not any(line.split()[1:3] == ['/dev/shm','tmpfs']
                       for line in Path('/proc/mounts').read_text().splitlines()):
                raise RuntimeError('Need tmpfs')
            if len(Path('/proc/swaps').read_text().splitlines()) > 1:
                raise RuntimeError('Swap enabled')
            s = stack.enter_context(socket.create_connection(('::1',9200), .5))
            s.setsockopt(socket.IPPROTO_TCP,socket.TCP_NODELAY,1)
            if status(s) != 'DA0':
                raise RuntimeError('DVR busy')
            publish = stack.enter_context(ram_slot('/dev/shm',SLOT))
        start = time.monotonic()
        sent = 0
        for i in range(count):
            if live:
                due = start + sent/RATE - LEAD
                time.sleep(max(0,due-time.monotonic()))
                before = status(s)
                if (i == 0) != (before == 'DA0'):
                    raise RuntimeError('Unexpected audio start or underrun')
            if events:
                events(m, i)
            n = CHUNK if i else PRIME
            data = m.render(n)
            sent += n
            dvr.validate(data)
            if live:
                publish(data)
                if i and time.monotonic()-due > .100:
                    raise RuntimeError('Late audio block, ending stream')
                after = status(s,True)
                if not i:
                    start = time.monotonic()
                if after == 'DA0':
                    raise RuntimeError('Playback not observed')
        if live:
            for _ in range(90):
                time.sleep(.025)
                state = status(s)
                if state == 'DA0':
                    print('idle',round(1000*(time.monotonic()-start)))
                    return
            raise RuntimeError('Still busy')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--live',action='store_true')
    options = parser.parse_args()
    run(demo(), live=options.live, events=demo_events)
    print('Demo complete' if options.live else 'Offline demo validated')
