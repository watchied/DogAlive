from PIL import Image, ImageDraw, ImageFont
from pathlib import Path
import math
OUT=Path(r'C:/Users/ASUS/GitHub/DogAlive_pj/docs/diagrams'); OUT.mkdir(exist_ok=True)
FONT='C:/Windows/Fonts/arial.ttf'; BOLD='C:/Windows/Fonts/arialbd.ttf'
class Chart:
 def __init__(self,h,title,subtitle):
  self.im=Image.new('RGB',(1600,h),'white'); self.d=ImageDraw.Draw(self.im); self.nodes={}
  self.text(800,30,title,42,True); self.text(800,94,subtitle,23)
 def text(self,x,y,s,size=28,bold=False):
  f=ImageFont.truetype(BOLD if bold else FONT,size)
  for i,line in enumerate(s.split('\n')):
   bb=self.d.textbbox((0,0),line,font=f);self.d.text((x-(bb[2]-bb[0])/2,y+i*(size+10)),line,font=f,fill='#202d43')
 def node(self,k,y,h,s,kind='box',x=400,w=800):
  self.nodes[k]=(x,y,w,h)
  color={'box':'#edf3fb','decision':'#fff4d9','end':'#eaf5ed'}[kind]
  if kind=='decision':self.d.polygon([(x+w/2,y),(x+w,y+h/2),(x+w/2,y+h),(x,y+h/2)],fill=color,outline='#34445e',width=3)
  else:self.d.rounded_rectangle((x,y,x+w,y+h),radius=h//2 if kind=='end' else 4,fill=color,outline='#34445e',width=3)
  lines=s.split('\n');size=min(30,int((h-28)/len(lines))-10)
  if kind=='decision':size=min(size,27)
  self.text(x+w/2,y+(h-len(lines)*(size+10))/2-1,s,size)
 def point(self,k,side):
  x,y,w,h=self.nodes[k];return {'t':(x+w/2,y),'b':(x+w/2,y+h),'l':(x,y+h/2),'r':(x+w,y+h/2)}[side]
 def arrow(self,points,label=None,at=None):
  self.d.line(points,fill='#34445e',width=4)
  a,b=points[-2:];theta=math.atan2(b[1]-a[1],b[0]-a[0]);self.d.polygon([b,(b[0]-17*math.cos(theta-.45),b[1]-17*math.sin(theta-.45)),(b[0]-17*math.cos(theta+.45),b[1]-17*math.sin(theta+.45))],fill='#34445e')
  if label:
   x,y=at;f=ImageFont.truetype(BOLD,24);bb=self.d.textbbox((x,y),label,font=f);self.d.rectangle((bb[0]-6,bb[1]-4,bb[2]+6,bb[3]+4),fill='white');self.d.text((x,y),label,font=f,fill='#34445e')
 def down(self,a,b,label=None):
  p=self.point(a,'b');q=self.point(b,'t');self.arrow([p,q],label,(p[0]+15,(p[1]+q[1])/2-15))
 def bypass(self,a,b,side='r',lane=1330,label='No'):
  p=self.point(a,side);q=self.point(b,side);self.arrow([p,(lane,p[1]),(lane,q[1]),q],label,(lane+12,p[1]+20))
 def save(self,name):self.im.save(OUT/name)

c=Chart(3660,'DOGALIVE — MAIN PROGRAM FLOWCHART','Corrected sequence based on the current STM32CubeIDE source')
rows=[('start',160,65,'Power on / Reset','end'),('mpu',265,95,'MPU_Config()\nConfigure memory protection','box'),('hal',400,95,'HAL_Init(); SCB_EnableICache()\nInitialize HAL, SysTick and instruction cache','box'),('clock',535,85,'SystemClock_Config()\nConfigure system clock','box'),('periph',660,170,'Peripheral initialization, in order:\nGPIO → DMA → I2S2 → SPI1 → SDMMC1\n→ FatFs → USART3 UART\nDA_SD_GPIO_Init()','box'),('game',870,135,'DogAlive_Run()\nInitialize LCD, renderer, assets and game state\nInitialize audio; set state to MENU','box'),('running',1050,150,'running?','decision'),('time',1240,100,'Start frame: calculate deltaTime\nSDL_GetTicks() uses HAL_GetTick()','box'),('input',1380,120,'Retrieve events: SDL_PollEvent()\nHandle start, pause, resume, restart and respawn\nRead held keys and update bow input','box'),('update',1540,140,'Process game state and simulation substeps\nUpdate story; update eligible gameplay\nHandle movement, combat, stages and death','box'),('audio',1720,95,'Update boss / ending music and sound effects','box'),('draw',1855,120,'Draw scene, actors, story, HUD and menus\nBuild the 320 × 240 RGB565 framebuffer','box'),('feedback',2015,100,'DA_Feedback(): check damage\nCompare current HP with previous HP','box'),('damage',2160,170,'Playing now AND previously active\nAND current HP < previous HP?','decision'),('rumble',2370,100,'Activate vibration GPIO\nSet deadline: HAL_GetTick() + 250 ms','box'),('remember',2510,120,'If not playing: stop vibration and clear deadline\nStore current HP and playing state','box'),('present',2670,150,'SDL_RenderPresent()\nHash 16 × 16 tiles; send changed tiles to LCD\nPolling SPI1; service audio after each tile row','box'),('elapsed',2860,170,'Frame processing time < 16 ms?','decision'),('delay',3070,120,'SDL_Delay(16 - frameElapsed)\nService button logging and DA_AudioPump()\nwhile waiting','box')]
for k,y,h,t,kind in rows:c.node(k,y,h,t,kind)
for i in range(len(rows)-1):
 a,b=rows[i][0],rows[i+1][0];c.down(a,b,'Yes' if a in ['running','damage','elapsed'] else None)
c.bypass('damage','remember',lane=1300)
p=c.point('delay','b');q=c.point('running','r');c.arrow([p,(800,3230),(1450,3230),(1450,q[1]),q])
p=c.point('elapsed','l');c.arrow([p,(280,p[1]),(280,3230),(800,3230)],'No',(205,p[1]+20))
c.node('end',3340,140,'Close game resources and return\nmain() fallback loop: HAL_Delay(16)','end',x=400,w=800)
p=c.point('running','l');q=c.point('end','l');c.arrow([p,(140,p[1]),(140,q[1]),q],'No',(165,p[1]+20))
c.text(800,3530,'Overview: graphics-allocation failures return early; critical HAL failures enter Error_Handler().',22)
c.text(800,3570,'SysTick and audio DMA interrupts run asynchronously. A 16 ms target does not guarantee 60 FPS.',22)
c.save('dogalive_main_flowchart_corrected.png')

c=Chart(3470,'DOGALIVE — SYSTICK INTERRUPT FLOWCHART','Corrected debounce branches and complete eight-button sampling loop')
rows=[('start',160,85,'SysTick interrupt\nNominal interval: 1 ms','end'),('tick',285,95,'HAL_IncTick()\nAdvance the HAL time base','box'),('input',420,110,'DA_InputTick()\nCall button_log_tick()','box'),('ready',570,140,'inputReady?','decision'),('now',750,80,'now = HAL_GetTick()','box'),('deadline',870,150,'Vibration deadline active\nand reached?','decision'),('stop',1060,95,'Set vibration GPIO LOW\nClear rumbleUntil','box'),('read',1200,110,'Select next of eight buttons\nRead active-low GPIO into v','box'),('raw',1350,150,'v != b->raw?','decision'),('rawupdate',1540,110,'b->raw = v\nb->changed = now','box'),('stable',1710,180,'v != b->stable\nAND now - b->changed >= 15 ms?','decision'),('space',1940,160,'Event queue has space?\nnext != readEvent','decision'),('enqueue',2150,170,'b->stable = v\nCreate timestamped Key-Down / Key-Up event\nStore event; __DMB()\nPublish writeEvent = next','box'),('more',2410,160,'More buttons to process?','decision'),('return',2760,85,'Exit interrupt / Return','end')]
for k,y,h,t,kind in rows:c.node(k,y,h,t,kind)
for i in range(len(rows)-1):
 a,b=rows[i][0],rows[i+1][0]
 c.down(a,b,'Yes' if a in ['ready','deadline','raw','stable','space'] else 'No' if a=='more' else None)
c.bypass('ready','return',lane=1490)
c.bypass('deadline','read',lane=1300)
c.bypass('raw','stable',lane=1280)
c.bypass('stable','more',side='l',lane=180)
c.bypass('space','more',side='l',lane=280)
p=c.point('more','r');q=c.point('read','r');c.arrow([p,(1400,p[1]),(1400,q[1]),q],'Yes',(1413,p[1]-45))
c.text(800,2980,'Important: both branches of the raw-state check lead to the debounce condition.',27,True)
c.text(800,3040,'The timestamp changes only when the raw reading changes. Later ticks test the 15 ms interval.',23)
c.text(800,3100,'Queue: 32 slots, up to 31 pending events. If full, this sample does not accept the transition.',23)
c.text(800,3180,'Sources: Core/Src/stm32f7xx_it.c and Core/Src/dogalive_platform.c',23)
c.text(800,3240,'Vibration starts in the foreground; this interrupt turns it off after its deadline.',23)
c.save('dogalive_systick_flowchart_corrected.png')
print(OUT/'dogalive_main_flowchart_corrected.png')
print(OUT/'dogalive_systick_flowchart_corrected.png')
