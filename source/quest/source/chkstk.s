.intel_syntax noprefix
.text
.globl __chkstk
.def __chkstk; .scl 2; .type 32; .endef
__chkstk:
    push rcx
    push rax
    lea rcx, [rsp + 24]
    cmp rax, 4096
    jb .Ltail
.Lpages:
    sub rcx, 4096
    test byte ptr [rcx], 0
    sub rax, 4096
    cmp rax, 4096
    jae .Lpages
.Ltail:
    sub rcx, rax
    test byte ptr [rcx], 0
    pop rax
    pop rcx
    ret
