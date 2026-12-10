"""Run upstream regression assertions against the prepared embedded game."""
from pathlib import Path
import subprocess

root=Path(__file__).resolve().parents[3];port=root/'ports/stm32'
host=port/'host-check';target=Path('D:/watt/cube/gameboy')
common=['C:/mingw64/bin/gcc.exe','-std=c11','-O1','-I'+str(host),
 '-I'+str(target/'Core/Inc/dogalive'),'-I'+str(target/'Core/Inc'),
 str(port/'platform.c'),str(host/'mock.c'),str(target/'Core/Src/fonts.c')]
for name in ['progression_test','opening_test','room_interactions_test','stages_test','stm32_game_sfx_compile_test']:
 s=(root/'tests'/f'{name}.c').read_text(encoding='utf-8')
 # Keep gameplay assertions; replace PC-specific BMP export with embedded drawing.
 s=s.replace('SDL_CreateSoftwareRenderer(surface)','SDL_CreateRenderer(NULL,NULL)')
 import re
 s=re.sub(r'assert\(SDL_SaveBMP\([^;]+;', '', s)
 if name=='progression_test':
  s=s.replace('SDL_SCANCODE_W','SDL_SCANCODE_UP').replace('SDL_SCANCODE_S);','SDL_SCANCODE_DOWN);')
 p=host/f'updated_{name}.c';p.write_text(s,encoding='utf-8')
 exe=host/f'updated_{name}.exe'
 subprocess.run([*common,str(p),str(target/'Core/Inc/dogalive/src/core/game_core.c'),'-lm','-o',str(exe)],check=True)
 subprocess.run([str(exe)],cwd=host,check=True,timeout=30)
 print(name,'PASS',flush=True)
