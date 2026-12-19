"""Package the game plugin and the byte-pinned shared Fn host for SystemRescue."""
from pathlib import Path
import ast
import hashlib
import zipfile

src = Path(__file__).resolve().parent
root = src.parent
out = root / "K4-Games-Install.zip"
folder = "K4-Games/"
host_name = "libk4fnrow.so"
host_hash = "fddd6361903d1c4e150076c54a97665e86397881cbb8530c43be33dec54aa5e5"

def digest(data):
    return hashlib.sha256(data).hexdigest()

def payload(name):
    local = src / 'dist' / name
    if local.exists():
        return local.read_bytes()
    with zipfile.ZipFile(out) as previous:
        return previous.read(folder + name)

items = {name: payload(name) for name in ('libk4invaders.so', host_name)}
if digest(items[host_name]) != host_hash:
    raise SystemExit("Unexpected shared Fn host")
if b'K4 INVADERS PASS' in items['libk4invaders.so']:
    raise SystemExit("Test fixture cannot be installed")
items['30-invaders.app'] = b'/opt/k4-invaders/plugins/generic/libk4invaders.so k4invaders\n'
for name in ('effects.py','k4_ram_audio.py','k4_listen.py','offline.py','target_partitions.py',
             'Install-K4-Games','USB.txt'):
    data = (src/name).read_bytes()
    if name.endswith('.py'):
        ast.parse(data, feature_version=(3,8))
    items[name] = data
# The USB folder does not include the developer notes or screenshot gallery.
readme = (root/'README.md').read_text(encoding='utf-8')
public = 'https://github.com/worldwidedx/Elecraft-Retro-Game-Pack'
readme = readme.replace('](screenshots/', f']({public}/raw/v1.0.0/screenshots/')
readme = readme.replace('](BUILDING.md)', f']({public}/blob/v1.0.0/BUILDING.md)')
items['README.md'] = readme.replace('](src/USB.txt)', '](USB.txt)').encode()
items['SHA256SUMS'] = ''.join(f'{digest(data)}  {name}\n' for name,data in items.items()).encode()
tmp = out.with_suffix('.tmp')
with zipfile.ZipFile(tmp, 'w') as z:
    for name,data in items.items():
        entry = zipfile.ZipInfo(folder+name,(2026,12,18,0,0,0))
        entry.create_system = 3
        entry.external_attr = 0o100644 << 16
        z.writestr(entry,data,compress_type=zipfile.ZIP_DEFLATED)
with zipfile.ZipFile(tmp) as z:
    assert z.testzip() is None and all(z.read(folder+n)==v for n,v in items.items())
tmp.replace(out)
out.with_suffix('.zip.sha256').write_bytes((digest(out.read_bytes())+'  '+out.name+'\n').encode())
print(out.name,digest(out.read_bytes()))
