#ifndef R15_NATIVE_VERIFY_H
#define R15_NATIVE_VERIFY_H
#include "r15.h"
typedef struct {uint8_t bytes[24];} r15_config;
unsigned r15_config_flags(const r15_config *ram,const r15_config *flash,uint8_t *flags);
unsigned r15_verify_config(uint8_t op,const r15_config *before,const r15_config *after,const r15_config *flash,uint32_t actual_before,uint32_t actual_after,uint32_t persisted_position,unsigned table_erased);
unsigned r15_pair_verified(const uint32_t *ram,const uint32_t *flash,uint32_t id,uint32_t counter);
#endif
