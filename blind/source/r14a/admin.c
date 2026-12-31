#include <stdint.h>
#ifdef HOST_TEST
extern uint32_t *word(unsigned); extern uint16_t *half(unsigned); extern uint8_t *byte(unsigned);
extern void stock_action(void),stock_init(void),move(unsigned,unsigned),remove_slot(unsigned);
extern unsigned stock_packet(uint8_t*,uint32_t,uint32_t,uint8_t*,unsigned);
#define W(a) (*word(a))
#define H(a) (*half(a))
#define B(a) (*byte(a))
#else
#define W(a) (*(volatile uint32_t*)(a))
#define H(a) (*(volatile uint16_t*)(a))
#define B(a) (*(volatile uint8_t*)(a))
#define stock_action ((void(*)(void))0x468du)
#define stock_init ((void(*)(void))0xbc01u)
#define move ((void(*)(unsigned,unsigned))0x6e8du)
#define remove_slot ((void(*)(unsigned))0x6801u)
#define stock_packet ((unsigned(*)(uint8_t*,uint32_t,uint32_t,uint8_t*,unsigned))0xb801u)
#endif
#define S 0x20001000u
#define A 0x200011d4u
#define EVENT H(0x200000eeu)
#define PAIR H(0x200000f0u)
#define COUNT B(0x200005e0u)
#define ID(i) W(0x20000540u+8u*(i))
#define REF(i) W(0x20000544u+8u*(i))
#define SENDER W(0x200000acu)
#define COUNTER W(0x200000a8u)
#define SLOT B(0x200000b1u)
#define TICK W(0x2000074cu)
#define LOAD W(0xe000e014u)
#define MOTION ((B(0x200000c8u)>>1)&3u)
#define ENABLE B(S+48u)
#define LIMIT W(S+40u)
#define Q W(A+0u) /* report pending, one-shot */
#define SELECTED W(A+4u) /* selected remote ID */
#define OWNER W(A+8u)
#define TOKEN W(A+12u)
#define STAMP W(A+16u)
#define INDEX W(A+20u)
#define TOTAL W(A+24u)
#define REPORT_ID W(A+28u)
#define REPORT_META W(A+32u) /* count high byte, index low byte */
#define REPORT_SEQ W(A+36u)
#define SELECT_LOAD W(A+40u)
#define WM_ID(i) W(0x20001200u+8u*(i))
#define WM_SEQ(i) W(0x20001204u+8u*(i))
#define MAIN __attribute__((section(".command"),used))
#define AUX __attribute__((section(".aux"),used))
__attribute__((section(".extra"),noinline)) static void queue_report(unsigned slot,unsigned id,unsigned counter){
 REPORT_ID=id;REPORT_META=((unsigned)COUNT<<8)|slot;REPORT_SEQ=counter;STAMP=TICK;SELECT_LOAD=LOAD;Q=1;
 W(S+8)=0;W(S+12)=45000000u;B(S+47)=1;
}
__attribute__((section(".aux"),noinline)) static void commit(unsigned n,unsigned s,unsigned v){
 /* Destructive operation: explicitly select one ID, then commit with the
    immediate next counter, same exact sender, within 5000 factory ticks (nominal 3.125–5 s). */
 unsigned i=INDEX,id=SELECTED,valid=OWNER==s&&v==TOKEN+1u&&LOAD==SELECT_LOAD&&(LOAD==9999u||LOAD==15999u)&&(TICK-STAMP)<5000u&&n==TOTAL&&n>1u&&i<n&&ID(i)==id&&id&&id!=s;
 OWNER=0;
 if(!valid)return;
 remove_slot(i+1u);
 /* Factory routine returns void. Compare complete persisted record and RAM,
    confirm expected count and selected ID absent before reporting success. */
 unsigned ok=COUNT==n-1u;
 for(unsigned j=0;j<COUNT&&j<20u;j++)if(ID(j)==id)ok=0;
 for(unsigned j=0;j<41u;j++)if(W(0xf400u+4u*j)!=W(0x20000540u+4u*j))ok=0;
 /* Do not clear cached watermarks on removal. */
 queue_report(ok?0xffu:0xfeu,id,v);
}
/* Stock 71D8 gates manufacturing mode, state and accepted event before here.
   Intercept only new opcodes, after factory CRC/cipher/lookup/freshness. */
MAIN void command_hook(void){
 unsigned e=EVENT,c=e&255u;
 if(!((c>=0x61u&&c<=0x74u)||(c>=0x90u&&c<=0xf5u))){if(e)OWNER=0;stock_action();return;}
 if((e>>8)<0x10u||(e>>8)>0x30u){stock_action();return;}
 EVENT=0;
 if((e&0xff00u)!=0x1000u||PAIR||W(S)!=0x4b543237u||W(S+0x88u)!=11u)return;
 unsigned n=COUNT,k=SLOT,s=SENDER,v=COUNTER;
 if(!n||n>20u||!k||k>n||!s||s==0xffffffffu||v>0xffffffu)return;
 k--;
 if(ID(k)!=s||v<=REF(k))return;
 /* Same-boot extension replay watermark. Rebinding a compacted slot to its
    new ID invalidates its old watermark. Factory persistence remains native. */
 if(WM_ID(k)==s&&v<=WM_SEQ(k))return;
 WM_ID(k)=s;WM_SEQ(k)=v;
 if(c>=0x90u&&c<=0xf4u){
  OWNER=0;
  if((B(0x200005ebu)&0x83u)==0x83u&&B(0x20000023u)==0u)move(7,c-0x90u);
  return;
 }
 if(MOTION||ENABLE||LIMIT||Q||W(S+0x90u)||W(S+0x94u)||W(S+0x9cu)){OWNER=0;return;}
 if(c<=0x74u){
  unsigned i=c-0x61u,id=i<n?ID(i):0;
  OWNER=0;
  if(id&&id!=0xffffffffu){SELECTED=id;TOKEN=v;STAMP=TICK;INDEX=i;TOTAL=n;SELECT_LOAD=LOAD;OWNER=s;}
  queue_report(i,id,v);return;
 }
 if(B(0x20000023u)){OWNER=0;return;}
 commit(n,s,v);
}
__attribute__((section(".extra"),used)) void admin_init(void){stock_init();for(unsigned i=0;i<11;i++)W(A+4u*i)=0;for(unsigned i=0;i<40;i++)W(0x20001200u+4u*i)=0;}
AUX unsigned report_hook(uint8_t*out,uint32_t src,uint32_t seq,uint8_t*p,unsigned reason){
 unsigned len=stock_packet(out,src,seq,p,reason);
 if(Q&&(LOAD!=SELECT_LOAD||(TICK-STAMP)>=5000u)){Q=0;OWNER=0;}
 if(!Q||reason||MOTION||len!=27u)return len;
 Q=0;out[3]=0x82;out[4]=9;unsigned m=REPORT_META,id=REPORT_ID,v=REPORT_SEQ;
 out[17]=m;out[18]=m>>8;
 for(unsigned i=0;i<4;i++)out[19+i]=id>>(8*i);
 for(unsigned i=0;i<3;i++)out[23+i]=v>>(8*i);
 unsigned crc=0xffff;for(unsigned i=0;i<26;i++){crc^=(unsigned)out[i]<<8;for(unsigned j=0;j<8;j++)crc=((crc<<1)^((crc&0x8000u)?0x1021u:0))&0xffffu;}
 out[26]=crc;out[27]=crc>>8;return 28;
}
