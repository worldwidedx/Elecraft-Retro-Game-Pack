"""Run with python -B from this directory after a build."""
import sys
from pathlib import Path
from unittest import TestCase,main
from unittest.mock import Mock
sys.path.insert(0,str(Path(__file__).resolve().parent))
import effects as fx


class Effects(TestCase):
    def test_guard(self):
        s=Mock()
        for reply in [b'DA0;TQ1;TS1;',b'DA0;TQ0;TS0;',b'DARM;TQ0;TS1;',b'']:
            s.recv.side_effect=[reply]
            with self.assertRaises(RuntimeError):
                fx.check(s)
            s.sendall.assert_called_with(b'DA;TQ;TS;')
        for reply,reason in [(b'DA0;TQ0;TS0;','TX TEST is off'), (b'DA0;TQ1;TS1;','transmitting'), (b'DA0;TQ0;TS9;','Cannot verify')]:
            s.recv.side_effect=[reply]
            with self.assertRaisesRegex(RuntimeError,reason):
                fx.check(s)
            s.sendall.assert_called_with(b'DA;TQ;TS;')
        s.recv.side_effect=[b'DA0;TQ0;',b'TS1;']
        self.assertFalse(fx.check(s))
        s.recv.side_effect=[b'DAPS000;TQ0;TS1;']
        self.assertTrue(fx.check(s,True))
        s.sendall.assert_called_with(b'DAML80;DA;TQ;TS;')

    def test_effects(self):
        m=fx.synth()
        self.assertEqual(set(m.clips),set('shdbw0123'))
        self.assertEqual(len({m.clips[k] for k in '0123'}),4)
        for name in m.clips:
            self.assertGreater(max(map(abs,m.clips[name])),130000)
            m.trigger(name)
        for n in [fx.fx.PRIME]+[fx.fx.CHUNK]*11:
            fx.fx.dvr.validate(m.render(n))
        self.assertFalse(m.voices)
        self.assertGreater(max(m.clips['s']),260000)

    def test_march_level(self):
        m=fx.synth()
        laser=max(map(abs,m.clips['s']))
        for key in '0123':
            beat=m.clips[key]
            rms=(sum(x*x for x in beat)/len(beat))**.5
            self.assertTrue(85000 < rms < 100000,rms)
            self.assertLess(max(map(abs,beat))+laser,520000)

    def test_tracks(self):
        m=fx.synth()
        silence=fx.fx.dvr.encode([0]*fx.fx.CHUNK)
        tracks=set()
        for key in fx.patterns:
            m.select(key)
            full=m.render(fx.fx.PRIME)[4:]
            m.select(key)
            chunks=b"".join(m.render(fx.fx.CHUNK)[4:] for _ in range(4))
            self.assertEqual(full,chunks)
            tracks.add(full)
            for i in range(80):
                if i%3==0:m.trigger("s")
                fx.fx.dvr.validate(m.render(fx.fx.CHUNK))
            self.assertEqual(m.track,"-" if key in "PR" else key)
            m.select("-")
            m.render(fx.fx.PRIME)
            self.assertEqual(m.render(fx.fx.CHUNK),silence)
            m.trigger("s")
            self.assertNotEqual(m.render(fx.fx.CHUNK),silence)
            m.render(fx.fx.PRIME)
        self.assertEqual(len(tracks),len(fx.patterns))

    def test_gain(self):
        import struct
        values=[-520000,-1,0,1,520000]
        data=fx.fx.amplify(fx.fx.dvr.encode(values),3)
        self.assertEqual(data[:4],bytes([3,0,0,0]))
        self.assertEqual(set(data[7::4]),{32})
        for i,x in enumerate(values):
            self.assertEqual(struct.unpack_from('<I',data,4+4*i)[0],0x20000000|((3*x)&0xffffff))


if __name__=='__main__':
    main()
