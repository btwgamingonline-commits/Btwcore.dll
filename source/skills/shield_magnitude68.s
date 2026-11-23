.text
.globl BTWCombat_ShieldMagnitudeThunk68
.p2align 4
.seh_proc BTWCombat_ShieldMagnitudeThunk68
BTWCombat_ShieldMagnitudeThunk68:
    subq $0xc8, %rsp
    .seh_stackalloc 0xc8
    .seh_endprologue
    movq %rax, 0x20(%rsp)
    movq %rcx, 0x28(%rsp)
    movq %rdx, 0x30(%rsp)
    movq %r8, 0x38(%rsp)
    movq %r9, 0x40(%rsp)
    movq %r10, 0x48(%rsp)
    movq %r11, 0x50(%rsp)
    movdqu %xmm0, 0x60(%rsp)
    movdqu %xmm1, 0x70(%rsp)
    movdqu %xmm2, 0x80(%rsp)
    movdqu %xmm3, 0x90(%rsp)
    movdqu %xmm4, 0xa0(%rsp)
    movdqu %xmm5, 0xb0(%rsp)
    movq %r15, %rcx
    movq %r13, %rdx
    movq %rbx, %r8
    movaps %xmm6, %xmm3
    call BTWCombat_FilterMagicMagnitude68
    movss %xmm0, %xmm6
    movdqu 0x60(%rsp), %xmm0
    movdqu 0x70(%rsp), %xmm1
    movdqu 0x80(%rsp), %xmm2
    movdqu 0x90(%rsp), %xmm3
    movdqu 0xa0(%rsp), %xmm4
    movdqu 0xb0(%rsp), %xmm5
    movq 0x20(%rsp), %rax
    movq 0x28(%rsp), %rcx
    movq 0x30(%rsp), %rdx
    movq 0x38(%rsp), %r8
    movq 0x40(%rsp), %r9
    movq 0x48(%rsp), %r10
    movq 0x50(%rsp), %r11
    addq $0xc8, %rsp
    movq (%r15), %rcx
    testq %rcx, %rcx
    ret
.seh_endproc
