.syntax unified
.thumb
.text
.global dma_residue17
.type dma_residue17,%function
.thumb_func
/* Private ABI: r0=CONFA0 address, r3=nonzero CONFA0. Return r3=0 only
 * for count-only residue in the transmitted slot range, with CONFB0, SRC0,
 * DST0 all zero. Preserve r0/r1/r2/r4-r7. Caller holds PRIMASK. */
dma_residue17:
 push {r1}
 movs r1,#132
 lsls r1,r1,#2
 adds r1,#1
 cmp r3,r1
 bhi 1f
 ldr r3,[r0,#4]
 ldr r1,[r0,#8]
 orrs r3,r1
 ldr r1,[r0,#12]
 orrs r3,r1
 b 2f
1: movs r3,#1
2: pop {r1}
 bx lr
.size dma_residue17,.-dma_residue17
/* Private ABI: set r3 only. TIM2 ARR for 1600 clocks at 16 MHz. */
.global timer_arr17
.type timer_arr17,%function
.thumb_func
timer_arr17:
 movs r3,#100
 lsls r3,r3,#4
 subs r3,#1
 bx lr
.size timer_arr17,.-timer_arr17
