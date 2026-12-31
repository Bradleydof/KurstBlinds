#ifndef R15_H
#define R15_H
#include <stdint.h>
enum { R15_OK=0,R15_PREPARED=1,R15_BUSY=2,R15_UNSAFE=3,R15_INVALID=4,R15_FAILED=5,R15_EXPIRED=6,R15_UNSUPPORTED=7,R15_CANCELLED=8 };
/* Adapter must call invalidate on every intervening accepted native command,
   and observe on every foreground pass, including BEFORE native motor work.
   Exact/fresh is asserted only after native checks AND same-boot watermarks. */
typedef struct {uint32_t owner,counter,tick,load; uint8_t op,exact_fresh,safe,guard_qualified;} r15_request;
typedef struct {uint32_t owner,counter,tick,load; uint8_t op;} r15_preparation;
typedef struct {uint32_t owner,counter,tick,load; uint8_t type,a,b,pending;} r15_reply;
typedef struct {r15_preparation prep; r15_reply reply;} r15_state;
typedef struct {uint8_t type,a,b;} r15_result;
/* All callbacks execute synchronously in qualified foreground context. */
typedef r15_result (*r15_action)(uint8_t op,void *ctx);
void r15_init(r15_state *s);
void r15_invalidate(r15_state *s);
void r15_observe(r15_state *s,uint32_t tick,uint32_t load,unsigned safe);
void r15_dispatch(r15_state *s,const r15_request *r,r15_action act,void *ctx);
unsigned r15_pair_notice(r15_state *s,uint32_t id,uint32_t counter,uint32_t tick,uint32_t load,unsigned persisted);
unsigned r15_take(r15_state *s,uint8_t *out,uint32_t blind,uint32_t seq,uint32_t tick,uint32_t load,uint32_t guard_us,unsigned guard_qualified,unsigned eligible);
unsigned r15_encode(uint8_t *out,uint32_t blind,uint32_t seq,const r15_reply *q);
unsigned r15_f5_allowed(uint32_t owner,uint32_t selected,unsigned count,unsigned guard_qualified);
#endif
