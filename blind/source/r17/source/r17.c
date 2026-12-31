/* R17 production scheduling: retain R16 native motor and sleep paths; throttle RF hardware failures. */
#include <stdint.h>
#include "r15.h"
#ifdef HOST_TEST
extern uint32_t *word(unsigned);extern uint8_t *byte(unsigned);
extern void call0(unsigned),keep(unsigned);
extern unsigned packet(uint8_t*,uint32_t,uint32_t,uint8_t*,unsigned);
#define W(a) (*word(a))
#define B(a) (*byte(a))
#define CALL(a) call0(a)
#else
#define W(a) (*(volatile uint32_t*)(a))
#define B(a) (*(volatile uint8_t*)(a))
#define CALL(a) ((void(*)(void))((a)|1u))()
#define keep(n) ((void(*)(unsigned))0x60d5u)(n)
#define packet ((unsigned(*)(uint8_t*,uint32_t,uint32_t,uint8_t*,unsigned))0xc829u)
#endif
#define S 0x20001000u
#define TICK W(0x2000074cu)
#define LOAD W(0xe000e014u)
#define MOTION ((B(0x200000c8u)>>1)&3u)
#define PAIR (W(0x200000f0u)&0xffffu)
#define LOW B(0x20000023u)
#define LIMIT W(S+40)
#define EN B(S+48)
#define PEND B(S+47)
#define DELAY W(S+8)
#define HOLD W(S+12)
#define Q W(0x200011d4u)
#define OWNER W(0x200011dcu)
#define STAMP W(0x200011e4u)
#define SELECT_LOAD W(0x200011fcu)
#define PREP B(0x200012b0u)
#define REPLY B(0x200012c7u)
#define WAKE B(0x20000014u)
#define KEEP W(0x200000f8u)
#define MAGIC 0x52313750u
#define CLAIM W(S+0xc8u)
#define SETUP W(S+0xccu)
#define DEADLINE W(S+0xc4u)
#define COMPLETED W(S+0xbcu)
#define IDLE_DELAY 0xffffffffu
/* 88 bytes, 0x1310..0x1367; below the DMA waveform buffer at 0x1700. */
typedef struct {uint32_t magic,lp,last_tick,last_load,sum,samples,period_us,hour,gap,due,started,attempt_tick,attempt_load,slots,request,heartbeat,sleeping,retry_pending,retry_due,fail_stamp,success_stamp,fail_streak;} state;
_Static_assert(sizeof(state)==88,"SRAM allocation");
#ifdef HOST_TEST
#define X ((volatile state*)word(0x20001310u))
#else
#define X ((volatile state*)0x20001310u)
#endif
static unsigned valid(void){return X->magic==MAGIC&&W(S)==0x4b543237u&&W(S+0x88)==11u;}
static unsigned due(uint32_t now,uint32_t deadline){return (int32_t)(now-deadline)>=0;}
static unsigned urgent(void){return W(S+0x90)||W(S+0x94)||W(S+0x9c);}
static unsigned admin(void){return Q||PREP||REPLY||(OWNER&&LOAD==SELECT_LOAD&&(TICK-STAMP)<5000u);}
static unsigned quiet(void){return B(0x20000000u)==1&&!PAIR&&!MOTION&&!LOW;}
static unsigned cooling(void){return X->retry_pending&&!due(X->lp,X->retry_due);}
/* Replace ONLY the existing pre-warmup native telemetry eligibility call at AE50.
   Other calls to the original guard, including during active transmission, stay intact. */
__attribute__((used)) unsigned start_guard17(void){
 if(valid()&&cooling())return 1;
#ifdef HOST_TEST
 extern unsigned original_start_guard(void);return original_start_guard();
#else
 return ((unsigned(*)(void))0xb5f1u)();
#endif
}
static void observe_failures(void){
 uint32_t good=COMPLETED,bad=CLAIM+SETUP+DEADLINE;
 if(good!=X->success_stamp){X->success_stamp=good;X->fail_streak=0;}
 if(bad!=X->fail_stamp){X->fail_stamp=bad;if(X->fail_streak<3)X->fail_streak++;
  X->retry_due=X->lp+X->gap*(X->fail_streak==3?6u:X->fail_streak);X->retry_pending=1;}
}
static void release_hold(void){if(!EN&&!LIMIT){PEND=0;DELAY=IDLE_DELAY;HOLD=0;}}
static unsigned can_request(void){return !cooling()&&quiet()&&!urgent()&&!admin()&&!EN&&!LIMIT&&(LOAD==15999u||LOAD==9999u);}
/* Division only in foreground, once per boot. */
static uint32_t divceil(uint32_t n,uint32_t d){uint32_t q=0,r=0;for(unsigned i=32;i;i--){r=(r<<1)|((n>>(i-1))&1u);q<<=1;if(r>=d){r-=d;q|=1;}}return q+(r!=0);}
__attribute__((used)) void init16(void){CALL(0xc550);volatile uint32_t *p=(volatile uint32_t*)X;for(unsigned i=0;i<sizeof(state)/4;i++)p[i]=0;X->period_us=53333;X->hour=67500;X->gap=220;X->slots=3;X->due=16;X->magic=MAGIC;}
/* Exact native LPTIM IRQ first; never interfere with wake flags or hardware. */
__attribute__((used)) void lp_irq(void){unsigned hit=W(0x40000f10u)&1u;CALL(0x5fb4);if(!hit||X->magic!=MAGIC)return;X->lp++;
 if(!X->sleeping&&X->samples<8){uint32_t t=TICK,l=LOAD,d=t-X->last_tick;unsigned us=0;
  if(l==X->last_load&&d<4000u){if(l==15999u)us=d*1000u;else if(l==9999u)us=d*625u;}
  if(us>=30000u&&us<=120000u){X->sum+=us;X->samples++;}else{X->sum=0;X->samples=0;}
  X->last_tick=t;X->last_load=l;
 }
}
/* This replaces only the two-instruction native wake-flag read after WFI. */
__attribute__((used)) unsigned wake_check(void){unsigned f=WAKE;if(f>=2)return f;if(valid()&&X->sleeping&&!cooling()&&(due(X->lp,X->due)||(X->retry_pending&&due(X->lp,X->retry_due)))&&quiet())return 2;return f;}
/* Keep native sleep service and restore intact. Invalidate time-based selection
   across actual sleep, where native SysTick starts a new epoch. */
__attribute__((used)) void sleep16(void){if(!valid()){CALL(0x5fd0);return;}
 if(EN||LIMIT||(quiet()&&(admin()||(!cooling()&&(X->request||(can_request()&&(due(X->lp,X->due)||X->retry_pending))))))){keep(64);CALL(0x5fd0);return;}
 if(KEEP){CALL(0x5fd0);return;}
 OWNER=0;PREP=0;REPLY=0;Q=0;X->request=0;X->heartbeat=0;X->sleeping=1;CALL(0x5fd0);X->sleeping=0;W(S+4)=TICK;
 /* Discard incomplete calibration across a clock reset. */
 if(X->samples<8){X->samples=0;X->sum=0;X->last_load=0;}
}
static void advance(void){if(X->slots>1){X->slots--;X->due=X->lp+X->gap;}else{X->slots=3;X->due=X->started+X->hour;if(due(X->lp,X->due))X->due=X->lp+X->hour;}X->request=0;X->heartbeat=0;}
/* Called inside existing packet builder; preserve exact report output. */
__attribute__((used)) unsigned packet16(uint8_t*out,uint32_t src,uint32_t seq,uint8_t*p,unsigned reason){unsigned n=packet(out,src,seq,p,reason);if(valid())X->heartbeat=X->request&&quiet()&&!reason&&n==27&&out[3]==0x80;return n;}
__attribute__((used)) void cadence16(void){if(!valid()){CALL(0xc6f0);return;}
 if(X->samples==8){uint32_t p=X->sum>>3;X->period_us=p;X->hour=divceil(3600000000u,p);X->gap=divceil(11000000u,p)+2u;/* marker avoids repeat if exactly 64ms */X->samples=9;}
 observe_failures();
 if(cooling()){release_hold();}
 else if(X->retry_pending&&!EN&&!LIMIT&&!LOW&&!PAIR&&B(0x20000000u)==1u){
  X->retry_pending=0;PEND=1;DELAY=0;HOLD=0;
 }
 unsigned was=LIMIT,active=X->request;
 if(!EN&&!LIMIT){
  if(!quiet()||urgent()||admin()){X->request=0;X->heartbeat=0;}
  else if(active&&(LOAD!=X->attempt_load||TICK-X->attempt_tick>= (LOAD==9999u?8000u:5000u))){advance();if(!urgent()&&!admin()){PEND=0;DELAY=IDLE_DELAY;HOLD=0;}}
  else if(!active&&can_request()&&due(X->lp,X->due)){
   if(X->slots==3){X->started=X->lp;}X->request=1;X->attempt_tick=TICK;X->attempt_load=LOAD;DELAY=0;PEND=1;
  }
 }
 CALL(0xc6f0);
 observe_failures();
 if(was&&!LIMIT&&!EN){
  unsigned heart=X->heartbeat;X->heartbeat=0;
  if(heart&&X->request)advance();
  else if(X->request||X->slots<3){X->due=X->lp+X->gap;X->request=0;}
  /* Keep native events and admin retry policy; drop development idle hold only. */
  if(!MOTION&&!urgent()&&!Q&&!REPLY){PEND=0;DELAY=IDLE_DELAY;HOLD=0;}
 }
 /* Failed acquisition must not continuously restart warmup or keep the CPU awake.
    Do not clear urgent event flags or native motor state. Finish original TX cleanup first. */
 if(cooling()&&!EN&&!LIMIT){if(X->request)advance();release_hold();}
 /* Real in-flight transmissions and pending administration retain native priority. */
 if(EN||LIMIT||(quiet()&&(admin()||(!cooling()&&X->request))))keep(64);
}
