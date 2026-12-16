"""Pack a portable Docker build context without Git state, secrets or node_modules."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import sys
import subprocess

root=Path(__file__).resolve().parents[1]
if (root/'web/dist/index.html').exists():
    subprocess.run([sys.executable,str(root/'tools/notices.py'),str(root/'web/dist')],check=True)
required = ['Dockerfile','compose.yaml','.dockerignore','CMakeLists.txt','tools/build_db.py',
            'NAS.md','README.md','docs/演示与架构.md','tools/extract_world.py','CONTRIBUTING.md']
for folder in ['src','include','db','data','tests','examples','web/dist']:
    required += [p.relative_to(root).as_posix() for p in (root/folder).rglob('*')
                 if p.is_file() and '__pycache__' not in p.parts and p.suffix not in {'.pyc','.local','.env'}]
if 'web/dist/index.html' not in required:
    raise SystemExit('Run npm --prefix web run build first')
out=Path(sys.argv[1]) if len(sys.argv)>1 else root/'out/FlightRouting-NAS.zip'
out.parent.mkdir(parents=True,exist_ok=True)
with ZipFile(out,'w',ZIP_DEFLATED) as z:
    for f in sorted(required):
        z.write(root/f,'FlightRouting-NAS/'+f)
print(out)
