from pathlib import Path
from datetime import datetime
import zipfile
root=Path('D:/watt/cube/gameboy')
files=['Core/Src/dogalive_platform.c','Core/Inc/dogalive/src/main.c']
backup=root/'Backup'/('sprint-input-'+datetime.now().strftime('%Y%m%d-%H%M%S')+'.zip')
with zipfile.ZipFile(backup,'w',zipfile.ZIP_DEFLATED) as z:
 for f in files:z.write(root/f,f)
p=root/files[0];s=p.read_text(encoding='utf-8-sig')
s=s.replace('static unsigned pressed;','static unsigned changed;')
s=s.replace('if(readEvent==writeEvent){pressed=0;return false;}','if(readEvent==writeEvent){changed=0;return false;}')
s=s.replace('if(next.type==SDL_EVENT_KEY_UP&&(pressed&bit)){pressed=0;return false;}','if(changed&bit){changed=0;return false;}')
s=s.replace('if(e->type==SDL_EVENT_KEY_DOWN)pressed|=bit;','changed|=bit;')
p.write_text(s,encoding='utf-8')
p=root/files[1];s=p.read_text(encoding='utf-8-sig')
anchor='    bool running = true;';assert anchor in s
s=s.replace(anchor,'    uint64_t directionPressTime[4]={0};\n'+anchor,1)
anchor='                SDL_Scancode key = event.key.scancode;';assert anchor in s
s=s.replace(anchor,anchor+'''
                /* Hardware event timestamps survive slow rendering/SD reads. */
                int direction = key==SDL_SCANCODE_DOWN?0:key==SDL_SCANCODE_UP?1:
                                key==SDL_SCANCODE_LEFT?2:key==SDL_SCANCODE_RIGHT?3:-1;
                bool canSprint = gameState==GAME_PLAYING && !levelMenu.open &&
                    story.mode==STORY_NORMAL && player.hp>0 && !player.walkOnly &&
                    !player.isAttacking && !player.isCharging && !player.isShooting &&
                    player.potionUseTimer<=0;
                if (!canSprint) memset(directionPressTime,0,sizeof directionPressTime);
                else if (direction>=0) {
                    uint64_t pressedAt=event.key.timestamp/1000000;
                    if(directionPressTime[direction] &&
                       pressedAt-directionPressTime[direction] <= (uint64_t)(PLAYER_DOUBLE_TAP_TIME*1000) &&
                       player.stamina>=PLAYER_SPRINT_MIN_STAMINA) {
                        player.isSprinting=true;player.sprintButton=1u<<direction;
                        directionPressTime[direction]=0;
                    } else directionPressTime[direction]=pressedAt;
                }
''',1)
p.write_text(s,encoding='utf-8')
print('Input transitions and timestamp sprint detection updated. Backup:',backup)
