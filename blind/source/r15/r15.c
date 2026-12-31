#include "r15.h"
static unsigned ticks5(uint32_t load){return load==9999?8000:load==15999?5000:0;}
static unsigned valid_id(uint32_t id){return id && id!=0xffffffffu;}
void r15_init(r15_state *s){s->prep.op=0;s->reply.pending=0;}
void r15_invalidate(r15_state *s){s->prep.op=0;if(s->reply.pending&&s->reply.type==0x86&&s->reply.b==R15_PREPARED)s->reply.pending=0;}
void r15_observe(r15_state *s,uint32_t tick,uint32_t load,unsigned safe){
 unsigned n=ticks5(load);
 if(s->prep.op&&(!safe||!n||load!=s->prep.load||tick-s->prep.tick>=n))r15_invalidate(s);
 if(s->reply.pending&&(!n||load!=s->reply.load||tick-s->reply.tick>=n))s->reply.pending=0;
}
static void put(r15_state*s,const r15_request*r,unsigned type,unsigned a,unsigned b){s->reply=(r15_reply){r->owner,r->counter,r->tick,r->load,type,a,b,1};}
void r15_dispatch(r15_state*s,const r15_request*r,r15_action act,void*ctx){
 if(!r->exact_fresh||!valid_id(r->owner)||r->counter>0xffffffu)return;
 r15_observe(s,r->tick,r->load,r->safe);
 unsigned op=r->op,match=s->prep.op&&s->prep.owner==r->owner&&s->prep.counter<0xffffffu&&r->counter==s->prep.counter+1u;
 unsigned prepared=s->prep.op;
 if(op==0x7d&&s->reply.pending&&s->reply.type==0x86&&s->reply.b==R15_PREPARED)match=0;
 /* Any accepted command, including a rejected competing admin request, clears the old authorization. */
 r15_invalidate(s);
 if(op<0x75||op>0x7e)return;
 if(!r->guard_qualified||!ticks5(r->load)||s->reply.pending)return;
 if(!r->safe){put(s,r,0x86,op,R15_UNSAFE);return;}
 if(op==0x7b||op==0x7c){
  if(r->counter==0xffffffu){put(s,r,0x86,op,R15_INVALID);return;}
  s->prep=(r15_preparation){r->owner,r->counter,r->tick,r->load,op};put(s,r,0x86,op,R15_PREPARED);return;
 }
 if(op==0x7e){put(s,r,0x86,op,match?R15_CANCELLED:R15_EXPIRED);return;}
 if(op==0x7d){if(!match){put(s,r,0x86,op,R15_EXPIRED);return;}op=prepared;}
 /* Reserve response capacity before entering any native persistence path. */
 put(s,r,0x86,op,R15_FAILED);
 if(!act)return;
 r15_result v=act(op,ctx);
 if(op==0x75&&v.type==0x87){s->reply.type=v.type;s->reply.a=v.a;s->reply.b=v.b;}
 else if(v.type==0x86&&v.a==op&&v.b<=R15_CANCELLED&&v.b!=R15_PREPARED)s->reply.b=v.b;
}
unsigned r15_pair_notice(r15_state*s,uint32_t id,uint32_t counter,uint32_t tick,uint32_t load,unsigned persisted){
 r15_invalidate(s);
 if(!persisted||s->reply.pending||!valid_id(id)||counter>0xffffffu||!ticks5(load))return 0;
 r15_request r={id,counter,tick,load,0x5d,1,1,1};put(s,&r,0x86,0x5d,R15_OK);return 1;
}
static void le(uint8_t*p,uint32_t v,unsigned n){while(n--){*p++=v;v>>=8;}}
unsigned r15_encode(uint8_t*out,uint32_t blind,uint32_t seq,const r15_reply*q){
 if((q->type!=0x86&&q->type!=0x87)||!valid_id(q->owner)||q->counter>0xffffffu)return 0;
 out[0]=0x4b;out[1]=0x42;out[2]=2;out[3]=q->type;out[4]=9;le(out+5,blind,4);le(out+9,0xffffffffu,4);le(out+13,seq,4);out[17]=q->a;out[18]=q->b;le(out+19,q->owner,4);le(out+23,q->counter,3);
 unsigned crc=0xffff;for(unsigned i=0;i<26;i++){crc^=(unsigned)out[i]<<8;for(unsigned j=0;j<8;j++)crc=((crc<<1)^((crc&0x8000)?0x1021:0))&0xffff;}le(out+26,crc,2);return 28;
}
unsigned r15_take(r15_state*s,uint8_t*out,uint32_t blind,uint32_t seq,uint32_t tick,uint32_t load,uint32_t guard_us,unsigned qualified,unsigned eligible){
 /* Adapter enforces urgent EVENT then pending 82 priority and rechecks safety.
    Whole tick after acceptance adds conservative quantization margin. */
 unsigned n=ticks5(load);if(!n||load!=s->reply.load){s->reply.pending=0;return 0;}
 uint32_t elapsed=tick-s->reply.tick;
 if(elapsed>=n){s->reply.pending=0;r15_invalidate(s);return 0;}
 if(!s->reply.pending||!eligible||!qualified||!guard_us||guard_us>=5000000u)return 0;
 unsigned us=load==9999?625:1000;
 /* Avoid multiply overflow for indefinitely deferred pairing notice. */
 if(elapsed<=1 || (elapsed-1<8000u&&(elapsed-1)*us<guard_us))return 0;
 if(s->reply.type==0x86&&s->reply.b==R15_PREPARED&&!s->prep.op){s->reply.pending=0;return 0;}
 unsigned len=r15_encode(out,blind,seq,&s->reply);if(len)s->reply.pending=0;return len;
}
unsigned r15_f5_allowed(uint32_t owner,uint32_t selected,unsigned count,unsigned qualified){return valid_id(owner)&&valid_id(selected)&&count>1&&count<=20&&(owner!=selected||qualified);}
