#include <stdint.h>
static void put32(uint8_t *p,uint32_t x){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(x>>(8*i));}
/* Existing R2 contract only: reason=0 STATUS, otherwise EVENT reason 1..8. */
unsigned make_packet(uint8_t *out,uint32_t src,uint32_t seq,const uint8_t *payload,unsigned reason){
 if(reason>8)return 0;
 unsigned n=8+(reason!=0),end=17+n;
 out[0]=0x4b;out[1]=0x42;out[2]=2;out[3]=reason?0x85:0x80;out[4]=(uint8_t)n;put32(out+5,src);put32(out+9,0xffffffff);put32(out+13,seq);
 if(reason)out[17]=(uint8_t)reason;
 for(unsigned i=0;i<8;i++)out[17+(reason!=0)+i]=payload[i];
 uint32_t crc=0xffff;for(unsigned i=0;i<end;i++){crc^=(uint32_t)out[i]<<8;for(unsigned j=0;j<8;j++)crc=((crc<<1)^((crc&0x8000)?0x1021:0))&0xffff;}
 out[end]=(uint8_t)crc;out[end+1]=(uint8_t)(crc>>8);return end+2;
}
