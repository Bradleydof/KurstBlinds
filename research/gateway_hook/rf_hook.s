.syntax unified
.cpu arm7tdmi
.thumb
.section .text,"ax"
.global hook
.thumb_func
hook:
    push {r4,r5,r6,r7,lr}
    sub sp,#132
    movs r4,r0
    bl original_parse
    movs r5,r0
    cmp r5,#0
    beq done
    ldr r1,=0xddc09
    bl json_get
    cmp r0,#0
    beq done
    movs r6,#0
    mov r7,sp
    ldr r0,=fmt_begin
    bl uart_printf
next_chunk:
    movs r1,#0
copy:
    ldrb r2,[r4,r6]
    cmp r2,#0
    beq emit_last
    strb r2,[r7,r1]
    adds r1,#1
    adds r6,#1
    cmp r1,#120
    bne copy
    movs r2,#0
    strb r2,[r7,r1]
    movs r1,r6
    subs r1,#120
    movs r2,r7
    ldr r0,=fmt_chunk
    bl uart_printf
    b next_chunk
emit_last:
    cmp r1,#0
    beq end_log
    strb r2,[r7,r1]
    subs r1,r6,r1
    movs r2,r7
    ldr r0,=fmt_chunk
    bl uart_printf
end_log:
    movs r1,r6
    ldr r0,=fmt_end
    bl uart_printf
done:
    movs r0,r5
    add sp,#132
    pop {r4,r5,r6,r7,pc}
.align 2
fmt_begin: .asciz "\r\nRFJSON BEGIN\r\n"
fmt_chunk: .asciz "RFJSON %u:%s\r\n"
fmt_end: .asciz "RFJSON END %u\r\n"
.align 2
.ltorg
