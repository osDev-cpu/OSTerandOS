[org 0x7c00]
KERNEL_OFFSET equ 0x1000

mov [BOOT_DRIVE], dl
mov bp, 0x9000
mov sp, bp

call load_kernel
call switch_to_pm
jmp $

%include "gdt.asm" 

[bits 16]
load_kernel:
    mov bx, KERNEL_OFFSET
    mov dh, 15            
    mov ah, 0x02
    mov al, dh
    mov ch, 0x00
    mov dh, 0x00
    mov cl, 0x02
    mov dl, [BOOT_DRIVE]
    int 0x13
    ret

[bits 32]
BEGIN_PM:
    jmp KERNEL_OFFSET

BOOT_DRIVE db 0
times 510-($-$$) db 0
dw 0xaa55
