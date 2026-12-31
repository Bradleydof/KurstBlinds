#ifndef PHASE1_LOGIC_H
#define PHASE1_LOGIC_H
#include <stdint.h>
/* Open T1 v02. A trip EVENT cannot overwrite the receiver's active fault. */
static inline unsigned active_code(unsigned evaluated,unsigned supply){return supply==1?0x101u:evaluated&&supply==0?0u:0xffffu;}
static inline void fault_payload(uint8_t *p,unsigned code){p[3]=(p[3]&~16u)|((code!=0&&code!=0xffffu)?16u:0);p[6]=code;p[7]=code>>8;}
static inline unsigned waveform_level(const volatile uint8_t *f,unsigned n,unsigned i){if(i<32)return !(i&1u);if(i<40)return i<38;unsigned end=40+16*n;if(i<end){i-=40;return ((f[i>>4]>>(7-((i>>1)&7)))&1u)==(i&1u);}return i==end;}
static inline unsigned waveform_slots(unsigned n){return 82+16*n;}
/* The full waveform fits in 17 words. Shared by RF ISR preparation and SRAM proof. */
static inline void pack_waveform(const volatile uint8_t *f,unsigned n,volatile uint32_t *out){unsigned slots=waveform_slots(n);for(unsigned j=0;j<17;j++){uint32_t bits=0;for(unsigned k=0;k<32&&j*32+k<slots;k++)bits|=waveform_level(f,n,j*32+k)<<k;out[j]=bits;}}
static inline unsigned packed_level(const volatile uint32_t *p,unsigned i){return (p[i>>5]>>(i&31u))&1u;}
/* One atomic PD00 set/clear word, leaving PD01 and other GPIO unchanged. */
static inline uint32_t dma_word(const volatile uint8_t *f,unsigned n,unsigned i){return waveform_level(f,n,i)?0x10000u:1u;}
/* Latest motion edge wins; fault state and trip history have independent slots. */
static inline unsigned choose_reason(unsigned fault_pending,unsigned trip,unsigned motion_reason){return fault_pending||trip?4u:motion_reason;}
#endif
