"""R40 only. Offline by default. --listen runs locally on K4."""
import argparse
import hashlib
import math
import os
import socket
import struct
import time
import wave

R40 = '1b2cad160723e3b26364ce0844bccb9574de1b7cfd32a91270758988200d0152'


def encode(samples):
    data = bytearray([3, 0, 0, 0])
    for x in samples:
        if abs(x) > 524288 or len(data) >= 96004:
            raise ValueError('Keep peak below -24 dBFS and duration at most 2 seconds')
        data.extend(struct.pack('<I', 0x20000000 | (x & 0xffffff)))
    if len(data) == 4:
        raise ValueError('Empty clip')
    data.extend(b'\0\0\0\x20' * ((4-len(data)) % 512 // 4))
    return bytes(data)


def chime():
    for hz in (440, 554, 659):
        for i in range(5120):
            gain = max(0, min(1, i/180, (4200-i)/300))
            yield int(260000 * gain * math.sin(2*math.pi*hz*i/12000))


def from_wav(path, boost=False):
    """16-bit mono or stereo PCM at 12 kHz. Limit peak without clipping."""
    with wave.open(str(path), 'rb') as f:
        channels = f.getnchannels()
        count = f.getnframes()
        if (channels not in (1, 2) or f.getsampwidth() != 2 or
                f.getframerate() != 12000 or not 1 <= count <= 24000):
            raise ValueError('Expected 12 kHz PCM16 mono or stereo, up to 2 seconds')
        raw = f.readframes(count)
    if len(raw) != count * channels * 2:
        raise ValueError('Truncated audio')
    mono = [sum(frame) // channels for frame in struct.iter_unpack('<'+'h'*channels, raw)]
    scale = min(256, (520000 if boost else 260000) / max(1, max(map(abs, mono))))
    return encode(int(x * scale) for x in mono)


def validate(data):
    if (data[:4] != b'\x03\0\0\0' or not 512 <= len(data)-4 <= 96256
            or (len(data)-4) % 512 or set(data[7::4]) != {32}):
        raise ValueError('Invalid or empty R40 listen file')
    for (word,) in struct.iter_unpack('<I',data[4:]):
        if abs(((word & 0xffffff) ^ 0x800000) - 0x800000) > 524288:
            raise ValueError('Excessive peak')


def listen(data):
    validate(data)
    with open('/usr/sbin/ksrv','rb') as f:
        if hashlib.sha256(f.read()).hexdigest() != R40:
            raise ValueError('Unexpected firmware')
    slot = '/var/local/dvr/m8'
    with socket.create_connection(('::1',9200), 1) as s:
        start = time.monotonic()
        def status():
            s.sendall(b'DA;TQ;AG;')
            reply = b''
            while reply.count(b';') < 3:
                part = s.recv(256)
                if not part:
                    raise EOFError()
                reply += part
            print(round(time.monotonic()-start,3), reply, flush=True)
            if b'TQ0' not in reply.split(b';'):
                raise RuntimeError('Not in receive')
            if reply.startswith(b'DA0;'):
                return True
            if not reply.startswith(b'DAPS'):
                raise RuntimeError('Unexpected DVR state')
            return False
        if not status():
            raise RuntimeError('Audio busy')
        fd = os.open(slot,os.O_CREAT|os.O_EXCL|os.O_WRONLY,0o600)
        info = os.fstat(fd)
        try:
            with os.fdopen(fd,'wb') as f:
                f.write(data)
            with open(slot,'rb') as f:
                if f.read() != data or not status():
                    raise RuntimeError('File changed or audio busy')
            start = time.monotonic()
            s.sendall(b'DAML80;')
            time.sleep(.08)
            idle_at_first_poll = status()
        finally:
            if os.path.samestat(info,os.lstat(slot)):
                with open(slot,'rb') as f:
                    if f.read(len(data)+1) == data:
                        os.unlink(slot)
        active = not idle_at_first_poll
        for _ in range(14):
            time.sleep(.2)
            idle = status()
            active |= not idle
        if not idle:
            raise RuntimeError('Audio still busy')
        if not active:
            raise RuntimeError('Playback not observed')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('wav', nargs='?', help='12 kHz PCM16 WAV, default rising chime')
    parser.add_argument('--boost', action='store_true', help='Raise peak ceiling by 6 dB')
    parser.add_argument('--listen', action='store_true', help='Play once on the K4')
    args = parser.parse_args()
    clip = from_wav(args.wav, args.boost) if args.wav else encode(
        x * (2 if args.boost else 1) for x in chime())
    validate(clip)
    print(len(clip)-4, 'audio bytes')
    if args.listen:
        listen(clip)
