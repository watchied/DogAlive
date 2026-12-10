from pathlib import Path
from datetime import datetime
import zipfile,shutil,re
from audio_hooks import patch_audio
repo=Path(__file__).resolve().parents[3];port=repo/'ports/stm32';root=Path('D:/watt/cube/gameboy')
backup=root/'Backup'/('spi-audio-'+datetime.now().strftime('%Y%m%d-%H%M%S')+'.zip')
with zipfile.ZipFile(backup,'w',zipfile.ZIP_DEFLATED) as z:
 for folder in ['Core','FATFS']:
  for p in (root/folder).rglob('*'):
   if p.is_file():z.write(p,p.relative_to(root))
 for p in list(root.glob('*.ld'))+[root/'gameboy.ioc']:z.write(p,p.name)
dest=root/'Core/Inc/dogalive'
shutil.copy2(port/'audio_mixer.c',root/'Core/Src/dogalive_audio.c')
shutil.copy2(port/'sd_spi.c',root/'Core/Src/dogalive_sd_spi.c')
for name in ['audio.h','sfx_ids.h']:shutil.copy2(port/name,dest/name)
patch_audio(dest)
p=root/'Core/Src/main.c';s=p.read_text(encoding='utf-8-sig')
s=s.replace('int DogAlive_Run(void);','int DogAlive_Run(void);\nvoid DA_SD_GPIO_Init(void);')
s=s.replace('  DogAlive_Run();','  DA_SD_GPIO_Init();\n  DogAlive_Run();');p.write_text(s,encoding='utf-8')
p=root/'FATFS/App/fatfs.c';s=p.read_text(encoding='utf-8-sig')
s=s.replace('/* USER CODE BEGIN Variables */','/* USER CODE BEGIN Variables */\nextern const Diskio_drvTypeDef DA_SPI_Driver;')
s=s.replace('/* USER CODE BEGIN Init */','/* USER CODE BEGIN Init */\n  FATFS_UnLinkDriver(SDPath);\n  retSD = FATFS_LinkDriver(&DA_SPI_Driver, SDPath);');p.write_text(s,encoding='utf-8')
for p in root.glob('STM32F767ZITX_*.ld'):
 s=p.read_text();s=re.sub(r'(RAM\s*\(xrw\)\s*:\s*ORIGIN\s*=\s*0x20000000,\s*LENGTH\s*=\s*)512K',r'\g<1>496K',s)
 anchor='  /* Remove information from the compiler libraries */'
 assert anchor in s
 s=s.replace(anchor,'  .dma_audio 0x2007C000 (NOLOAD) : { KEEP(*(.dma_audio)) } >DMA_RAM\n\n'+anchor)
 pos=s.index('MEMORY');brace=s.index('{',pos);s=s[:brace+1]+'\n  DMA_RAM (xrw) : ORIGIN = 0x2007C000, LENGTH = 16K\n'+s[brace+1:]
 p.write_text(s)
p=root/'gameboy.ioc';s=p.read_text()
if 'PA4.Signal=' not in s:
 n=int(re.search(r'Mcu.PinsNb=(\d+)',s)[1]);s=s.replace(f'Mcu.PinsNb={n}',f'Mcu.PinsNb={n+1}')
 s+=f'\nMcu.Pin{n}=PA4\nPA4.GPIOParameters=PinState,GPIO_Label\nPA4.GPIO_Label=SD_CS\nPA4.PinState=GPIO_PIN_SET\nPA4.Locked=true\nPA4.Signal=GPIO_Output\n'
p.write_text(s)
shutil.copytree(port/'sd-card/DOGALIVE',root/'SDCard/DOGALIVE',dirs_exist_ok=True)
print('Installed SPI SD and mixed audio; backup:',backup)
