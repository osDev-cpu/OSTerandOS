// Definisi fungsi eksternal yang diimpor dari core dan panic
extern void print_string(char* str);
extern void kernel_panic(char* message);
extern int is_root;

// Enumerasi jenis jaringan (harus sama dengan yang ada di network.c)
typedef enum {
    NET_TYPE_NONE = 0,
    NET_TYPE_LAN,
    NET_TYPE_WIRELESS
} net_type_t;

// Struktur data eksternal dari network.c untuk mengecek status hardware aktif
struct network_device {
    net_type_t type;
    unsigned short vendor_id;
    unsigned short device_id;
    unsigned short io_base;
    char* name;
    int is_connected;
};

// Impor variabel global dan fungsi transmisi data dari network.c
extern struct network_device active_net_dev;
extern void network_send_packet(unsigned char* data, unsigned int length);

// Fungsi utilitas pembanding teks kustom karena OS buatan sendiri tidak punya string.h bawaan
int mystrcmp(char* s1, char* s2) {
    int i = 0;
    while (s1[i] == s2[i]) {
        if (s1[i] == '\0') return 0;
        i++;
    }
    return s1[i] - s2[i];
}

int mystrncmp(char* s1, char* s2, int n) {
    while (n > 0 && *s1 && (*s1 == *s2)) {
        s1++; s2++; n--;
    }
    if (n == 0) return 0;
    return *(unsigned char*)s1 - *(unsigned char*)s2;
}

// Interpreter eksekusi perintah perintah CLI OS
void execute_command(char* cmd) {
    if (mystrcmp(cmd, "ls") == 0) {
        print_string("bin/   docs/   sys/\n");
    } 
    else if (mystrcmp(cmd, "ls -a") == 0) {
        print_string(".   ..   bin/   docs/   sys/   .config\n");
    } 
    else if (mystrncmp(cmd, "cat ", 4) == 0) {
        print_string("Isi file 'catatan': Proyek Sistem Operasi CLI.\n");
    } 
    // =====================================================================
    // KONEKSI UTAMA KE DRIVER LAN & WIRELESS (UPDATE & UPGRADE)
    // =====================================================================
    else if (mystrcmp(cmd, "xer pt update && xer pt upgrade") == 0) {
        if (active_net_dev.is_connected) {
            print_string("Menggunakan hardware aktif: ");
            print_string(active_net_dev.name);
            print_string("\nConnecting to server repository via internet driver...\n");
            
            // Simulasikan pengiriman paket data request pembaruan ke jaringan
            unsigned char packet_req[] = "NET_REQ_UPDATE";
            network_send_packet(packet_req, 14);

            print_string("[OK] All packages and dependencies have been successfully updated!\n");
        } else {
            print_string("[ERROR] Gagal: Tidak ada adapter jaringan (LAN/WiFi) yang aktif atau terdeteksi!\n");
        }
    } 
    // =====================================================================
    // KONEKSI UTAMA KE DRIVER LAN & WIRELESS (DOWNLOAD PACKAGE)
    // =====================================================================
    else if (mystrncmp(cmd, "pt download-s ", 14) == 0) {
        if (active_net_dev.is_connected) {
            print_string("Mencari paket di server biner...\n");
            print_string("Status: ");
            if (active_net_dev.type == NET_TYPE_WIRELESS) {
                print_string("Mengunduh paket biner via Enkripsi Nirkabel WiFi...\n");
            } else if (active_net_dev.type == NET_TYPE_LAN) {
                print_string("Mengunduh paket biner via Jalur Kabel LAN Ethernet...\n");
            }
            
            // Tembakkan paket ke driver hardware
            network_send_packet((unsigned char*)"DOWNLOAD_PKG_REQ", 16);
            print_string("Process done. Packages successfully installed to /bin/\n");
        } else {
            print_string("[ERROR] Gagal mendownload: Perangkat keras internet offline.\n");
        }
    } 
    else if (mystrcmp(cmd, "pwd") == 0) {
        if(is_root) print_string("/root\n");
        else print_string("/home/user\n");
    } 
    else if (mystrcmp(cmd, "root") == 0) {
        is_root = 1;
        print_string("Hak akses diubah ke Superuser (Root Mode).\n");
    } 
    else if (mystrcmp(cmd, "help") == 0) {
        print_string("Daftar Perintah CLI:\n");
        print_string(" -> ls, ls -a, cat, pwd, root, help, shut down\n");
        print_string(" -> xer pt update && xer pt upgrade\n");
        print_string(" -> pt download-s <name pkg>\n");
        print_string(" -> kernel crash (Memicu layar error)\n");
    } 
    else if (mystrcmp(cmd, "shut down") == 0) {
        print_string("Mematikan subsistem ACPI... Selamat tinggal.\n");
        // Sinyal Shutdown khusus emulator QEMU/VirtualBox via Port I/O
        __asm__ volatile ("outw %1, %0" : : "dN" ((unsigned short)0xB004), "a" ((unsigned short)0x2000));
    } 
    else if (mystrcmp(cmd, "kernel crash") == 0) {
        kernel_panic("Memicu Kernel Crash sengaja melalui perintah CLI.");
    }
    else if (cmd[0] != '\0') {
        print_string("Perintah tidak ditemukan. Ketik 'help' untuk daftar menu.\n");
    }
}
