.intel_syntax noprefix
.text
.macro BTW_WEAR_BEGIN name
.globl \name
#ifdef _WIN32
.def \name; .scl 2; .type 32; .endef
.seh_proc \name
#endif
\name:
    sub rsp, 0xe8
#ifdef _WIN32
    .seh_stackalloc 0xe8
    .seh_endprologue
#endif
    mov [rsp+0x20], rcx
    mov [rsp+0x28], rdx
    mov [rsp+0x30], r8
    mov [rsp+0x38], r9
    mov [rsp+0x40], r10
    mov [rsp+0x48], r11
    movdqu [rsp+0x50], xmm0
    movdqu [rsp+0x60], xmm1
    movdqu [rsp+0x70], xmm2
    movdqu [rsp+0x80], xmm3
    movdqu [rsp+0x90], xmm4
    movdqu [rsp+0xa0], xmm5
.endm

.macro BTW_WEAR_RESTORE
    movdqu xmm0, [rsp+0x50]
    movdqu xmm1, [rsp+0x60]
    movdqu xmm2, [rsp+0x70]
    movdqu xmm3, [rsp+0x80]
    movdqu xmm4, [rsp+0x90]
    movdqu xmm5, [rsp+0xa0]
    mov rcx, [rsp+0x20]
    mov rdx, [rsp+0x28]
    mov r8, [rsp+0x30]
    mov r9, [rsp+0x38]
    mov r10, [rsp+0x40]
    mov r11, [rsp+0x48]
    add rsp, 0xe8
.endm

.macro BTW_WEAR_END
    ret
#ifdef _WIN32
.seh_endproc
#endif
.endm

BTW_WEAR_BEGIN BTWBoss_ArmorThunk84
    mov rcx, rdi
    lea rdx, [rsp+0x148]
    mov r8d, [rsp+0x160]
    mov r9d, ebx
    call BTWBoss_ArmorWear191
    BTW_WEAR_RESTORE
    /* Original Npc::onHit min/subtract, with only the wear amount changed.
       EBX still holds the true item health; no fake armor/damage multiplier. */
    cmp ebx, eax
    cmovl eax, ebx
    sub ebx, eax
BTW_WEAR_END

BTW_WEAR_BEGIN BTWCombat_WeaponWearThunk191
    mov rcx, rdi
    cvttss2si edx, xmm6
    mov r8d, esi
    call BTWCombat_ItemWear191
    BTW_WEAR_RESTORE
    cmp esi, eax
    cmovl eax, esi
    sub esi, eax
BTW_WEAR_END

BTW_WEAR_BEGIN BTWCombat_ShieldWearThunk191
    lea rcx, [rbp+0xa8]
    cvttss2si edx, xmm6
    mov r8d, ebx
    call BTWCombat_ItemWear191
    BTW_WEAR_RESTORE
    mov ecx, eax
    mov eax, ebx
    mov edx, eax
    cmp ecx, eax
    cmovl edx, ecx
    sub ebx, edx
BTW_WEAR_END

#ifndef _WIN32
.section .note.GNU-stack,"",@progbits
#endif
