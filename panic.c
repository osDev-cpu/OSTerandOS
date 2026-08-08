#define VIDEO_MEM 0xb8000
#define RED_SCREEN_COLOR 0x74 // Teks merah di atas latar putih terang

void kernel_panic(char* message) {
    char* video_memory = (char*) VIDEO_MEM;
    
    // Warnai seluruh layar menjadi area peringatan fatal
    for (int i = 0; i < 25 * 80 * 2; i += 2) {
        video_memory[i] = ' ';
        video_memory[i+1] = RED_SCREEN_COLOR;
    }
    
    // Tampilkan Header Panic
    int pos = 160 * 2; 
    char* header = "!!! KERNEL PANIC: SYSTEM CRASH !!!";
    for(int i=0; header[i] != '\0'; i++) {
        video_memory[pos] = header[i]; video_memory[pos+1] = RED_SCREEN_COLOR; pos += 2;
    }
    
    // Tampilkan Pesan Detail Error
    pos = 160 * 4; 
    for(int i=0; message[i] != '\0'; i++) {
        video_memory[pos] = message[i]; video_memory[pos+1] = RED_SCREEN_COLOR; pos += 2;
    }
    
    pos = 160 * 6;
    char* footer = "Sistem dihentikan otomatis untuk mencegah kerusakan perangkat keras.";
    for(int i=0; footer[i] != '\0'; i++) {
        video_memory[pos] = footer[i]; video_memory[pos+1] = RED_SCREEN_COLOR; pos += 2;
    }

    // Hentikan kerja CPU secara total dan permanen
    while(1) {
        __asm__ volatile("cli; hlt");
    }
}
