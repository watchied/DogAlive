/* SysTick only queues bytes; UART transmission is polled without waiting in foreground. */
#include "usart.h"
static volatile unsigned log_head,log_tail;
static volatile bool log_ready;
static char log_queue[1024];
volatile uint32_t button_log_dropped;
static void log_line(const char *name,bool down){
 const char *suffix=down?" pressed\r\n":" released\r\n";
 unsigned n=strlen(name),m=strlen(suffix),h=log_head;
 if(((log_tail-h-1)&1023)<n+m){button_log_dropped++;return;}
 while(*name){log_queue[h]=*name++;h=(h+1)&1023;}
 while(*suffix){log_queue[h]=*suffix++;h=(h+1)&1023;}
 __DMB();log_head=h;
}
static void button_log_tick(void){
 if(!log_ready)return;
 static struct {GPIO_TypeDef *port;uint16_t pin;const char *name;bool raw,stable;uint32_t since;} b[]={
  {Up1_GPIO_Port,Up1_Pin,"UP"},{Down1_GPIO_Port,Down1_Pin,"DOWN"},
  {Left1_GPIO_Port,Left1_Pin,"LEFT"},{Right1_GPIO_Port,Right1_Pin,"RIGHT"},
  {A1_GPIO_Port,A1_Pin,"A"},{B1_GPIO_Port,B1_Pin,"B"},
  {Select1_GPIO_Port,Select1_Pin,"SELECT"},{OnOff_GPIO_Port,OnOff_Pin,"ON/OFF"}};
 uint32_t now=HAL_GetTick();
 for(unsigned i=0;i<8;i++){
  bool v=HAL_GPIO_ReadPin(b[i].port,b[i].pin)==GPIO_PIN_RESET;
  if(v!=b[i].raw){b[i].raw=v;b[i].since=now;}
  if(v!=b[i].stable&&now-b[i].since>=20){b[i].stable=v;log_line(b[i].name,v);}
 }
}
static void button_log_pump(void){
 if(log_tail!=log_head&&__HAL_UART_GET_FLAG(&huart3,UART_FLAG_TXE)){
  huart3.Instance->TDR=(uint8_t)log_queue[log_tail];
  __DMB();log_tail=(log_tail+1)&1023;
 }
}
static void test_delay(uint32_t ms){uint32_t start=HAL_GetTick();do{button_log_pump();}while(HAL_GetTick()-start<ms);}
