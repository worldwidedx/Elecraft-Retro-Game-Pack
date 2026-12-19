"""Live removal runs in a transient service so restarting KSRV cannot interrupt cleanup."""
import socket
import subprocess
import time

def idle():
    with socket.create_connection(("::1",9200),1) as conn:
        conn.sendall(b"TQ;DA;TS;")
        data=b""
        while data.count(b";")<3 and len(data)<64:
            part=conn.recv(64)
            if not part:
                break
            data+=part
    return data in (b"TQ0;DA0;TS0;",b"TQ0;DA0;TS1;") and not os.path.lexists("/var/local/dvr/m8")

def remove_game(base, hashes, check, service):
    _,changes=plan(base,True,hashes)
    require(check(),"Radio busy")
    def restart():
        if DROP in changes:
            service("daemon-reload")
        require(check(),"Radio busy")
        service("--no-block","restart","ksrv.service")
    try:
        apply(base,changes,restart)
    except BaseException:
        if DROP in changes:
            service("daemon-reload")
        raise

def run_service(*args):
    subprocess.run(["/bin/systemctl",*args],check=True,timeout=10)

if __name__=="__main__":
    os.umask(0o022)
    expected[LIB.name]=sys.argv[1]
    for attempt in range(12):
        if idle():
            break
        time.sleep(.15)
    else:
        raise SystemExit("Radio busy")
    remove_game(Path("/"),expected,idle,run_service)
