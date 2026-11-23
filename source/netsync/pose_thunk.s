.text
.globl BTWNetSync_MatrixThunk
.p2align 4
BTWNetSync_MatrixThunk:
    movq (%rsp), %rax
    cmpq gPoseReturnAddress(%rip), %rax
    jne 1f
    movq %rdi, %r8
    movq %r14, %r9
    jmp BTWNetSync_MatrixHook
1:
    jmp *gPoseNativeMatrix(%rip)
