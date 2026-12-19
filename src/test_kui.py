"""Offscreen R40 integration. Real saved UI, loopback peers, no K4 hardware."""
import os, socketserver, shutil, subprocess, tempfile, threading
from pathlib import Path

here=Path(__file__).resolve().parent
sdk=Path(os.environ.get('SDK','/var/tmp/k4-ft8-sdk'))
rt=Path(os.environ['K4_RUNTIME'])
peer='127.0.0.1'
class Server(socketserver.ThreadingTCPServer):
    allow_reuse_address=True
    daemon_threads=True

class Radio(socketserver.BaseRequestHandler):
    def handle(self):
        buf=b''
        answers={b'MEDF':b'MEDF0000;',b'RDY':b'FA00014074000;FB00014074000;MD2;MD$2;SL2;RDY;',
                 b'FA':b'FA00014074000;',b'FB':b'FB00014074000;',b'MD':b'MD2;',b'MD$':b'MD$2;',b'PING':b'PONG;'}
        while part:=self.request.recv(4096):
            items=(buf+part).split(b';')
            buf=items.pop()
            if self.server.server_address[1]==9200:
                for cmd in items:
                    if cmd.strip() in answers:self.request.sendall(answers[cmd.strip()])

with tempfile.TemporaryDirectory() as tmp:
    root=Path(tmp)
    shutil.copyfile(here/'mock.so',root/'librtmidi.so.4')
    paths=('plugins/generic','opt/k4-fn-row/apps.d','opt/k4-invaders/plugins/generic')
    for path in paths:(root/path).mkdir(parents=True)
    shutil.copyfile(here/'host.so',root/paths[0]/'libk4fnrow.so')
    shutil.copyfile(here/'dist/30-invaders.app',root/paths[1]/'30-invaders.app')
    shutil.copyfile(here/'fixture.so',root/paths[2]/'libk4invaders.so')
    settings=dict(QT_PLUGIN_PATH=root/'plugins',QT_QPA_GENERIC_PLUGINS='k4fnrow',
        QT_QPA_PLATFORM_PLUGIN_PATH=sdk/'plugins/platforms',QT_OPENGL='software',QT_QUICK_BACKEND='software',
        LIBGL_ALWAYS_SOFTWARE='1',ART=here,QTWEBENGINE_RESOURCES_PATH=rt/'usr/share/resources',
        QTWEBENGINE_LOCALES_PATH=rt/'usr/share/translations/qtwebengine_locales',
        LD_LIBRARY_PATH=':'.join(map(str,[root,rt/'lib',rt/'usr/lib',sdk/'extra-libs'])))
    cmd=['qemu-x86_64','-L',rt]
    for k,v in settings.items():cmd.extend(['-E',f'{k}={v}'])
    cmd.extend([rt/'usr/sbin/kui','ip='+peer])
    servers=[Server((peer,p),Radio) for p in (9200,9201)]
    for server in servers:threading.Thread(target=server.serve_forever,daemon=True).start()
    env=dict(PATH=os.environ['PATH'],HOME=tmp,XDG_RUNTIME_DIR=tmp,QT_QPA_PLATFORM='offscreen')
    try:
        result=subprocess.run(cmd,cwd=tmp,env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=32)
    except subprocess.TimeoutExpired as e:
        print((e.stdout or b'')[-1500:]);raise SystemExit('Timed out')
    captured,closed,restored=result.stdout.partition(b'Panel restored')
    assert closed and captured.count(b'K4FP_KEY_RX_ANT ')==2 and captured.count(b'K4FP_KEY_SUB_ANT ')==2, result.stdout[-550:]
    assert not any(b'CACT_' in line and b'ANT' in line for line in captured.splitlines())
    for action in (b'T_RX_ANT',b'H_SUB_ANT'):
        assert restored.count(b'Fp: CACT_RX_ANT_SUB_ANT_BUTTON_'+action)==1
    before,marker,after=result.stdout.partition(b'Filter capture done')
    print(result.stdout[-1200:].decode(errors='replace'))
    assert result.returncode==0 and b'K4 INVADERS PASS' in result.stdout
    assert marker and before.count(b'K4FP_FILT_ENC2_KNOB')==2
    assert b'CACT_FILTER_ADJ_' not in before
    assert after.count(b'CACT_FILTER_ADJ_FLN_KNOB_G_BW')==1
    for marker in (b'K4FP_KEY_TEST ',b'K4FP_KEY_XMIT ',b'K4FP_VFOA_KNOB '):
        assert marker in result.stdout, marker
    for marker in (b'CACT_XMIT_TEST_BUTTON_',b'CACT_VFO_A_ENCODER_G_VFO_A'):
        assert marker not in result.stdout, marker
