from pathlib import Path

def patch_audio(dest):
 p=dest/'src/audio/game_sfx.h';s=p.read_text(encoding='utf-8')
 a=s.index('#ifdef DOGALIVE_STM32_PLATFORM_H');b=s.index('#else',a)
 s=s[:a]+'''#ifdef DOGALIVE_STM32_PLATFORM_H
#include "audio.h"
typedef struct { bool unused; } GameSfx;
static inline bool GameSfx_Init(GameSfx*s,unsigned device){(void)s;(void)device;return DA_AudioInit();}
static inline void GameSfx_Play(GameSfx*s,SfxCue cue){(void)s;DA_SfxPlay((unsigned)cue);}
static inline void GameSfx_Close(GameSfx*s){(void)s;}
'''+s[b:];p.write_text(s,encoding='utf-8')
 p=dest/'src/audio/game_sfx_events.h';s=p.read_text(encoding='utf-8')
 if '#ifdef DOGALIVE_STM32_PLATFORM_H' in s:
  a=s.index('#ifdef DOGALIVE_STM32_PLATFORM_H');b=s.index('#else',a)
  s=s[:a]+s[b+5:];i=s.rfind('#endif');j=s.rfind('#endif',0,i);s=s[:j]+s[j+6:]
 p.write_text(s,encoding='utf-8')
 p=dest/'src/audio/slash_sfx.h';s=p.read_text(encoding='utf-8');a=s.index('#ifdef DOGALIVE_STM32_PLATFORM_H');b=s.index('#else',a)
 s=s[:a]+'''#ifdef DOGALIVE_STM32_PLATFORM_H
#include "audio.h"
#include "sfx_ids.h"
typedef struct {unsigned device;bool playedThisSwing;} SlashSfx;
static inline bool SlashSfx_Init(SlashSfx*s){(void)s;return DA_AudioInit();}
static inline void SlashSfx_Close(SlashSfx*s){(void)s;}
static inline void SlashSfx_Update(SlashSfx*s,Player*p,bool active){
 if(!active){s->playedThisSwing=false;p->parrySoundPending=false;return;}
 if(p->parrySoundPending){p->parrySoundPending=false;DA_SfxPlay(DA_SLASH_PARRY);}
 if(!p->isAttacking){s->playedThisSwing=false;return;}
 float time=p->currentFrame*MELEE_ACTOR_FRAME_TIME+p->animTimer;
 if(!s->playedThisSwing&&time>=MELEE_SLASH_START_TIME){s->playedThisSwing=true;DA_SfxPlay(p->chargedAttack?DA_SLASH_CHARGED:DA_SLASH_NORMAL);}
}
'''+s[b:];p.write_text(s,encoding='utf-8')
 p=dest/'src/main.c';s=p.read_text(encoding='utf-8').replace('    GameSfxSystem gameSfx={0};','    static GameSfxSystem gameSfx={0};');p.write_text(s,encoding='utf-8')
