"""Collect the dependency notices from the actual build, without copying packages."""
from pathlib import Path
import json
import sys

root=Path(__file__).resolve().parents[1]
target=Path(sys.argv[1])
entries=[]
for key, value in json.loads((root/'web/package-lock.json').read_text('utf8'))['packages'].items():
    if not key or value.get('dev'):
        continue
    folder=root/'web'/key
    if not folder.is_dir():
        continue
    names=sorted(f for f in folder.iterdir() if f.is_file() and f.name.lower().startswith(('license','licence','copyright')))
    entries.append(key+' '+value['version']+' '+value.get('license','')+'\n'+'\n'.join(f.read_text('utf8',errors='replace') for f in names))
if target.name == 'dist':
    (target/'NOTICES.txt').write_text('\n\n'.join(entries),encoding='utf8')
    sys.exit(0)
(target/'www/NOTICES.txt').write_text('\n\n'.join(entries),encoding='utf8')
deps=root/'build/server/vcpkg_installed/x64-windows/share'
if len(sys.argv)>2:
    deps=Path(sys.argv[2])
for name in ('cpp-httplib','nlohmann-json','sqlite3','curl','zlib'):
    src=deps/name/'copyright'
    (target/(name+'-copyright.txt')).write_bytes(src.read_bytes())
