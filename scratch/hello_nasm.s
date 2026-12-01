section .data
    message db "Hello, world!", 0xA ; The string to print, 0xA is the newline character
    msg_len equ $ - message         ; Calculates the length of the message

section .text
    global _start                   ; Declares _start as the entry point

_start:
    ; Use sys_write (syscall number 4)
    mov eax, 4      ; Syscall number for sys_write
    mov ebx, 1      ; File descriptor 1: standard output (stdout)
    mov ecx, message; Address of the string to write
    mov edx, msg_len; Number of bytes to write
    int 0x80        ; Invoke the kernel to perform the syscall

    ; Exit the program (syscall number 1)
    mov eax, 1      ; Syscall number for sys_exit
    xor ebx, ebx    ; Exit code 0 (success)
    int 0x80        ; Invoke the kernel to exit

