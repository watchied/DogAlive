#include <assert.h>
#include <stdio.h>
#include "src/enemies/slime.h"
static SlimeShot shots[SLIME_SHOT_CAPACITY];
int main(void) {
    Player p;Player_Init(&p);p.x=150;p.y=110;
    Slime s;Slime_Init(&s,90,110);
    for(int i=0;i<1000;++i) {
        FleshSlime_Update(&s,&p,shots,0.01f);
        const uint16_t *sprite=FleshSlime_GetSprite(&s);
        int visible=0;
        for(int pixel=0;pixel<SLIME_WIDTH*SLIME_HEIGHT;++pixel) visible+=sprite[pixel]!=0x07E0;
        assert(visible>0); // A living slime must never show the blank exported walk frame.
    }
    assert(fabsf(hypotf(s.x-p.x,s.y-p.y)-60)<0.01f);
    assert(s.x==90 && s.y==110);
    Slime_Init(&s,120,110);FleshSlime_Update(&s,&p,shots,0.1f);
    assert(s.x==120 && s.y==110);
    Slime_Init(&s,130,110);FleshSlime_Update(&s,&p,shots,0.1f);
    assert(hypotf(s.x-p.x,s.y-p.y)>20 && s.y==110);
    Slime_Init(&s,30,110);FleshSlime_Update(&s,&p,shots,0.1f);
    assert(hypotf(s.x-p.x,s.y-p.y)<120);
    FleshSlime_Init(&s,90,110);FleshSlime_Update(&s,&p,shots,0.1f);
    assert(s.x<90 && s.y==110);
    puts("Slime holds position, retreats only within 28px, approaches at distance; flesh slime unchanged.");
}
