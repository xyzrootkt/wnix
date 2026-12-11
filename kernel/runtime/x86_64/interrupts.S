.section .text
.code64

.extern wnix_interrupt_dispatch

.macro WNIX_ISR_NO_ERROR vector
.global wnix_isr_\vector
.type wnix_isr_\vector, @function
wnix_isr_\vector:
    pushq $0
    pushq $\vector
    jmp wnix_interrupt_common
.endm

.macro WNIX_ISR_ERROR vector
.global wnix_isr_\vector
.type wnix_isr_\vector, @function
wnix_isr_\vector:
    pushq $\vector
    jmp wnix_interrupt_common
.endm

WNIX_ISR_NO_ERROR 0
WNIX_ISR_NO_ERROR 1
WNIX_ISR_NO_ERROR 2
WNIX_ISR_NO_ERROR 3
WNIX_ISR_NO_ERROR 4
WNIX_ISR_NO_ERROR 5
WNIX_ISR_NO_ERROR 6
WNIX_ISR_NO_ERROR 7
WNIX_ISR_ERROR 8
WNIX_ISR_NO_ERROR 9
WNIX_ISR_ERROR 10
WNIX_ISR_ERROR 11
WNIX_ISR_ERROR 12
WNIX_ISR_ERROR 13
WNIX_ISR_ERROR 14
WNIX_ISR_NO_ERROR 15
WNIX_ISR_NO_ERROR 16
WNIX_ISR_ERROR 17
WNIX_ISR_NO_ERROR 18
WNIX_ISR_NO_ERROR 19
WNIX_ISR_NO_ERROR 20
WNIX_ISR_ERROR 21
WNIX_ISR_NO_ERROR 22
WNIX_ISR_NO_ERROR 23
WNIX_ISR_NO_ERROR 24
WNIX_ISR_NO_ERROR 25
WNIX_ISR_NO_ERROR 26
WNIX_ISR_NO_ERROR 27
WNIX_ISR_NO_ERROR 28
WNIX_ISR_ERROR 29
WNIX_ISR_ERROR 30
WNIX_ISR_NO_ERROR 31
WNIX_ISR_NO_ERROR 32
WNIX_ISR_NO_ERROR 33
WNIX_ISR_NO_ERROR 34
WNIX_ISR_NO_ERROR 35
WNIX_ISR_NO_ERROR 36
WNIX_ISR_NO_ERROR 37
WNIX_ISR_NO_ERROR 38
WNIX_ISR_NO_ERROR 39
WNIX_ISR_NO_ERROR 40
WNIX_ISR_NO_ERROR 41
WNIX_ISR_NO_ERROR 42
WNIX_ISR_NO_ERROR 43
WNIX_ISR_NO_ERROR 44
WNIX_ISR_NO_ERROR 45
WNIX_ISR_NO_ERROR 46
WNIX_ISR_NO_ERROR 47

.global wnix_interrupt_common
.type wnix_interrupt_common, @function
wnix_interrupt_common:
    cld
    pushq %rax
    pushq %rbx
    pushq %rcx
    pushq %rdx
    pushq %rbp
    pushq %rsi
    pushq %rdi
    pushq %r8
    pushq %r9
    pushq %r10
    pushq %r11
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15
    movq %rsp, %rbx
    andq $-16, %rsp
    subq $512, %rsp
    fxsave64 (%rsp)
    movq %rbx, %rdi
    call wnix_interrupt_dispatch
    fxrstor64 (%rsp)
    movq %rbx, %rsp
    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %r11
    popq %r10
    popq %r9
    popq %r8
    popq %rdi
    popq %rsi
    popq %rbp
    popq %rdx
    popq %rcx
    popq %rbx
    popq %rax
    addq $16, %rsp
    iretq

.size wnix_interrupt_common, .-wnix_interrupt_common

.section .rodata
.align 8
.global wnix_isr_stub_table
.type wnix_isr_stub_table, @object
wnix_isr_stub_table:
.quad wnix_isr_0
.quad wnix_isr_1
.quad wnix_isr_2
.quad wnix_isr_3
.quad wnix_isr_4
.quad wnix_isr_5
.quad wnix_isr_6
.quad wnix_isr_7
.quad wnix_isr_8
.quad wnix_isr_9
.quad wnix_isr_10
.quad wnix_isr_11
.quad wnix_isr_12
.quad wnix_isr_13
.quad wnix_isr_14
.quad wnix_isr_15
.quad wnix_isr_16
.quad wnix_isr_17
.quad wnix_isr_18
.quad wnix_isr_19
.quad wnix_isr_20
.quad wnix_isr_21
.quad wnix_isr_22
.quad wnix_isr_23
.quad wnix_isr_24
.quad wnix_isr_25
.quad wnix_isr_26
.quad wnix_isr_27
.quad wnix_isr_28
.quad wnix_isr_29
.quad wnix_isr_30
.quad wnix_isr_31
.quad wnix_isr_32
.quad wnix_isr_33
.quad wnix_isr_34
.quad wnix_isr_35
.quad wnix_isr_36
.quad wnix_isr_37
.quad wnix_isr_38
.quad wnix_isr_39
.quad wnix_isr_40
.quad wnix_isr_41
.quad wnix_isr_42
.quad wnix_isr_43
.quad wnix_isr_44
.quad wnix_isr_45
.quad wnix_isr_46
.quad wnix_isr_47
.size wnix_isr_stub_table, .-wnix_isr_stub_table

.section .note.GNU-stack,"",@progbits
