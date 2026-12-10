from pathlib import Path
from datetime import datetime
import shutil
root=Path('D:/watt/cube/gameboy')
p=root/'Core/Src/dogalive_sd_spi.c'
s=p.read_text(encoding='utf-8-sig')
assert 'dogalive_sd_command' not in s
s=s.replace('volatile uint32_t dogalive_sd_error;','''volatile uint32_t dogalive_sd_error;
volatile uint32_t dogalive_sd_command, dogalive_sd_response;
volatile uint32_t dogalive_sd_stage, dogalive_sd_ready_byte;
volatile uint32_t dogalive_sd_cmd8_echo, dogalive_sd_ocr;
/* response 256 means timeout waiting for ready BEFORE sending the command.
 * response 255 means no R1 response after sending the command. */''')
s=s.replace('if(exchange(255)==255)return 1;','dogalive_sd_ready_byte=exchange(255);if(dogalive_sd_ready_byte==255)return 1;')
s=s.replace(' release();HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_RESET);\n if(!ready())return 255;',
''' dogalive_sd_command=cmd;dogalive_sd_response=256;
 release();HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_RESET);
 if(!ready())return 255;
 dogalive_sd_response=255;''')
s=s.replace('if(!(r&0x80))return r;','if(!(r&0x80)){dogalive_sd_response=r;return r;}')
s=s.replace('dogalive_sd_error=0;','dogalive_sd_error=0;dogalive_sd_stage=1;dogalive_sd_cmd8_echo=0;dogalive_sd_ocr=0;',1)
s=s.replace(' do{r=command(0,0);}', ' dogalive_sd_stage=2;\n do{r=command(0,0);}')
s=s.replace('  int v2=command(8,0x1AA)==1;', '  dogalive_sd_stage=3;\n  int v2=command(8,0x1AA)==1;')
s=s.replace('  if(!v2||', '  dogalive_sd_cmd8_echo=((uint32_t)ocr[0]<<24)|((uint32_t)ocr[1]<<16)|((uint32_t)ocr[2]<<8)|ocr[3];\n  if(!v2||')
s=s.replace('   t=HAL_GetTick();do{r=command(55,0);', '   dogalive_sd_stage=4;\n   t=HAL_GetTick();do{r=command(55,0);')
s=s.replace('   if(r==0&&command(58,0)==0){','   if(r==0)dogalive_sd_stage=5;\n   if(r==0&&command(58,0)==0){')
s=s.replace('    blockAddressed=', '    dogalive_sd_ocr=((uint32_t)ocr[0]<<24)|((uint32_t)ocr[1]<<16)|((uint32_t)ocr[2]<<8)|ocr[3];\n    dogalive_sd_stage=6;\n    blockAddressed=')
s=s.replace('end();if(status)dogalive_sd_error=2;return status;', 'end();if(status)dogalive_sd_error=2;else dogalive_sd_stage=7;return status;')
b=root/'Backup'/('sd-diagnostics-'+datetime.now().strftime('%Y%m%d-%H%M%S')+'.c')
shutil.copy2(p,b);p.write_text(s,encoding='utf-8')
Path(__file__).resolve().parents[1].joinpath('sd_spi.c').write_text(s,encoding='utf-8')
print('SD diagnostic variables added. Backup:',b)
