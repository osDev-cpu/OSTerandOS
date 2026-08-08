[bits 32]
global _start
extern kernel_main

_start:
    ; 1. Bangun tabel halaman memori (Paging) dasar untuk Long Mode
    mov eax, page_table_l4
    mov cr3, eax

    ; 2. Aktifkan PAE (Physical Address Extension)
    mov eax, cr4
    or eax, 1 << 5
    mov cr4, eax

    ; 3. Set bit Long Mode pada MSR (Model Specific Register)
    mov ecx, 0xC0000080
    rdmsr
    or eax, 1 << 8
    wrmsr

    ; 4. Aktifkan Paging untuk masuk ke lingkungan 64-bit
    mov eax, cr0
    or eax, 1 << 31
    mov cr0, eax

    ; 5. Lompat ke segmen kode GDT 64-bit
    jmp 0x08:init_lm

[bits 64]
init_lm:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    call kernel_main
    jmp $

align 4096
page_table_l4:
    dq page_table_l3 + 0x3
    times 511 dq 0
page_table_l3:
    dq page_table_l2 + 0x3
    times 511 dq 0
page_table_l2:
    dq 0x00000083 ; Memetakan area kernel langsung sebesar 2MB
    times 511 dq 0
