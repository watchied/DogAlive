#pragma once
#include <stdint.h>
typedef unsigned UINT;typedef int FRESULT;typedef int FATFS;
typedef struct {int kind;unsigned pos;} FIL;
#define FR_OK 0
#define FA_READ 1
extern FATFS SDFatFS;extern char SDPath[4];
int f_mount(FATFS*,const char*,int);int f_open(FIL*,const char*,int);
int f_read(FIL*,void*,unsigned,UINT*);int f_lseek(FIL*,unsigned);int f_close(FIL*);
