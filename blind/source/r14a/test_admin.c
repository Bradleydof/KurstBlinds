#include <stdint.h>
#include <stddef.h>
#ifndef NATIVE
#include <stdio.h>
#include <stdlib.h>
static uint32_t mem[0x600/4];
#define MEM ((uint8_t*)mem)
#else
#define MEM ((uint8_t*)0x20001900u)
#endif
/* Compact mock regions: no accesses to real factory RAM, MMIO or flash. */
static unsigned offset(unsigned a){
 if(a>=0x20001000u&&a<0x200012a0u)return a-0x20001000u;
 if(a>=0x20000540u&&a<0x20000600u)return 0x2a0u+a-0x20000540u;
 if(a>=0x20000000u&&a<0x20000100u)return 0x360u+a-0x20000000u;
 if(a>=0xf400u&&a<0xf4a4u)return 0x460u+a-0xf400u;
 if(a==0x2000074cu)return 0x504u;
 if(a==0xe000e014u)return 0x508u;
 return 0x50cu;
}
uint32_t*word(unsigned a){return (uint32_t*)(MEM+offset(a));}
uint16_t*half(unsigned a){return (uint16_t*)(MEM+offset(a));}
uint8_t*byte(unsigned a){return MEM+offset(a);}
#define W(a) (*word(a))
#define B(a) (*byte(a))
#define H(a) (*half(a))
#define M W(0x20001000u)
#define CNT B(0x200005e0u)
#define RID(i) W(0x20000540u+8*(i))
#define REF(i) W(0x20000544u+8*(i))
#define LOG(i) (*(uint32_t*)(MEM+0x510+4*(i)))
#define A 0x200011d4u
void stock_action(void){LOG(0)++;}
void stock_init(void){LOG(1)++;M=0x4b543237;W(0x20001088)=11;}
void move(unsigned a,unsigned p){LOG(2)++;LOG(3)=a;LOG(4)=p;}
void remove_slot(unsigned s){LOG(5)++;if(!s||s>CNT)return;CNT--;RID(s-1)=RID(CNT);REF(s-1)=REF(CNT);if(!LOG(6))for(unsigned i=0;i<41;i++)W(0xf400+4*i)=W(0x20000540+4*i);}
unsigned make_packet(uint8_t*,uint32_t,uint32_t,const uint8_t*,unsigned);
unsigned stock_packet(uint8_t*out,uint32_t s,uint32_t q,uint8_t*p,unsigned r){return make_packet(out,s,q,p,r);}
void command_hook(void),admin_init(void);
unsigned report_hook(uint8_t*,uint32_t,uint32_t,uint8_t*,unsigned);
static void init(void){for(unsigned i=0;i<0x580u;i+=4)*(uint32_t*)(MEM+i)=0;admin_init();CNT=3;RID(0)=0x1231;RID(1)=0x5671;RID(2)=0x9ab1;REF(0)=10;REF(1)=10;REF(2)=10;B(0x200005eb)=0x83;W(0xe000e014)=9999;W(0x2000074c)=100;}
static void cmd(unsigned e,unsigned sender,unsigned slot,unsigned v){H(0x200000ee)=e;W(0x200000ac)=sender;B(0x200000b1)=slot;W(0x200000a8)=v;command_hook();}
static unsigned pkt(uint8_t*out,unsigned reason){uint8_t p[8]={42,255,0,7,0x64,0x19,0,0};return report_hook(out,0x11111101,0x1234,p,reason);}
#define CHECK(c,n) do{if(!(c))return (n);}while(0)
static unsigned test(void){uint8_t f[28];
#ifdef NATIVE
 init();cmd(0x1090+37,0x1231,1,20);CHECK(LOG(2)==1&&LOG(3)==7&&LOG(4)==37,3);
 init();cmd(0x1062,0x1231,1,20);CHECK(pkt(f,0)==28&&f[3]==0x82&&f[17]==1&&f[18]==3,10);
 for(unsigned i=0;i<28;i++)MEM[0x540+i]=f[i];
 cmd(0x10f5,0x1231,1,21);CHECK(LOG(5)==1&&CNT==2&&RID(1)==0x9ab1,12);
 CHECK(pkt(f,0)==28&&f[17]==255&&f[18]==2,13);
 for(unsigned i=0;i<28;i++)MEM[0x55c+i]=f[i];
#else
 init();CHECK(LOG(1)==1,1);cmd(0x1001,0x1231,1,11);CHECK(LOG(0)==1,2);
 for(unsigned i=0;i<=100;i++){cmd(0x1090+i,0x1231,1,20+i);CHECK(LOG(2)==i+1&&LOG(3)==7&&LOG(4)==i,3);}
 cmd(0x1090,0x1231,1,120);CHECK(LOG(2)==101,4);
 cmd(0x2090,0x1231,1,121);cmd(0x3090,0x1231,1,122);cmd(0x1090,0x5671,1,123);cmd(0x1090,0x1231,0,124);CHECK(LOG(2)==101,5);
 B(0x20000023)=1;cmd(0x1090,0x1231,1,125);CHECK(LOG(2)==101,6);B(0x20000023)=0;
 B(0x200005eb)=0;cmd(0x1090,0x1231,1,126);CHECK(LOG(2)==101,7);
 init();cmd(0x1062,0x1231,1,20);CHECK(W(A)==1&&LOG(5)==0,8);CHECK(pkt(f,2)==28&&f[3]==0x85&&W(A)==1,9);
 CHECK(pkt(f,0)==28&&f[3]==0x82&&f[4]==9&&f[17]==1&&f[18]==3&&f[19]==0x71&&f[20]==0x56&&f[23]==20,10);
 for(unsigned i=0;i<28;i++)MEM[0x540+i]=f[i];
 CHECK(pkt(f,0)==27&&f[3]==0x80,11);cmd(0x10f5,0x1231,1,21);CHECK(LOG(5)==1&&CNT==2&&RID(1)==0x9ab1,12);
 CHECK(pkt(f,0)==28&&f[17]==255&&f[18]==2&&f[19]==0x71&&f[20]==0x56&&f[23]==21,13);
 for(unsigned i=0;i<28;i++)MEM[0x55c+i]=f[i];
 cmd(0x10f5,0x1231,1,22);CHECK(LOG(5)==1,14);
 init();cmd(0x1062,0x1231,1,20);pkt(f,0);W(0x2000074c)=5100;cmd(0x10f5,0x1231,1,21);CHECK(LOG(5)==0,15);
 init();cmd(0x1062,0x1231,1,20);pkt(f,0);RID(1)=0xaaa1;cmd(0x10f5,0x1231,1,21);CHECK(LOG(5)==0,16);
 init();cmd(0x1062,0x1231,1,20);pkt(f,0);cmd(0x10f5,0x9ab1,3,21);CHECK(LOG(5)==0,17);
 init();cmd(0x1061,0x1231,1,20);pkt(f,0);cmd(0x10f5,0x1231,1,21);CHECK(LOG(5)==0,18);
 init();cmd(0x1062,0x1231,1,20);pkt(f,0);B(0x200000c8)=2;cmd(0x10f5,0x1231,1,21);CHECK(LOG(5)==0,19);
 init();cmd(0x1062,0x1231,1,20);pkt(f,0);LOG(6)=1;cmd(0x10f5,0x1231,1,21);CHECK(LOG(5)==1&&pkt(f,0)==28&&f[17]==254,20);
 init();cmd(0x1062,0x1231,1,20);W(0x2000074c)=5100;CHECK(pkt(f,0)==27&&W(A)==0,21);
 init();cmd(0x1074,0x1231,1,20);CHECK(pkt(f,0)==28&&f[17]==19&&f[18]==3&&f[19]==0,22);
 init();W(0x20001090)=1;cmd(0x1062,0x1231,1,20);CHECK(!W(A),23);
 init();H(0x200000f0)=0x1001;cmd(0x1090,0x1231,1,20);CHECK(!LOG(2),24);
 init();cmd(0x1062,0x1231,1,20);pkt(f,0);cmd(0x1002,0x1231,1,21);cmd(0x10f5,0x1231,1,22);CHECK(!LOG(5),25);
 #endif
 return 0;
}
#ifdef NATIVE
__attribute__((section(".entry"),used,noreturn)) void entry(void){unsigned r=test();*(volatile uint32_t*)0x20001884u=r;*(volatile uint32_t*)0x20001880u=r?0xBAD14000u|r:0x52313441u;__asm volatile("bkpt #0");for(;;){}}
#else
int main(void){unsigned r=test();if(r){printf("FAIL %u\n",r);return 1;}puts("PASS: all 101 target values; 25 command/report test groups; stock callbacks mocked");return 0;}
#endif
