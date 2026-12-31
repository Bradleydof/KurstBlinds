#include "native_verify.h"
static uint32_t rd(const uint8_t*p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static unsigned eq(const uint8_t*a,const uint8_t*b,unsigned n){for(unsigned i=0;i<n;i++)if(a[i]!=b[i])return 0;return 1;}
static unsigned span(uint32_t hi,uint32_t lo){return hi>=lo&&hi-lo>=150u&&hi-lo<=0x7fffffffu;}
unsigned r15_config_flags(const r15_config *ram,const r15_config *flash,uint8_t *flags){
 const uint8_t *r=ram->bytes;*flags=0;
 if(!eq(r,flash->bytes,24)||rd(r+20)!=0x20210712u||r[0]>1)return 0;
 unsigned f=r[7],valid=(f&0x83)==0x83,sep=span(rd(r+8),rd(r+12));
 *flags=2u|r[0];
 if((f&0x83)==0x80||(f&0x83)==0x81||(f&0x83)==0x82||((f&3)==3&&(!valid||!sep)))return 1;
 unsigned ep=f&3;if(r[0])ep=((ep&1)<<1)|((ep&2)>>1);
 *flags|=0x40|(ep<<2)|((f&4)<<2)|(valid&&sep?0x20:0);return 1;
}
unsigned r15_verify_config(uint8_t op,const r15_config *before,const r15_config *after,const r15_config *flash,uint32_t actual_before,uint32_t actual_after,uint32_t persisted_position,unsigned table_erased){
 const uint8_t *a=after->bytes,*b=before->bytes;
 if(!eq(a,flash->bytes,24)||rd(a+20)!=0x20210712u||a[0]>1)return 0;
 if(op==0x7b||op==0x7c){
  if(a[7]||rd(a+8)!=0xc0000000u||rd(a+12)!=0x40000000u||rd(a+16)!=0x80000000u||actual_after!=0x80000000u||persisted_position!=0x80000000u)return 0;
  if(op==0x7c)return table_erased&&a[0]==0&&a[2]==50&&a[3]==30&&a[4]==10&&a[5]==220&&a[6]==5&&a[1]==b[1];
  return eq(a,b,7);
 }
 if(op==0x79||op==0x7a)return a[0]==op-0x79u&&eq(a+1,b+1,19)&&actual_after==actual_before;
 if(!eq(a,b,7))return 0;
 if(op==0x78)return a[7]==(b[7]|4u)&&rd(a+16)==actual_before&&eq(a+8,b+8,8)&&actual_after==actual_before;
 if(op==0x76||op==0x77){
  unsigned raw=(op-0x76u)^a[0];uint32_t hi=rd(b+8),lo=rd(b+12);unsigned f=b[7]|(1u<<raw);
  /* Mirror native signed subtraction's 32-bit wrap, reject boundary position before invoking native in adapter. */
  if(!raw){hi=actual_before;if((int32_t)(hi-lo)<150)lo=hi-150u;}else{lo=actual_before;if((int32_t)(hi-lo)<150)hi=lo+150u;}
  if((f&3)==3)f|=0x80;
  return a[7]==f&&rd(a+8)==hi&&rd(a+12)==lo&&rd(a+16)==rd(b+16)&&span(hi,lo)&&actual_after==actual_before;
 }
 return 0;
}
unsigned r15_pair_verified(const uint32_t *ram,const uint32_t *flash,uint32_t id,uint32_t counter){
 if(!id||id==0xffffffffu||counter>0xffffffu)return 0;
 for(unsigned i=0;i<41;i++)if(ram[i]!=flash[i])return 0;
 unsigned n=ram[40]&255u;if(!n||n>20)return 0;
 unsigned expected=counter>=100u&&counter<=0xff0000u?counter-100u:0;
 return ram[(n-1)*2]==id&&ram[(n-1)*2+1]==expected;
}
