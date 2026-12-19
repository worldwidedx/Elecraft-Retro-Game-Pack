"""Run from WSL. Only temporary simulated disks are written."""
import tempfile, sys, subprocess, zipfile
from pathlib import Path
from unittest.mock import patch

with tempfile.TemporaryDirectory() as tmp:
    base=Path(tmp)/"disk"
    with zipfile.ZipFile(Path(__file__).resolve().parents[1]/"K4-Games-Install.zip") as z:
        z.extractall(tmp)
    usb=Path(tmp)/"K4-Games"
    subprocess.run(["bash","-n","Install-K4-Games"],cwd=usb,check=True)
    subprocess.run(["sha256sum","--strict","-c","SHA256SUMS"],cwd=usb,check=True)
    sys.path.insert(0,str(usb))
    import offline as m
    import target_partitions as targets
    disk=dict(type="disk",tran="ata",rm=False,ro=False,mountpoints=[],children=[
        dict(type="part",ro=False,fstype="ext4",mountpoints=[],path="/dev/sda1",size=42)])
    assert targets.partitions([disk])==[(42,"/dev/sda1")]
    assert not targets.partitions([dict(disk,tran="usb")])
    disk["children"][0]["mountpoints"]=["/run/archiso/bootmnt"]
    assert not targets.partitions([disk])
    for name in m.FIRMWARE:
        path=base/name
        path.parent.mkdir(parents=True,exist_ok=True)
        path.write_bytes(b"fixture")
        m.FIRMWARE[name]=m.sha(path.read_bytes())
    (base/"etc/systemd/system").mkdir(parents=True)
    (base/"etc/fstab").write_text("UUID=x / ext4 defaults 0 1\n")
    def run(action):
        name,changes=m.plan(base,action=="UNINSTALL")
        assert name==action
        m.apply(base,changes)
    def blocked():
        try:m.plan(base,False)
        except SystemExit:return
        raise AssertionError("expected refusal")
    run("INSTALL")
    import base64, re
    lib=(base/m.LIB).read_bytes()
    code,=[base64.b64decode(x) for x in re.findall(rb"[A-Za-z0-9+/]{8000,}={0,2}",lib)]
    live={"__name__":"simulation"}
    exec(code,live)
    live["FIRMWARE"]=m.FIRMWARE
    hashes=dict(live["expected"])
    hashes[m.LIB.name]=m.sha(lib)
    def remove(check,service):
        live["remove_game"](base,hashes,check,service)
    calls=[]
    def service(*args):calls.append(args)
    def fail_restart(*args):
        if "restart" in args:raise OSError("restart refused")
    for status in ([False],[True,False],[True,True]):
        try:remove(iter(status).__next__,fail_restart)
        except (SystemExit,OSError):pass
        else:raise AssertionError("Expected removal to abort")
        assert not m.plan(base,False)[1]
    remove(lambda:True,service)
    assert calls==[("daemon-reload",),("--no-block","restart","ksrv.service")]
    assert not (base/m.ROW).exists()
    run("INSTALL")
    assert not m.plan(base,False)[1]
    run("UNINSTALL")
    assert not any((base/p).exists() for p in [m.APP,m.ROW,m.DROP])
    real=m.write
    def fail(path,data):
        if path.name=="effects.py":raise OSError("simulated disk error")
        real(path,data)
    with patch.object(m,"write",fail):
        try:run("INSTALL")
        except OSError:pass
        else:raise AssertionError("failure not injected")
    assert not (base/m.ROW).exists() and not (base/m.APP).exists()
    run("INSTALL")
    # Model the exact two-file upgrade without redistributing old binaries.
    (base/m.LIB).write_bytes(b"previous")
    audio=m.APP/"effects.py"
    (base/audio).write_bytes(b"previous audio")
    with patch.object(m,"PREVIOUS",m.sha(b"previous")), patch.object(m,"OLD_AUDIO",m.sha(b"previous audio")):
        assert list(m.plan(base,False)[1])==[audio,m.LIB]
        run("UPDATE")
    assert (base/m.LIB).read_bytes()==lib and not m.plan(base,False)[1]
    other=base/m.REG.parent/"10-ft8.app"
    other.write_bytes(b"other app")
    # Upgrade a shared API 1 row and the previous game as one transaction.
    oldhost=b"legacy shared host"
    oldmarker=("api=1\nsha256="+m.sha(oldhost)+"\n").encode()
    before={m.HOST:oldhost,m.MARKER:oldmarker,m.LIB:b"previous",audio:b"previous audio"}
    for path,data in before.items():(base/path).write_bytes(data)
    blocked()
    with patch.object(m,"LEGACY_HOST",m.sha(oldhost)), patch.object(m,"PACK_100",m.sha(b"previous")), patch.object(m,"AUDIO_100",m.sha(b"previous audio")):
        assert list(m.plan(base,False)[1])==[m.HOST,m.MARKER,audio,m.LIB]
        with patch.object(m,"write",fail):
            try:run("UPDATE")
            except OSError:pass
            else:raise AssertionError("Expected failed update")
        assert all((base/path).read_bytes()==data for path,data in before.items())
        run("UPDATE")
    assert not m.plan(base,False)[1] and other.read_bytes()==b"other app"
    calls.clear()
    remove(lambda:True,service)
    assert calls==[("--no-block","restart","ksrv.service")]
    assert other.read_bytes()==b"other app" and (base/m.DROP).exists()
    run("INSTALL")
    (base/m.LIB).write_bytes(b"unknown")
    try:remove(lambda:True,service)
    except SystemExit:pass
    else:raise AssertionError("Removed modified files")
    blocked()
    with patch.object(m,"PREVIOUS",m.sha(b"unknown")):
        assert list(m.plan(base,False)[1])==[m.LIB]
        run("UPDATE")
    assert not m.plan(base,False)[1]
    assert other.read_bytes()==b"other app"
    (base/m.LIB).unlink()
    (base/m.LIB).symlink_to(other)
    blocked()
    print("USB simulation passed")
