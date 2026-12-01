.intel_syntax noprefix        

.globl main                   

increment:
        push    rbp
        mov     rbp, rsp
        mov     QWORD PTR [rbp-8], rdi
        mov     eax, 0
        pop     rbp
        ret
.LC0:
        .string "t=%p, t2=%p\n"
main:
        push    rbp
        mov     rbp, rsp
        sub     rsp, 32
        add     QWORD PTR [rbp-8], 8
        mov     DWORD PTR [rbp-20], 10
        lea     rdx, [rbp-20]
        mov     rax, QWORD PTR [rbp-16]
        mov     rcx, rdx
        mov     edx, OFFSET FLAT:increment
        mov     esi, 0
        mov     rdi, rax
        call    pthread_create
        mov     rdx, QWORD PTR [rbp-8]
        mov     rax, QWORD PTR [rbp-16]
        mov     rsi, rax
        mov     edi, OFFSET FLAT:.LC0
        mov     eax, 0
        call    printf
        mov     rax, QWORD PTR [rbp-16]
        mov     rax, QWORD PTR [rax]
        mov     esi, 0
        mov     rdi, rax
        call    pthread_join
        mov     eax, 0
        leave
        ret