#include <stdint.h>
#include <string.h>
#include <assert.h>
#include <stdio.h>
#include "r15.h"
static union {uint32_t w[2048];uint8_t b[8192];} ram;
static union {uint32_t w[16384];uint8_t b[65536];} flash;
static uint32_t load=15999,mmio,checks,native_calls,stock_calls,move_calls,corrupt;
static const uint32_t a=0x33333301,b=0x22222201;
uint8_t *byte(unsigned x){if(x>=0x20000000&&x<0x20002000)return ram.b+x-0x20000000;if(x<0x10000)return flash.b+x;assert(0);return 0;}
uint32_t *word(unsigned x){if(x==0xe000e014)return &load;if(x==0x40020dc8)return &mmio;assert(!(x&3));return (uint32_t*)byte(x);}
uint16_t *half(unsigned x){assert(!(x&1));return (uint16_t*)byte(x);}
#define W(x) (*word(x))
#define B(x) (*byte(x))
#define H(x) (*half(x))
#define CHECK(x) do{assert(x);checks++;}while(0)
void command_hook(void),event_gate(void),admin_init(void),cadence15(void),pair_hook(unsigned,unsigned);
unsigned report_hook(uint8_t*,uint32_t,uint32_t,uint8_t*,unsigned);
void stock_action(void){stock_calls++;H(0x200000ee)=0;}
void stock_init(void){W(0x20001000)=0x4b543237;W(0x20001088)=11;}
void move(unsigned x,unsigned y){assert(x==7&&y<=100);move_calls++;}
unsigned stock_packet(uint8_t*out,uint32_t id,uint32_t seq,uint8_t*p,unsigned reason){(void)id;(void)seq;(void)p;memset(out,0,28);out[3]=reason?0x85:0x80;return reason?28:27;}
void remove_slot(unsigned i){unsigned n=B(0x200005e0);assert(i&&i<=n);memmove(byte(0x20000540+8*(i-1)),byte(0x20000540+8*i),(n-i)*8);B(0x200005e0)=n-1;memcpy(byte(0xf400),byte(0x20000540),164);native_calls++;}
void mock_pair(unsigned id,unsigned counter){unsigned n=B(0x200005e0);if(n<20)n++;B(0x200005e0)=n;W(0x20000540+8*(n-1))=id;W(0x20000544+8*(n-1))=counter>=100&&counter<=0xff0000?counter-100:0;memcpy(byte(0xf400),byte(0x20000540),164);if(corrupt)B(0xf400)^=1;}
void mock_native(unsigned addr,unsigned v){
 if(addr==0xba00)return;
 if(addr==0x71d8){if(H(0x200000ee))command_hook();return;}
 native_calls++;unsigned cfg=0x200005e4,pos=W(0x200000b8);
 switch(addr){case 0x6530:B(cfg)=v;break;
 case 0x6698:B(cfg+7)|=4;W(cfg+16)=pos;break;
 case 0x66cc:{unsigned raw=(v-1)^B(cfg);if(raw){W(cfg+12)=pos;if((int32_t)(W(cfg+8)-pos)<150)W(cfg+8)=pos+150;}else{W(cfg+8)=pos;if((int32_t)(pos-W(cfg+12))<150)W(cfg+12)=pos-150;}B(cfg+7)|=1<<raw;if((B(cfg+7)&3)==3)B(cfg+7)|=128;break;}
 case 0x6574:B(cfg)=0;B(cfg+2)=50;B(cfg+3)=30;B(cfg+4)=10;B(cfg+5)=220;B(cfg+6)=5;/* fall through */
 case 0x64f0:B(cfg+7)=0;W(cfg+8)=0xc0000000;W(cfg+12)=0x40000000;W(cfg+16)=W(0x200000b8)=W(0xf800)=0x80000000;break;
 case 0x686c:B(0x200005e0)=0;memset(byte(0xf400),255,512);return;
 default:assert(0);}
 W(cfg+20)=0x20210712;memcpy(byte(0xf600),byte(cfg),24);if(corrupt)B(0xf600+1)^=1;
}
static void init(void){memset(&ram,0,sizeof ram);memset(&flash,255,sizeof flash);load=15999;mmio=corrupt=0;admin_init();B(0x20000000)=1;W(0x20000540)=a;W(0x20000548)=b;B(0x200005e0)=2;memcpy(byte(0xf400),byte(0x20000540),164);W(0x200005f8)=0x20210712;W(0x200005ec)=0x80000400;W(0x200005f0)=0x80000000;B(0x200005eb)=0x83;W(0x200000b8)=0x80000200;memcpy(byte(0xf600),byte(0x200005e4),24);}
static void cmd(unsigned op,unsigned id,unsigned slot,unsigned ctr,unsigned tick){W(0x2000074c)=tick;H(0x200000ee)=op;W(0x200000ac)=id;B(0x200000b1)=slot;W(0x200000a8)=ctr;event_gate();}
static uint8_t out[28];static unsigned report(unsigned tick,unsigned reason){W(0x2000074c)=tick;cadence15();return report_hook(out,0x11111101,1,0,reason);}
static void expect(unsigned tick,unsigned type,unsigned op,unsigned result){CHECK(report(tick,0)==28&&out[3]==type&&out[17]==op&&out[18]==result);}
int main(void){init();cmd(0x1075,a,1,1,10);CHECK(report(260,0)==27);expect(261,0x87,0x6e,2);CHECK(report(262,0)==27);
 cmd(0x107b,a,1,2,300);CHECK(report(551,4)==28&&out[3]==0x85);B(0x20001030)=1;event_gate();B(0x20001030)=0;expect(552,0x86,0x7b,1);cmd(0x107d,a,1,3,600);expect(851,0x86,0x7b,0);CHECK(W(0xf800)==0x80000000);
 cmd(0x107b,a,1,4,1000);expect(1251,0x86,0x7b,1);unsigned nc=native_calls;cmd(0x1002,a,1,5,1300);cmd(0x107d,a,1,6,1400);expect(1651,0x86,0x7d,6);CHECK(native_calls==nc&&stock_calls>0);
 cmd(0x1079,a,1,7,1700);expect(1951,0x86,0x79,0);cmd(0x107a,a,1,8,2000);expect(2251,0x86,0x7a,0);CHECK(B(0x200005e4)==1);
 cmd(0x1076,a,1,9,2300);expect(2551,0x86,0x76,0);cmd(0x1077,a,1,10,2600);expect(2851,0x86,0x77,0);cmd(0x1078,a,1,11,2900);expect(3151,0x86,0x78,0);
 cmd(0x1061,a,1,12,3200);expect(3451,0x82,0,2);cmd(0x10f5,a,1,13,3500);expect(3751,0x82,255,1);CHECK(B(0x200005e0)==1&&W(0x20000540)==b);
 cmd(0x1061,b,1,1,3800);expect(4051,0x82,0,1);nc=native_calls;cmd(0x10f5,b,1,2,4100);CHECK(report(4351,0)==27&&native_calls==nc);
 H(0x200000ee)=0x305d;W(0x2000074c)=4400;pair_hook(a,123);H(0x200000ee)=0;expect(4651,0x86,0x5d,0);CHECK(out[23]==123&&out[19]==(a&255u));
 cmd(0x107c,b,1,3,4700);expect(4951,0x86,0x7c,1);cmd(0x107d,b,1,4,5000);expect(5251,0x86,0x7c,0);CHECK(B(0x200005e0)==0&&W(0xf400)==0xffffffff);
 init();corrupt=1;cmd(0x107a,a,1,1,1);expect(252,0x86,0x7a,5);init();load=9999;cmd(0x1075,a,1,1,20);CHECK(report(420,0)==27);expect(421,0x87,0x6e,2);
 init();cmd(0x107c,a,1,1,1);expect(252,0x86,0x7c,1);B(0x200000c8)=2;cadence15();B(0x200000c8)=0;nc=native_calls;cmd(0x107d,a,1,2,300);expect(551,0x86,0x7d,6);CHECK(native_calls==nc);cmd(0x1090,a,1,3,600);CHECK(move_calls==1);
 printf("PASS: %u integrated adapter assertions (mock native hardware)\n",checks);return 0;}
