from pathlib import Path
import subprocess
root=Path('D:/watt/cube/gameboy');out=Path(__file__).resolve().parents[1]/'audio-test'
s=(root/'Core/Src/dogalive_platform.c').read_text()
poll=s[s.index('bool SDL_PollEvent('):s.index('const bool *SDL_GetKeyboardState')]
code='''#include <assert.h>
#include <stdio.h>
#include "SDL3/SDL.h"
#define __DMB() ((void)0)
static SDL_Event events[32];static unsigned readEvent,writeEvent;
static bool keys[SDL_SCANCODE_COUNT];void DA_AudioPump(void){}
'''+poll+'''
int main(void){SDL_Event e;int k=SDL_SCANCODE_RIGHT;
 events[0]=(SDL_Event){.type=SDL_EVENT_KEY_DOWN,.key={k,false,100000000}};
 events[1]=(SDL_Event){.type=SDL_EVENT_KEY_UP,.key={k,false,150000000}};
 events[2]=(SDL_Event){.type=SDL_EVENT_KEY_DOWN,.key={k,false,200000000}};writeEvent=3;
 assert(SDL_PollEvent(&e)&&keys[k]);assert(!SDL_PollEvent(&e));
 assert(SDL_PollEvent(&e)&&!keys[k]);assert(!SDL_PollEvent(&e));
 assert(SDL_PollEvent(&e)&&keys[k]&&e.key.timestamp==200000000);assert(!SDL_PollEvent(&e));
 assert(readEvent==3);puts("PASS: queued down/up/down survives three simulation frames with original timestamps");}
'''
p=out/'input_edges.c';p.write_text(code);exe=out/'input_edges.exe'
subprocess.run(['C:/mingw64/bin/gcc.exe','-std=c11','-I'+str(root/'Core/Inc/dogalive'),str(p),'-o',str(exe)],check=True)
subprocess.run([str(exe)],check=True)
