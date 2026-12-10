"""Refresh only game sources/assets; retain installed board-specific drivers."""
from pathlib import Path
from datetime import datetime
import hashlib,json,shutil,zipfile

repo=Path(__file__).resolve().parents[3]
target=Path('D:/watt/cube/gameboy')
dest=target/'Core/Inc/dogalive'
prepared=repo/'ports/stm32/prepared'
stamp=datetime.now().strftime('%Y%m%d-%H%M%S')
backup=target/'Backup'/('game-update-'+stamp+'.zip')
backup.parent.mkdir(exist_ok=True)
with zipfile.ZipFile(backup,'w',zipfile.ZIP_DEFLATED) as z:
 for p in dest.rglob('*'):
  if p.is_file():z.write(p,p.relative_to(target))
manifest=[]
for folder in ['src','assets']:
 for p in (prepared/folder).rglob('*'):
  if not p.is_file():continue
  out=dest/p.relative_to(prepared)
  out.parent.mkdir(parents=True,exist_ok=True)
  shutil.copy2(p,out)
  manifest.append({'path':str(out.relative_to(target)), 'sha256':hashlib.sha256(out.read_bytes()).hexdigest()})
(target/'DOGALIVE_GAME_UPDATE.json').write_text(json.dumps({'backup':str(backup),'files':manifest},indent=2),encoding='utf-8')
print('Updated',len(manifest),'files. Backup:',backup)
