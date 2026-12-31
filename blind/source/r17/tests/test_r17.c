#define HOST_TEST
#include <stdio.h>
#include <assert.h>
#include <string.h>
#include "../source/r17.c"
unsigned original_start_guard(void){return 0;}
static uint32_t mem[0x2000/4],load,ifr;static unsigned stock_irq,stock_sleep,stock_cad,stock_init,keep_calls,rf_len=27,rf_type=0x80,simulate_finish,simulate_start,simulate_wake,sleep_force;static unsigned checks;
uint32_t *word(unsigned a){if(a==0xe000e014)return &load;if(a==0x40000f10)return &ifr;assert(a>=0x20000000&&a<0x20002000&&!(a&3));return &mem[(a-0x20000000)/4];}
uint8_t *byte(unsigned a){return (uint8_t*)word(a&~3u)+(a&3);}
void keep(unsigned n){keep_calls++;if(KEEP<n)KEEP=n;}
unsigned packet(uint8_t*out,uint32_t src,uint32_t seq,uint8_t*p,unsigned reason){(void)src;(void)seq;(void)p;(void)reason;memset(out,0x5a,28);out[3]=rf_type;return rf_len;}
void call0(unsigned a){switch(a){case 0xc550:stock_init++;W(S)=0x4b543237;W(S+0x88)=11;break;case 0x5fb4:stock_irq++;if(ifr&1){WAKE=1;ifr=0;}break;case 0x5fd0:stock_sleep++;if(!KEEP){assert(X->sleeping);WAKE=simulate_wake;if(sleep_force)X->lp=X->due;assert(wake_check()>=2);TICK=0;KEEP=500;}break;case 0xc6f0:stock_cad++;if(simulate_start&&PEND&&!DELAY){uint8_t b[28];packet16(b,0,0,0,0);LIMIT=100;EN=1;}if(simulate_finish&&LIMIT){LIMIT=0;EN=0;PEND=1;DELAY=30000000;HOLD=31000000;}break;default:assert(0);}}
#define C(x) do{assert(x);checks++;}while(0)
static void reset(void){memset(mem,0,sizeof mem);load=15999;ifr=0;stock_irq=stock_sleep=stock_cad=stock_init=keep_calls=0;rf_len=27;rf_type=0x80;simulate_finish=simulate_start=simulate_wake=sleep_force=0;B(0x20000000)=1;init16();}
static void tick(unsigned n){TICK+=n;ifr=1;lp_irq();}
int main(void){
 reset();C(stock_init==1&&valid()&&X->slots==3&&X->due==16);lp_irq();C(stock_irq==1&&X->lp==0);for(int i=0;i<9;i++)tick(63);C(X->lp==9&&X->samples==8);cadence16();C(X->samples==9&&X->period_us==63000&&X->hour==57143&&X->gap==177);C(!PEND&&!X->request);
 X->lp=16;simulate_start=1;cadence16();C(X->request&&X->heartbeat&&LIMIT&&EN);simulate_start=0;simulate_finish=1;cadence16();C(!LIMIT&&!EN&&!X->request&&X->slots==2&&X->due==16+177);C(!PEND&&DELAY==IDLE_DELAY&&!HOLD);
 KEEP=0;simulate_wake=3;sleep16();C(stock_sleep==1&&W(S+4)==TICK&&KEEP==500&&!X->sleeping);C(X->samples==9);
 X->lp=X->due-1;cadence16();C(!PEND&&!X->request);X->lp++;simulate_start=1;simulate_finish=0;cadence16();C(X->request&&X->heartbeat);simulate_start=0;simulate_finish=1;cadence16();C(X->slots==1&&X->due==X->lp+X->gap);
 X->lp=X->due;simulate_start=1;simulate_finish=0;cadence16();simulate_start=0;simulate_finish=1;cadence16();C(X->slots==3&&X->due==16+57143&&!PEND&&!HOLD);
 reset();X->lp=16;cadence16();C(X->request);TICK=5000;cadence16();C(!X->request&&X->slots==2&&!PEND&&!HOLD);C(X->due==16+220);
 reset();X->lp=16;B(0x200000c8)=2;cadence16();C(!X->request&&stock_cad==1);B(0x200000c8)=0;W(S+0x90)=1;cadence16();C(!X->request);W(S+0x90)=0;Q=1;cadence16();C(!X->request&&KEEP==64);Q=0;PREP=1;KEEP=0;sleep16();C(KEEP==64&&PREP==1);PREP=0;
 reset();X->lp=16;LOW=1;WAKE=1;X->sleeping=1;C(wake_check()==1);WAKE=3;C(wake_check()==3);LOW=0;WAKE=1;C(wake_check()==2);X->lp=15;C(wake_check()==1);X->sleeping=0;X->lp=16;C(wake_check()==1);
 reset();X->lp=15;OWNER=1;SELECT_LOAD=15999;STAMP=0;TICK=5000;simulate_wake=2;sleep16();C(!OWNER&&W(S+4)==0&&!X->sleeping);C(!PREP&&!REPLY&&!Q);
 reset();X->lp=16;cadence16();uint8_t b[28];rf_type=0x87;rf_len=28;C(packet16(b,0,0,0,0)==28&&!X->heartbeat&&b[3]==0x87&&b[27]==0x5a);rf_type=0x80;rf_len=27;C(packet16(b,0,0,0,1)==27&&!X->heartbeat);C(packet16(b,0,0,0,0)==27&&X->heartbeat);
 reset();X->lp=16;simulate_start=1;cadence16();simulate_start=0;simulate_finish=1;B(0x200000c8)=2;cadence16();C(PEND&&HOLD==31000000);C(X->slots==2); /* motion policy unchanged */
 reset();X->slots=2;X->due=300;X->lp=200;LIMIT=100;EN=1;simulate_finish=1;cadence16();C(X->due==420&&!PEND); /* urgent/other TX resets gap */
 reset();X->lp=16;simulate_start=1;rf_len=28;rf_type=0x87;cadence16();C(X->request&&!X->heartbeat);simulate_start=0;simulate_finish=1;cadence16();C(!X->request&&X->slots==3&&X->due==236&&!PEND);
 reset();X->due=0xffffffffu;X->lp=0xfffffffeu;C(!due(X->lp,X->due));X->lp=0;C(due(X->lp,X->due));C(!due(0xffffffffu,1));
 reset();X->lp=15;simulate_wake=1;sleep_force=1;sleep16();C(KEEP==500&&!X->sleeping&&X->lp==X->due);C(X->last_load==0);
 reset();LOW=1;PREP=1;Q=1;REPLY=1;OWNER=1;simulate_wake=3;sleep16();C(!PREP&&!Q&&!REPLY&&!OWNER);C(KEEP==500);
 reset();X->magic=0;cadence16();C(stock_cad==1);lp_irq();C(!X->lp);WAKE=1;C(wake_check()==1);
 reset();X->lp=16;simulate_start=1;cadence16();C(EN&&LIMIT);
 CLAIM++;simulate_start=0;simulate_finish=1;cadence16();C(cooling()&&X->retry_pending&&X->fail_streak==1&&X->retry_due==16+220);C(!EN&&!LIMIT&&!PEND&&!HOLD&&!X->request&&start_guard17()==1);
 simulate_finish=0;W(S+0x90)=1;PEND=1;HOLD=4000000;DELAY=0;cadence16();C(!PEND&&!HOLD&&W(S+0x90)==1&&start_guard17()==1);
 KEEP=0;simulate_wake=3;sleep16();C(!X->sleeping&&X->retry_pending&&W(S+0x90)==1);X->sleeping=1;WAKE=1;X->lp=X->retry_due-1;C(wake_check()==1);X->lp++;C(wake_check()==2);X->sleeping=0;cadence16();C(!cooling()&&!X->retry_pending&&start_guard17()==0&&PEND);
 CLAIM++;cadence16();C(cooling()&&X->fail_streak==2&&X->retry_due==X->lp+440);X->lp=X->retry_due;cadence16();SETUP++;cadence16();C(cooling()&&X->fail_streak==3&&X->retry_due==X->lp+1320);X->lp=X->retry_due;cadence16();DEADLINE++;cadence16();C(X->fail_streak==3&&X->retry_due==X->lp+1320);
 X->lp=X->retry_due;cadence16();COMPLETED++;cadence16();C(X->fail_streak==0);
 reset();X->lp=0xfffffff0u;CLAIM++;cadence16();C(cooling()&&X->retry_due==204u);X->lp=204;C(!cooling());
 reset();CLAIM++;cadence16();Q=1;KEEP=0;sleep16();C(KEEP==64&&Q==1);C(start_guard17()==1);
 printf("PASS: %u R17 mock scheduler, failure throttling, sleep, IRQ, priority, timeout, wrap and packet transparency assertions\n",checks);return 0;
}
