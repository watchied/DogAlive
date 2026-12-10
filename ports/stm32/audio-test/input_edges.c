#include <assert.h>
#include <stdio.h>
#include "SDL3/SDL.h"
#define __DMB() ((void)0)
static SDL_Event events[32];static unsigned readEvent,writeEvent;
static bool keys[SDL_SCANCODE_COUNT];void DA_AudioPump(void){}
bool SDL_PollEvent(SDL_Event*e){
 static unsigned changed;
 DA_AudioPump();if(readEvent==writeEvent){changed=0;return false;}
 SDL_Event next=events[readEvent];unsigned bit=1u<<next.key.scancode;
 if(changed&bit){changed=0;return false;}
 *e=next;keys[e->key.scancode]=e->type==SDL_EVENT_KEY_DOWN;
 changed|=bit;
 __DMB();readEvent=(readEvent+1)%32;return true;
}

int main(void){SDL_Event e;int k=SDL_SCANCODE_RIGHT;
 events[0]=(SDL_Event){.type=SDL_EVENT_KEY_DOWN,.key={k,false,100000000}};
 events[1]=(SDL_Event){.type=SDL_EVENT_KEY_UP,.key={k,false,150000000}};
 events[2]=(SDL_Event){.type=SDL_EVENT_KEY_DOWN,.key={k,false,200000000}};writeEvent=3;
 assert(SDL_PollEvent(&e)&&keys[k]);assert(!SDL_PollEvent(&e));
 assert(SDL_PollEvent(&e)&&!keys[k]);assert(!SDL_PollEvent(&e));
 assert(SDL_PollEvent(&e)&&keys[k]&&e.key.timestamp==200000000);assert(!SDL_PollEvent(&e));
 assert(readEvent==3);puts("PASS: queued down/up/down survives three simulation frames with original timestamps");}
