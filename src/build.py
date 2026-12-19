"""Build R40 Fn module using the same WSL cross SDK as K4-FT8."""
from pathlib import Path
import subprocess as sp
import os, tempfile, shutil, sys, hashlib, base64

here=Path(__file__).resolve().parent
sdk=Path(os.environ.get('SDK','/var/tmp/k4-ft8-sdk'))
rt=Path(os.environ['K4_RUNTIME'])
qt=sdk/'5.14.2/gcc_64'
cross=sdk/'cross/usr'
gcc=cross/'lib/gcc-cross/x86_64-linux-gnu/13'
out=here/'dist'
out.mkdir(exist_ok=True)
os.environ['QT_QPA_PLATFORM']='offscreen'
for module in ('k4_listen','k4_ram_audio'):
    shutil.copyfile(here/(module+'.py'),out/(module+'.py'))
shutil.copyfile(here/'effects.py',out/'effects.py')
(out/'30-invaders.app').write_text('/opt/k4-invaders/plugins/generic/libk4invaders.so k4invaders\n')
def build(src,name,flags):
    with tempfile.TemporaryDirectory() as tmp:
        if src.stem=='invaders':
            expected={n:hashlib.sha256((out/n).read_bytes()).hexdigest()
                      for n in ('30-invaders.app','effects.py','k4_listen.py','k4_ram_audio.py')}
            code="__file__='remove_game.py'\nexpected="+repr(expected)+"\n"
            code+=(here/'offline.py').read_text().split('if __name__==')[0]
            code+=(here/'remove_game.py').read_text()
            compile(code,'remove_game.py','exec')
            (Path(tmp)/'removal.h').write_text('static const char removal[]="'+base64.b64encode(code.encode()).decode()+'";\n')
        inc=['-I'+str(x) for x in [tmp,qt/'include',qt/'include/QtCore',qt/'include/QtGui',
             qt/'include/QtWidgets',qt/'include/QtCore/5.14.2',qt/'include/QtCore/5.14.2/QtCore',qt/'mkspecs/linux-g++']]
        if src.stem!='mock_midi': sp.run(['qemu-x86_64','-L',rt,rt/'lib/ld-linux-x86-64.so.2','--library-path',
                f'{rt}/usr/lib:{rt}/lib',qt/'bin/moc',*inc,*flags,src,'-o',Path(tmp)/(src.stem+'.moc')],check=True)
        libs=['Qt5Widgets.so.5','Qt5Gui.so.5','Qt5Core.so.5','stdc++.so.6','gcc_s.so.1',
              'c.so.6','m.so.6','dl.so.2','pthread.so.0']
        sp.run([cross/'bin/x86_64-linux-gnu-g++-13','-O2','-std=c++14','-shared','-fPIC',
                *inc,*flags,'-DQT_NO_DEBUG','-nostdlib',gcc/'crtbeginS.o',src,
                f'-L{rt}/usr/lib',f'-L{rt}/lib',*['-l:lib'+x for x in libs],
                gcc/'crtendS.o','-Wl,-z,defs','-o',name],check=True,
                env=dict(os.environ,LD_LIBRARY_PATH=str(cross/'lib/aarch64-linux-gnu')))
build(here/'fnrow.cpp',out/'libk4fnrow.so',[])
if '--host-only' in sys.argv:
    sys.exit(0)
build(here/'invaders.cpp',out/'libk4invaders.so',[])
if '--test' in sys.argv:
    build(here/'mock_midi.cpp',here/'mock.so',[])
    build(here/'invaders.cpp',here/'fixture.so',['-DINVADERS_TEST'])
    build(here/'fnrow.cpp',here/'host.so',['-DK4_FN_OFFSCREEN_FIXTURE'])
