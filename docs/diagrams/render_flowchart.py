from PIL import Image, ImageDraw, ImageFont
from pathlib import Path
import math
out=Path(r'C:/Users/ASUS/GitHub/DogAlive_pj/docs/diagrams')
W,H=2400,3260
im=Image.new('RGB',(W,H),'#f5f7fb'); d=ImageDraw.Draw(im)
fontpath='C:/Windows/Fonts/arial.ttf'; boldpath='C:/Windows/Fonts/arialbd.ttf'
f=ImageFont.truetype(fontpath,29); small=ImageFont.truetype(fontpath,24); bold=ImageFont.truetype(boldpath,32)
navy='#182c48'; edge='#405873'
def text_center(x,y,lines,font=f,color=navy):
    if isinstance(lines,str): lines=lines.split('\n')
    lineh=font.size+10
    for i,line in enumerate(lines):
        b=d.textbbox((0,0),line,font=font); d.text((x-(b[2]-b[0])/2,y+i*lineh),line,font=font,fill=color)
def box(x,y,w,h,label,fill='#e7eef9',diamond=False,oval=False):
    if diamond:d.polygon([(x+w/2,y),(x+w,y+h/2),(x+w/2,y+h),(x,y+h/2)],fill=fill,outline=edge,width=3)
    elif oval:d.rounded_rectangle((x,y,x+w,y+h),radius=h//2,fill=fill,outline=edge,width=3)
    else:d.rounded_rectangle((x,y,x+w,y+h),radius=15,fill=fill,outline=edge,width=3)
    lines=label.split('\n'); fs=min(29,max(19,int((h-20)/len(lines))-10)); bf=ImageFont.truetype(fontpath,fs); text_center(x+w/2,y+(h-len(lines)*(bf.size+10))/2-2,lines,bf)
    return (x,y,w,h)
def arrow(points,label=None,lp=None,dashed=False):
    if dashed:
        for a,b in zip(points,points[1:]):
            dist=math.dist(a,b); n=max(1,int(dist/18))
            for i in range(0,n,2):
                t=i/n; u=min(1,(i+1)/n)
                d.line((a[0]+(b[0]-a[0])*t,a[1]+(b[1]-a[1])*t,a[0]+(b[0]-a[0])*u,a[1]+(b[1]-a[1])*u),fill=edge,width=3)
    else:d.line(points,fill=edge,width=4)
    a,b=points[-2:]; ang=math.atan2(b[1]-a[1],b[0]-a[0]); size=15
    d.polygon([b,(b[0]-size*math.cos(ang-.5),b[1]-size*math.sin(ang-.5)),(b[0]-size*math.cos(ang+.5),b[1]-size*math.sin(ang+.5))],fill=edge)
    if label and lp:
        bb=d.textbbox(lp,label,font=small);d.rectangle((bb[0]-5,bb[1]-3,bb[2]+5,bb[3]+3),fill='#f5f7fb');d.text(lp,label,font=small,fill=navy)
def down(a,b,label=None):arrow([(a[0]+a[2]/2,a[1]+a[3]),(b[0]+b[2]/2,b[1])],label,(a[0]+a[2]/2+12,a[1]+a[3]+7))
text_center(W/2,35,'DOGALIVE | COMPLETE PROGRAM FLOWCHART',ImageFont.truetype(boldpath,48))
text_center(W/2,105,'STM32F767ZI  /  STM32CubeIDE  /  Foreground execution and asynchronous interrupts',small)
d.rounded_rectangle((45,165,1170,3130),20,fill='white',outline='#d1dbe8',width=2)
d.rounded_rectangle((1200,165,2355,1490),20,fill='white',outline='#d1dbe8',width=2)
d.rounded_rectangle((1200,1520,2355,3130),20,fill='white',outline='#d1dbe8',width=2)
text_center(607,185,'MAIN PROGRAM AND GAME LOOP',bold)
text_center(1777,185,'INTERRUPT 1: SYSTICK / INPUT',bold)
text_center(1777,1540,'INTERRUPT 2: DMA / AUDIO',bold)
x,w=205,800
items=[(245,65,'POWER ON / RESET','start'),(345,110,'Configure MPU; HAL_Init; enable I-cache\nSystemClock_Config: 216 MHz','box'),(490,115,'Initialize GPIO, DMA, I2S2, SPI1,\nSDMMC configuration and FatFs\nBind SD SPI driver; set SD chip select','box'),(640,100,'DogAlive_Run: initialize LCD, renderer,\ntextures and story resources','box'),(775,130,'Required graphics\nresources ready?','decision'),(940,110,'Reset player, enemies and stage\nSet MENU; initialize audio systems\nSet running = true; record time','box'),(1085,120,'running?','decision'),(1240,90,'Calculate deltaTime; cap at 1 second\nClear one-shot shoot request','box'),(1365,140,'Read queued events and held buttons\nHandle start, pause, restart and respawn\nHandle interaction, level menu and bow\nSplit simulation into steps <= 20 ms','box'),(1540,130,'PLAYING and\nlevel menu closed?','decision'),(1705,90,'Update story\nIf story locks control, clear attacks','box'),(1830,130,'Gameplay unlocked?','decision'),(1995,160,'Update player, movement, rooms and combat\nUpdate enemies and projectiles\nHandle death, soul collection and stages\nSet VICTORY / GAME_OVER when required\nRepeat eligible simulation steps','box'),(2190,100,'Update boss / ending music and SFX\nDraw world, actors, story, HUD and menus','box'),(2325,85,'DA_Feedback: enable vibration on damage\nSet 250 ms deadline; disable if inactive','box'),(2445,130,'SDL_RenderPresent: hash 16 x 16 tiles\nSend changed tiles through polling SPI1\nService audio after each tile row\nRecord display timing and byte counters','box'),(2610,120,'Frame elapsed\nless than 16 ms?','decision'),(2765,90,'SDL_Delay: wait remaining interval\nCall DA_AudioPump while waiting','box')]
n=[]
for y,h,t,kind in items:n.append(box(x,y,w,h,t,fill='#e5edf8' if kind=='box' else '#e0f2ec' if kind=='start' else '#fff0cd',diamond=kind=='decision',oval=kind=='start'))
for i in range(len(n)-1):down(n[i],n[i+1],'Yes' if i in [4,6,9,11,16] else None)
# Explicit branches / loop routes
arrow([(205,840),(95,840),(95,960)],'No',(110,850))
box(55,960,125,260,'Log\nerror;\nrelease\nassets;\nreturn',fill='#fbe4e4')
arrow([(205,1145),(185,1145),(185,2960),(260,2960)],'No',(115,1230))
arrow([(117,1220),(75,1220),(75,2960),(260,2960)])
box(260,2895,690,135,'Close resources and return from game\nmain fallback loop: HAL_Delay(16)',fill='#fbe4e4')
arrow([(1170-100,1145),(1070,2925),(1100,2925),(1100,1145),(1005,1145)]) if False else None
arrow([(605,2855),(605,2875),(1100,2875),(1100,1145),(1005,1145)])
arrow([(1005,1605),(1050,1605),(1050,2240),(1005,2240)],'No',(1008,1680))
arrow([(1005,1895),(1030,1895),(1030,2240),(1005,2240)],'No',(1008,1930))
arrow([(205,2670),(150,2670),(150,2875),(605,2875)],'No',(90,2700))
# SysTick lane
rx,rw=1350,850
s=[]
for yy,hh,tt,kind in [(250,65,'SysTick interrupt: nominal 1 ms','start'),(350,85,'SysTick_Handler: HAL_IncTick\nCall DA_InputTick','box'),(470,100,'Input ready?','decision'),(605,90,'If vibration deadline reached:\nset GPIO LOW and clear deadline','box'),(730,85,'Read next active-low button\nTrack raw state and change time','box'),(850,115,'New stable state\nfor at least 15 ms?','decision'),(1000,100,'Event queue has space?','decision'),(1135,100,'Accept state; enqueue press / release\nTimestamp; memory barrier; publish index','box'),(1270,90,'More buttons?','decision'),(1400,55,'Return from interrupt','start')]:
    s.append(box(rx,yy,rw,hh,tt,fill='#fff0cd' if kind=='decision' else '#e4f4ee',diamond=kind=='decision',oval=kind=='start'))
for i in range(len(s)-1):down(s[i],s[i+1],'Yes' if i in [2,5,6] else 'No' if i==8 else None)
arrow([(2200,520),(2300,520),(2300,1427),(2200,1427)],'No',(2230,535))
arrow([(1350,907),(1250,907),(1250,1315),(1350,1315)],'No',(1270,935))
arrow([(1350,1050),(1290,1050),(1290,1315),(1350,1315)],'No',(1298,1065))
arrow([(2200,1315),(2250,1315),(2250,772),(2200,772)],'Yes',(2208,1235))
# Audio lane
q=[]
for yy,hh,tt,kind in [(1610,85,'DA_AudioInit: clear buffer\nStart circular I2S2 DMA','box'),(1730,90,'DMA transmits audio\nHalf / full buffer boundary reached','box'),(1855,90,'DMA1_Stream4_IRQHandler\nHAL_DMA_IRQHandler: hdma_spi2_tx','box'),(1980,100,'I2S half-complete / complete callback\ncomplete(0) or complete(1)','box'),(2115,100,'Clear consumed half to silence\nCount pending refill as underrun\nSet refill bit; return from interrupt','box'),(2270,100,'FOREGROUND: DA_AudioPump\nSkip if busy or audio not started\nOpen pending music and sound effects','box'),(2405,100,'Brief critical section:\nread and clear refill flag\nRestore previous interrupt state','box'),(2540,100,'Refill requested?','decision'),(2675,115,'fill_half: read PCM through FatFs / SD SPI\nMix music + up to 3 SFX voices\nClamp samples to signed 16-bit range','box'),(2825,100,'Buffer half safe to write?','decision'),(2960,110,'Yes: copy mix into inactive DMA half\nNo: count underrun and skip copy\nCheck other half; clear busy; return','box')]:
    q.append(box(rx,yy,rw,hh,tt,fill='#fff0cd' if kind=='decision' else '#ede9fa',diamond=kind=='decision'))
for i in range(len(q)-1):
    if i==4:arrow([(1775,2215),(1775,2270)],'refill flag',(1790,2225),dashed=True)
    else:down(q[i],q[i+1],'Yes' if i==7 else None)
arrow([(1350,2590),(1270,2590),(1270,3015),(1350,3015)],'No',(1280,2610))
text_center(1200,3160,'DMA audio: priority 0  |  SysTick: priority 15  |  ISR file access is deferred to foreground',small)
text_center(1200,3200,'Implemented source flow. ADC, PWM and UART are not active. Diagram groups helper functions for readability.',small)
im.save(out/'dogalive_complete_flowchart.png')
print(out/'dogalive_complete_flowchart.png')

