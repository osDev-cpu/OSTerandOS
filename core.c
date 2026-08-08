// =====================================================================
// core.c - Kernel Utama TerAndrOS (64-Bit)
// =====================================================================

// Memasukkan driver jaringan gabungan LAN/Wireless dan CLI commands
#include "network.c"
#include "cli.c"

#define VGA_ADDRESS 0xb8000
#define KEYBOARD_DATA 0x60
#define KEYBOARD_STATUS 0x64

int cursor_pos = 0;
int is_root = 0;

// Tabel translasi Scancode Driver Keyboard PS/2 (Set 1)
const char keyboard_map[] = {
    0,  27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
  '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
    0,  'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',   0,
  '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/',   0, '*',   0, ' '
};

/**
 * Fungsi untuk mencetak teks ke layar VGA Text Mode
 */
void print_string(char* str) {
    char* video_memory = (char*) VGA_ADDRESS;
    for (int i = 0; str[i] != '\0'; i++) {
        if (str[i] == '\n') {
            cursor_pos = ((cursor_pos / 160) + 1) * 160;
        } else {
            video_memory[cursor_pos] = str[i];
            video_memory[cursor_pos + 1] = 0x0f; // Teks Putih, Latar Hitam
            cursor_pos += 2;
        }
    }
}

/**
 * Fungsi untuk membersihkan seluruh layar
 */
void clear_screen() {
    char* video_memory = (char*) VGA_ADDRESS;
    for (int i = 0; i < 25 * 80 * 2; i += 2) {
        video_memory[i] = ' ';
        video_memory[i+1] = 0x0f;
    }
    cursor_pos = 0;
}

/**
 * Fungsi untuk menampilkan prompt text CLI TerAndrOS
 */
void print_prompt() {
    if (is_root) print_string("root@TerAndrOS:# ");
    else print_string("user@TerAndrOS:$ ");
}

/**
 * Driver Keyboard PS/2 Low-Level (Metode Polling)
 */
char PS2_keyboard_driver() {
    // Menunggu port status keyboard siap (Bit ke-0 bernilai 1)
    // Fungsi inb() diambil dari file network.c yang sudah kita buat sebelumnya
    while ((inb(KEYBOARD_STATUS) & 0x01) == 0);

    unsigned char scancode = inb(KEYBOARD_DATA);

    // Jika tombol dilepas, abaikan
    if (scancode & 0x80) return 0;

    if (scancode < sizeof(keyboard_map)) {
        return keyboard_map[scancode];
    }
    return 0;
}

/**
 * Fungsi pembaca baris teks input keyboard ke dalam buffer
 */
void read_command_line(char* buffer) {
    int index = 0;
    while (1) {
        char ch = PS2_keyboard_driver();
        if (ch == 0) continue;

        if (ch == '\n') {
            buffer[index] = '\0';
            print_string("\n");
            break;
        }
        else if (ch == '\b') { // Fitur menghapus teks (Backspace)
            if (index > 0) {
                index--;
                cursor_pos -= 2;
                char* video_memory = (char*) VGA_ADDRESS;
                video_memory[cursor_pos] = ' ';
                video_memory[cursor_pos + 1] = 0x0f;
            }
        }
        else if (index < 255) {
            buffer[index++] = ch;
            char echo[2] = {ch, '\0'};
            print_string(echo); // Menampilkan karakter yang diketik (Echo)
        }
    }
}

/**
 * ENTRY POINT UTAMA KERNEL: Dipanggil oleh kernel_entry.asm setelah booting
 */
void kernel_main() {
    clear_screen();
    print_string("==================================================\n");
    print_string("                 WELCOME TO TerAndOS              \n");
    print_string("==================================================\n");

    print_string("[OK] Bootloader & Booting sequence verified.\n");
    print_string("[OK] PS/2 Keyboard Driver loaded successfully.\n");

    // Memanggil fungsi pemindai PCI & pencari driver dari network.c terbaru
    print_string("[..] Scanning PCI bus for network cards...\n");
    init_network_drivers();

    // Menampilkan perangkat keras internet apa yang aktif terdeteksi
    if (active_net_dev.is_connected) {
        print_string("[OK] Internet Device Active: ");
        print_string(active_net_dev.name);
        print_string("\n\n");
    } else {
        print_string("[!] Warning: Network device not found or fallback active.\n\n");
    }

    char input_buffer[256];
    print_string("write the 'helper' to see all the command\n\n");

    // Loop CLI Utama TerAndrOS
    while (1) {
        print_prompt();
        read_command_line(input_buffer);
        execute_command(input_buffer);
    }
}
