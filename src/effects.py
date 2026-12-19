"""R40 game worker. Only CAT writes are listen commands for our own RAM slot."""
import hashlib
import math
import os
import random
import socket
import sys
import time
from pathlib import Path
import k4_ram_audio as fx


# Each step contains a bass note and a lead. Zeroes are rests.
# The audio sample clock drives the sequence independently of display timing.
patterns = {
    'G': (174, [48,0,55,0,51,0,58,55,46,0,53,0,43,0,50,0],
          [72,79,75,82,79,0,75,0,70,0,77,74,0,67,0,0]),
    'C': (130, [50,57,62,57,53,60,65,60,55,62,67,62,57,64,69,64],
          [74,0,77,81,84,0,81,77,79,0,83,86,85,81,76,0]),
    'P': (120, [48,55,60,0,53,60,65,0,55,62,67,0,60,0,0,0],
          [72,76,79,84,81,84,88,89,86,83,79,83,84,88,91,96]),
    'R': (150, [48,0,55,0,53,0,48,0], [76,79,84,0,81,77,72,0]),
    'T': (113, [42,0,54,49,0,54,0,49,45,0,57,52,0,52,54,0],
          [0,73,0,78,0,0,85,0,0,76,0,81,80,0,73,0]),
    'N': (154, [45,45,52,57,45,52,57,52,41,41,48,53,43,50,55,50],
          [69,0,0,76,0,72,0,0,65,0,72,0,67,0,74,71]),
    'L': (144, [48,55,0,57,58,57,55,0,53,60,0,62,55,0,50,55],
          [0,0,76,79,81,0,79,76,0,77,81,84,83,0,79,0,
           72,0,76,0,79,81,0,84,81,0,77,76,74,71,72,0])
}

class ArcadeMixer(fx.Mixer):
    def __init__(self):
        super().__init__()
        self.track = '-'
        self.position = 0
        self.notes = {}
        for _, bass, lead in patterns.values():
            for note in bass+lead:
                if note and note not in self.notes:
                    rate = 2*math.pi*440*2**((note-69)/12)/fx.RATE
                    gain = 103000 if note<69 else 76000
                    length = round(fx.RATE*.104)
                    self.notes[note] = tuple(round(gain*min(1,i/36,(length-i-1)/95)
                        * (1-.48*i/length) * (math.sin(rate*i)+.22*math.sin(3*rate*i)))
                        for i in range(length))

    def select(self, key):
        self.track = key
        self.position = 0

    def render(self, size):
        if self.track in patterns:
            ms,bass,lead = patterns[self.track]
            step = ms*fx.RATE//1000
            buf = [0]*size
            offset = 0
            while offset<size:
                index,phase = divmod(self.position,step)
                if self.track in 'PR' and index>=len(lead):
                    self.track = '-'
                    break
                count = min(size-offset,step-phase)
                for seq in (bass,lead):
                    note = self.notes.get(seq[index%len(seq)],())
                    for i,x in enumerate(note[phase:phase+count]):
                        buf[offset+i] += x
                offset += count
                self.position += count
            self.pending.append(buf)
        return super().render(size)



def synth():
    m = ArcadeMixer()
    rng = random.Random(730)
    for key, duration, start, end, level, noise in [
        ('s', .14, 1570, 410, 290000, 0), ('h', .21, 490, 95, 350000, .48),
        ('d', .54, 255, 54, 410000, .68), ('b', .34, 660, 1320, 300000, 0),
        ('w', .62, 440, 880, 310000, 0)]:
        phase = 0
        clip = []
        n = round(fx.RATE * duration)
        for i in range(n):
            t = i/n
            hz = start + (end-start)*t
            if key == 'w':
                hz = (440,554,659,880)[int(t*4)]
            phase += 2*math.pi*hz/fx.RATE
            x = math.sin(phase)*(1-noise) + noise*rng.uniform(-1,1)
            clip.append(round(x*level*min(1,i/32)*(1-t)**.7))
        m.clips[key] = tuple(clip)
    # Pitched drum with an octave overtone for small radio speakers.
    for key,hz in zip('0123',(182,137,162,121)):
        clip=[]
        for i in range(round(.106*fx.RATE)):
            t=i/fx.RATE
            phase=2*math.pi*(hz*t+1.6*(1-math.exp(-88*t)))
            tone=.67*math.sin(phase)+.33*math.sin(phase*2)
            # About +6 dB RMS for the march. Sustain the body of each beat
            # so the attack still leaves room for a simultaneous laser.
            env=min(1,i/28)*math.exp(-10*t)*min(1,(.106-t)/.012)
            clip.append(round(280000*tone*env))
        m.clips[key]=tuple(clip)
    return m


def check(s, play=False):
    s.sendall((b'DAML80;' if play else b'')+b'DA;TQ;TS;')
    data = b''
    while data.count(b';') < 3:
        part = s.recv(128)
        if not part or len(data)>256:
            raise RuntimeError('CAT unavailable')
        data += part
    da, tx, test, extra = data.split(b';')
    if extra or tx not in (b'TQ0', b'TQ1') or test not in (b'TS0', b'TS1'):
        raise RuntimeError('Cannot verify radio status')
    if tx != b'TQ0':
        raise RuntimeError('Radio is transmitting')
    if test != b'TS1':
        raise RuntimeError('TX TEST is off')
    if da == b'DA0':
        return False
    if not da.startswith(b'DAPS'):
        raise RuntimeError('DVR busy')
    return True


def main():
    if hashlib.sha256(Path('/usr/sbin/ksrv').read_bytes()).hexdigest()!=fx.dvr.R40:
        raise RuntimeError('Requires R40')
    if not any(l.split()[1:3]==['/dev/shm','tmpfs'] for l in Path('/proc/mounts').read_text().splitlines()):
        raise RuntimeError('No RAM filesystem')
    if len(Path('/proc/swaps').read_text().splitlines())>1:
        raise RuntimeError('Swap enabled')
    m = synth()
    os.set_blocking(0,False)
    with socket.create_connection(('::1',9200), .45) as s:
        s.setsockopt(socket.IPPROTO_TCP,socket.TCP_NODELAY,1)
        if check(s):
            raise RuntimeError('DVR busy')
        with fx.ram_slot('/dev/shm',fx.SLOT,gain=3) as publish:
            sent = 0
            start = last = time.monotonic()
            print('ready',flush=True)
            while True:
                if sent:
                    due = start+sent/fx.RATE-fx.LEAD
                    time.sleep(max(0,due-time.monotonic()))
                else:
                    time.sleep(.05)
                try:
                    buf = os.read(0,256)
                except BlockingIOError:
                    buf = None
                if buf == b'' or (buf and b'q' in buf):
                    return
                if buf:
                    for event in buf.decode('ascii'):
                        if event in m.clips:
                            m.trigger(event)
                        elif event in patterns or event=='-':
                            m.select(event)
                        elif event=='!':
                            last = time.monotonic()
                if time.monotonic()-last>1.5:
                    raise RuntimeError('Game heartbeat lost')
                active = check(s)
                if active != bool(sent):
                    raise RuntimeError('DVR state changed')
                if not sent and not m.pending and m.track=='-':
                    print('ok',flush=True)
                    continue
                size = fx.CHUNK if sent else fx.PRIME
                publish(m.render(size))
                if sent and time.monotonic()-due>.10:
                    raise RuntimeError('Audio deadline missed')
                if not check(s,True):
                    raise RuntimeError('No playback')
                if not sent:
                    start = time.monotonic()
                sent += size
                print('ok',flush=True)


if __name__ == '__main__':
    try:
        main()
    except Exception as exc:
        print('stop '+str(exc),flush=True)
        sys.exit(1)
