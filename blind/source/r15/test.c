#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "r15.h"
#include "native_verify.h"
static unsigned calls,last,pass;
#define CHECK(e) do {assert(e);pass++;} while(0)
static r15_result act(uint8_t op,void *ctx){calls++;last=op;if(op==0x75)return (r15_result){0x87,0x6e,3};return (r15_result){0x86,op,ctx?R15_FAILED:R15_OK};}
static r15_request req(uint8_t op,uint32_t id,uint32_t counter,uint32_t tick){return (r15_request){id,counter,tick,15999,op,1,1,1};}
static void send(r15_state*s,uint8_t op,uint32_t id,uint32_t counter,uint32_t tick,void *ctx){r15_request r=req(op,id,counter,tick);r15_dispatch(s,&r,act,ctx);}
static unsigned take(r15_state*s,uint32_t tick,unsigned eligible){uint8_t b[28];return r15_take(s,b,0x11111101,1,tick,15999,20000,1,eligible);}
static void word(r15_config*c,unsigned a,uint32_t x){for(unsigned j=0;j<4;j++)c->bytes[a+j]=x>>(8*j);}
static void vectors(void){r15_reply q={0x33333301,0x010203,0,15999,0x86,0x7b,1,1};uint8_t b[28];FILE*f=fopen("build/c_vectors.txt","w");assert(f);for(unsigned i=0;i<12;i++){q.type=i<10?0x86:0x87;q.a=i<9?0x7b:i==9?0x5d:i==10?0x6e:0x77;q.b=i<9?i:i==9?0:3;CHECK(r15_encode(b,0x11111101,0x12345678+i,&q)==28);for(unsigned j=0;j<28;j++)fprintf(f,"%02x",b[j]);fputc('\n',f);}fclose(f);}
int main(void){r15_state s={0};r15_init(&s);uint32_t a=0x33333301,b=0x22222201;
 send(&s,0x75,a,1,10,0);CHECK(calls==1&&s.reply.type==0x87);CHECK(!take(&s,30,1));CHECK(!take(&s,31,0));CHECK(take(&s,31,1)==28);CHECK(!take(&s,32,1));
 send(&s,0x7b,a,2,100,0);CHECK(s.prep.op==0x7b&&s.reply.b==1);CHECK(take(&s,121,1)==28);send(&s,0x7d,a,3,122,0);CHECK(calls==2&&last==0x7b&&s.reply.b==0&&s.reply.a==0x7b&&!s.prep.op);CHECK(take(&s,143,1)==28);
 send(&s,0x7c,a,4,200,0);CHECK(take(&s,221,1)==28);send(&s,0x7d,b,5,222,0);CHECK(calls==2&&s.reply.b==6&&!s.prep.op);CHECK(take(&s,243,1)==28);
 send(&s,0x7c,a,6,300,0);r15_invalidate(&s);CHECK(!s.prep.op&&!s.reply.pending);send(&s,0x7d,a,7,322,0);CHECK(calls==2&&s.reply.b==6);CHECK(take(&s,343,1)==28);
 send(&s,0x7c,a,8,400,0);CHECK(take(&s,421,1)==28);r15_observe(&s,422,15999,0);send(&s,0x7d,a,9,423,0);CHECK(calls==2&&s.reply.b==6);CHECK(take(&s,444,1)==28);
 send(&s,0x7b,a,10,500,0);CHECK(take(&s,521,1)==28);send(&s,0x7d,a,11,5500,0);CHECK(calls==2&&s.reply.b==6);CHECK(take(&s,5521,1)==28);
 send(&s,0x7b,a,12,6000,0);CHECK(take(&s,6021,1)==28);send(&s,0x7e,a,13,6022,0);CHECK(s.reply.b==8&&!s.prep.op);CHECK(take(&s,6043,1)==28);
 send(&s,0x7c,a,0xffffff,7000,0);CHECK(!s.prep.op&&s.reply.b==4);CHECK(take(&s,7021,1)==28);
 r15_request r=req(0x76,a,14,8000);r.guard_qualified=0;r15_dispatch(&s,&r,act,0);CHECK(calls==2&&!s.reply.pending);r.guard_qualified=1;r.exact_fresh=0;r15_dispatch(&s,&r,act,0);CHECK(calls==2&&!s.reply.pending);r.exact_fresh=1;r.safe=0;r15_dispatch(&s,&r,act,0);CHECK(calls==2&&s.reply.b==3);CHECK(take(&s,8021,1)==28);
 send(&s,0x78,a,15,8100,(void*)1);CHECK(calls==3&&s.reply.b==5);send(&s,0x79,b,16,8101,0);CHECK(calls==3&&s.reply.a==0x78);CHECK(take(&s,8121,1)==28);
 send(&s,0x7c,a,17,8200,0);send(&s,0x7d,a,18,8201,0);CHECK(calls==3&&s.reply.b==6&&!s.prep.op);CHECK(take(&s,8222,1)==28);
 send(&s,0x7b,a,19,8300,0);r15_observe(&s,8301,9999,1);CHECK(!s.prep.op&&!s.reply.pending);
 send(&s,0x7b,a,20,0xfffffff0u,0);CHECK(take(&s,5,1)==28);send(&s,0x7d,a,21,6,0);CHECK(calls==4&&last==0x7b);CHECK(take(&s,27,1)==28);
 CHECK(!r15_pair_notice(&s,a,22,100,15999,0));CHECK(r15_pair_notice(&s,a,22,100,15999,1));CHECK(s.reply.a==0x5d&&s.reply.counter==22);CHECK(take(&s,121,1)==28);CHECK(r15_f5_allowed(a,a,2,1)&&!r15_f5_allowed(a,a,2,0)&&!r15_f5_allowed(a,a,1,1)&&r15_f5_allowed(a,b,2,0));
 r15_config c={{0}},d,f;uint8_t flags;word(&c,20,0x20210712);word(&c,8,1000);word(&c,12,500);c.bytes[7]=0x83;CHECK(r15_config_flags(&c,&c,&flags)&&flags==0x6e);c.bytes[0]=1;c.bytes[7]=1;CHECK(r15_config_flags(&c,&c,&flags)&&flags==0x4b);f=c;f.bytes[2]++;CHECK(!r15_config_flags(&c,&f,&flags)&&flags==0);d=c;d.bytes[0]=0;CHECK(r15_verify_config(0x79,&c,&d,&d,900,900,0,0));
 d=c;d.bytes[7]|=4;word(&d,16,800);CHECK(r15_verify_config(0x78,&c,&d,&d,800,800,0,0));CHECK(!r15_verify_config(0x78,&c,&d,&d,801,801,0,0));
 d=c;d.bytes[7]=0x83;word(&d,12,950);word(&d,8,1100);CHECK(r15_verify_config(0x76,&c,&d,&d,950,950,0,0));f=d;f.bytes[8]++;CHECK(!r15_verify_config(0x76,&c,&d,&f,950,950,0,0));
 d=c;d.bytes[7]=0;word(&d,8,0xc0000000);word(&d,12,0x40000000);word(&d,16,0x80000000);CHECK(r15_verify_config(0x7b,&c,&d,&d,900,0x80000000,0x80000000,0));CHECK(!r15_verify_config(0x7b,&c,&d,&d,900,0x80000000,0,0));d.bytes[0]=0;d.bytes[2]=50;d.bytes[3]=30;d.bytes[4]=10;d.bytes[5]=220;d.bytes[6]=5;CHECK(r15_verify_config(0x7c,&c,&d,&d,900,0x80000000,0x80000000,1));CHECK(!r15_verify_config(0x7c,&c,&d,&d,900,0x80000000,0x80000000,0));
 uint32_t t[41]={0},p[41]={0};t[40]=1;t[0]=a;t[1]=123-100;memcpy(p,t,sizeof(t));CHECK(r15_pair_verified(t,p,a,123));p[0]++;CHECK(!r15_pair_verified(t,p,a,123));
 vectors();printf("PASS: %u host assertions, including 12 frame encodes\n",pass);printf("State: %zu bytes; preparation %zu, response %zu\n",sizeof(s),sizeof(s.prep),sizeof(s.reply));return 0;}
