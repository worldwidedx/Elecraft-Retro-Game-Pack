from pathlib import Path
import hashlib, os, sys, tempfile
from contextlib import ExitStack

HERE = Path(__file__).resolve().parent
APP = Path("opt/k4-invaders")
ROW = Path("opt/k4-fn-row")
REG = ROW/"apps.d/30-invaders.app"
DROP = Path("etc/systemd/system/ksrv.service.d/90-k4-fn-row.conf")
LIB = APP/"plugins/generic/libk4invaders.so"
HOST = ROW/"plugins/generic/libk4fnrow.so"
LEGACY_HOST = "107ddea5234c761dc39cef9f3c1d3424254525685f1a16af7f37fd8f88d6db7a"
MARKER = ROW/".k4-fn-api-v1"
PACK_100 = "fabb66d056f2dfeba64d0d0cfdcc534e70bd33ad4b2465a3742e83fd9f50a51b"
AUDIO_100 = "e2f320dfd8c3a61940d7e6cab41d9542b3014f1a4024e5181309b3b923b95a87"
PREVIOUS = "1091e8ecf66c637d869806ad9799ca93ba38765b2c7e50a1d563d8d4a0d0549b"
OLD_AUDIO = "76bc0dd161c41f52152a0d4d576b899fdaafcf07c939c249890cc025b6580279"
TITLED = "d1bde3d16129732711ad9cc578f9da3666f91393712399f8c51db1603f2f35f3"
FIRMWARE = {
    "usr/sbin/kui":"1ed58870cea82dad845b272b67f3a579cb43d32bf2768617c9627125c441697d",
    "usr/sbin/ksrv":"1b2cad160723e3b26364ce0844bccb9574de1b7cfd32a91270758988200d0152"}
GAME = [LIB, APP/"effects.py", APP/"k4_listen.py", APP/"k4_ram_audio.py", REG]
CONFIG = b"""# K4 custom Fn row API 1
[Service]
Environment="QT_PLUGIN_PATH=/opt/k4-fn-row/plugins"
Environment="QT_QPA_GENERIC_PLUGINS=k4fnrow"
"""

def require(ok, msg):
    if not ok:
        raise SystemExit(msg)

def sha(data):
    return hashlib.sha256(data).hexdigest()

def trusted(path, directory=False):
    st = path.lstat()
    require(not path.is_symlink() and st.st_uid == os.geteuid() and not st.st_mode & 0o022
            and (path.is_dir() if directory else path.is_file() and st.st_nlink == 1),
            "Unexpected ownership, type or permissions at " + str(path))

def plan(base, remove, live=None):
    if live is not None:
        require(remove,"Live operation must be removal")
        trusted(base/HOST)
    host = (base/HOST if live is not None else HERE/HOST.name).read_bytes()
    require(sha(host) == "fddd6361903d1c4e150076c54a97665e86397881cbb8530c43be33dec54aa5e5", "Wrong Fn host")
    row = {HOST:host, MARKER:("api=1\nsha256="+sha(host)+"\n").encode(), DROP:CONFIG}
    game = {p:None if live is not None else (HERE/p.name).read_bytes() for p in GAME}
    for p in [*row,*game,*map(Path,FIRMWARE),Path("etc/fstab"),Path("var/local/dvr/m8")]:
        for d in reversed(p.parents):
            if os.path.lexists(base/d):
                trusted(base/d, True)
    for name, digest in FIRMWARE.items():
        trusted(base/name)
        require(sha((base/name).read_bytes())==digest,"Unsupported K4 firmware. R40 required.")
    trusted(base/"etc/fstab")
    for line in (base/"etc/fstab").read_text().splitlines():
        fields=line.split()
        if len(fields)>1 and not fields[0].startswith("#"):
            require(fields[1].split("/")[:2] not in (["","opt"],["","etc"],["","usr"]), "Unsupported split filesystem")
    host_changes={}
    existing=(base/ROW).exists()
    if existing:
        trusted(base/REG.parent,True)
        for p in row:
            trusted(base/p)
        installed_hash=sha((base/HOST).read_bytes())
        require((base/MARKER).read_bytes()==("api=1\nsha256="+installed_hash+"\n").encode()
                and (base/DROP).read_bytes()==CONFIG,"Incompatible shared Fn configuration")
        if installed_hash!=sha(host):
            require(live is None and installed_hash==LEGACY_HOST,"Incompatible shared Fn host")
            host_changes={HOST:host,MARKER:row[MARKER]}
    else:
        require(not os.path.lexists(base/DROP),"Unexpected Fn configuration")
        for conf in (base/DROP.parent).glob("*.conf"):
            trusted(conf)
            require(b"QT_" not in conf.read_bytes(),"Conflicting Qt settings")
    installed=(base/APP).exists()
    if installed:
        require(existing,"Missing Fn row")
        for p,data in game.items():
            trusted(base/p)
            current=(base/p).read_bytes()
            if live is not None:
                require(sha(current)==live[p.name],"Changed file "+str(p))
            else:
                require(current==data or (p==APP/"effects.py" and sha(current) in (OLD_AUDIO,AUDIO_100)) or (p==LIB and sha(current) in (PREVIOUS,TITLED,PACK_100,"3dadf9a23591e013af2f98c1e6813f99ff7115523ae553ed2fac49018a0b6e04","fef79f6ec96465f5cc3adf24c99733ef5f1a793326d1c042ade2b2a5ab021d7e")),"Unrecognized file "+str(p))
    else:
        require(not os.path.lexists(base/REG),"Registration already exists")
    if remove:
        require(installed,"Game is absent")
        changes=dict.fromkeys(reversed(GAME))
        known=set(row) | {REG,REG.parent,HOST.parent,HOST.parent.parent}
        if all(p.relative_to(base) in known for p in (base/ROW).rglob("*")):
            changes.update(dict.fromkeys(reversed(row)))
        return "UNINSTALL",changes
    require(not os.path.lexists(base/"var/local/dvr/m8"),"DVR slot 8 occupied")
    if installed:
        changes={p:game[p] for p in (APP/"effects.py",LIB) if (base/p).read_bytes()!=game[p]}
        return "UPDATE",{**host_changes,**changes}
    require(len(list((base/REG.parent).glob("*.app")))<7,"Fn row is full")
    return "INSTALL",{**(host_changes if existing else row),**game}

def write(path,data):
    with tempfile.TemporaryDirectory(dir=path.parent) as folder:
        tmp=Path(folder)/"new"
        tmp.write_bytes(data)
        tmp.chmod(0o644)
        require(tmp.read_bytes()==data,"Copy failed")
        os.replace(tmp,path)

def apply(base, changes, commit=None):
    with ExitStack() as undo:
        for rel,data in changes.items():
            path=base/rel
            for d in reversed(rel.parents):
                if not (base/d).exists():
                    (base/d).mkdir(mode=0o755)
                    undo.callback((base/d).rmdir)
            if path.exists():
                undo.callback(write,path,path.read_bytes())
            else:
                undo.callback(path.unlink,missing_ok=True)
            if data is None:
                path.unlink()
            else:
                write(path,data)
                require(path.read_bytes()==data,"Verification failed")
        if commit:
            commit()
        undo.pop_all()
    if changes.get(REG,False) is None:
        dirs=[LIB.parent,LIB.parent.parent,APP]
        if HOST in changes:
            dirs.extend([HOST.parent,HOST.parent.parent,REG.parent,ROW])
        for d in dirs:
            if not any((base/d).iterdir()):
                (base/d).rmdir()

if __name__=="__main__":
    os.umask(0o022)
    base=Path(sys.argv[1]).resolve()
    require(base!=Path("/") and base.is_mount() and os.geteuid()==0,"Run from SystemRescue")
    action,changes=plan(base,sys.argv[2]=="--uninstall")
    if len(sys.argv)==3:
        print(action if changes else "CURRENT")
    else:
        require(action==sys.argv[3] and changes,"Target changed since confirmation")
        apply(base,changes)
        print("Verified K4 GAMES "+action)
