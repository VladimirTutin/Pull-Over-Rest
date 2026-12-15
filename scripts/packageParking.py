from pathlib import Path
import os
import re
os.chdir(Path(__file__).resolve().parent.parent)
from zipfile import ZipFile,ZIP_DEFLATED
out=Path('packages');out.mkdir(exist_ok=True)
standard=[Path('release/PullOverRest.asi'),Path('docs/StandardReadme.txt'),*Path('voice-runtime').glob('LICENSE-*'),Path('voice-runtime/NOTICE-opus')]
enhanced=[Path('Enhanced')/p for p in ('README.txt','generate.py','geometry.py','choose.py','Generate Parking Database.cmd','offsets.json.gz')]
plugin=standard[0].read_bytes()
if any(re.search(rb'[A-Za-z]:[\\/][\x20-\x7e]{4,}',data) for data in (plugin,plugin.replace(b'\0',b''))):
 raise SystemExit('Local drive path in PullOverRest.asi. Rebuild with path remapping before packaging.')
version=re.search(r'#define POR_VERSION "([^"]+)"',Path('src/version.h').read_text()).group(1)
if f'Pull Over & Rest {version} loaded.'.encode() not in plugin:
 raise SystemExit('Rebuild the plugin before packaging this version.')
for doc in ('README.md','docs/StandardReadme.txt','Enhanced/README.txt'):
 if version not in Path(doc).read_text(encoding='utf8'):
  raise SystemExit(f'Update the version in {doc} before packaging.')
for mode,files in [('Standard',standard),('Enhanced-Generator',enhanced)]:
 with ZipFile(out/f'Pull-Over-Rest-{version}-{mode}.zip','w',ZIP_DEFLATED) as z:
  for f in files:z.write(f,f.name)
 with ZipFile(z.filename) as check:
  assert check.testzip() is None
  print(check.namelist())
