from pathlib import Path
from datetime import datetime
import zipfile
root=Path('D:/watt/cube/gameboy')
names=['gameboy.ioc','Core/Inc/main.h','Core/Src/gpio.c','Core/Src/dogalive_platform.c','Core/Inc/dogalive/src/main.c']
texts={n:(root/n).read_text(encoding='utf-8-sig') for n in names}
backup=root/'Backup'/('pdf002-pins-'+datetime.now().strftime('%Y%m%d-%H%M%S')+'.zip')
with zipfile.ZipFile(backup,'w',zipfile.ZIP_DEFLATED) as z:
 for n in names:z.write(root/n,n)
s=texts['gameboy.ioc']
for old,new in [('PE4','PD12'),('PE13','PF13'),('PF15','PD11')]:
 s=s.replace('='+old+'\n','='+new+'\n').replace('\n'+old+'.','\n'+new+'.')
s=s.replace('PD11.GPIO_Label=Start1','PD11.GPIO_Label=OnOff')
texts['gameboy.ioc']=s
s=texts['Core/Inc/main.h']
s=s.replace('#define vibration_Pin GPIO_PIN_4','#define vibration_Pin GPIO_PIN_12').replace('#define vibration_GPIO_Port GPIOE','#define vibration_GPIO_Port GPIOD')
s=s.replace('#define Select1_GPIO_Port GPIOE','#define Select1_GPIO_Port GPIOF')
s=s.replace('#define Start1_Pin GPIO_PIN_15','#define OnOff_Pin GPIO_PIN_11').replace('#define Start1_GPIO_Port GPIOF','#define OnOff_GPIO_Port GPIOD')
texts['Core/Inc/main.h']=s
s=texts['Core/Src/gpio.c']
s=s.replace('/*Configure GPIO pins : Right1_Pin A1_Pin B1_Pin SD_DETECT_Pin\n                           Start1_Pin */','/*Configure GPIO pins : Right1_Pin A1_Pin B1_Pin SD_DETECT_Pin */')
s=s.replace('Right1_Pin|A1_Pin|B1_Pin|SD_DETECT_Pin\n                          |Start1_Pin;','Right1_Pin|A1_Pin|B1_Pin|SD_DETECT_Pin;')
anchor='  /*Configure GPIO pins : LCD_RST_Pin CS_Pin D_C_Pin */'
assert anchor in s
s=s.replace(anchor,'''  /*Configure GPIO pin : OnOff_Pin (active-low momentary button) */
  GPIO_InitStruct.Pin = OnOff_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(OnOff_GPIO_Port, &GPIO_InitStruct);

'''+anchor)
assert 'Start1_Pin' not in s
texts['Core/Src/gpio.c']=s
s=texts['Core/Src/dogalive_platform.c'].replace('Start1_GPIO_Port,Start1_Pin','OnOff_GPIO_Port,OnOff_Pin')
texts['Core/Src/dogalive_platform.c']=s
s=texts['Core/Inc/dogalive/src/main.c'].replace('Start:','On/Off:')
texts['Core/Inc/dogalive/src/main.c']=s
for n,s in texts.items():(root/n).write_text(s,encoding='utf-8')
print('PDF002 pin mapping installed. Backup:',backup)
