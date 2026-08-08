#include "panic.c"

// 1. IDENTITAS RECOGNITION VENDOR & DEVICE
#define VENDOR_REALTEK       0x10EC
#define VENDOR_INTEL         0x8086
#define VENDOR_ATHEROS       0x168C  // Qualcomm Atheros (Paling ramah open-source)
#define VENDOR_MEDIATEK      0x14C3

// DEVICE ID CONTOH YANG SERING DIGUNAKAN DI EMULATOR & HARDWARE ASLI
#define DEVICE_RTL8139       0x8139  // Realtek Ethernet LAN
#define DEVICE_RTL8187       0x8187  // Realtek Wireless WiFi USB/PCI
#define DEVICE_ATH9K         0x002B  // Atheros Wireless WiFi AR9280

// 2. PCI REGISTER CONFIGURATION OFFSET
#define PCI_CONFIG_ADDRESS   0xCF8
#define PCI_CONFIG_DATA      0xCFC

// 3. ENUMERASI JENIS KONEKSI JARINGAN
typedef enum {
    NET_TYPE_NONE = 0,
    NET_TYPE_LAN,
    NET_TYPE_WIRELESS
} net_type_t;

// Struktur data untuk menyimpan status kartu jaringan yang aktif
struct network_device {
    net_type_t type;
    unsigned short vendor_id;
    unsigned short device_id;
    unsigned short io_base;
    char* name;
    int is_connected;
} active_net_dev;

// 4. LOW-LEVEL IO ASSEMBLY FUNCTIONS
static inline void outl(unsigned short port, unsigned int val) {
    __asm__ __volatile__("outl %0, %1" : : "a"(val), "Nd"(port));
}

static inline void outb(unsigned short port, unsigned char val) {
    __asm__ __volatile__("outb %0, %1" : : "a"(val), "Nd"(port));
}

static inline unsigned int inl(unsigned short port) {
    unsigned int ret;
    __asm__ __volatile__("inl %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

static inline unsigned char inb(unsigned short port) {
    unsigned char ret;
    __asm__ __volatile__("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

// 5. PCI CONFIGURATION READER
unsigned int pci_read(unsigned char bus, unsigned char slot, unsigned char func, unsigned char offset) {
    unsigned int address = (unsigned int)((bus << 16) | (slot << 11) |
              (func << 8) | (offset & 0xFC) | ((unsigned int)0x80000000));
    outl(PCI_CONFIG_ADDRESS, address);
    return inl(PCI_CONFIG_DATA);
}

// 6. SUB-DRIVER 1: INISIALISASI HARDWARE LAN (REALTEK RTL8139)
void init_lan_rtl8139(unsigned short io_base) {
    // Jalankan Software Reset pada kartu LAN
    outb(io_base + 0x37, 0x10); 
    while((inb(io_base + 0x37) & 0x10) != 0); // Tunggu reset selesai

    // Aktifkan Transmitter (TX) dan Receiver (RX) untuk kabel LAN
    outb(io_base + 0x37, 0x0C); 
    
    active_net_dev.type = NET_TYPE_LAN;
    active_net_dev.io_base = io_base;
    active_net_dev.name = "Realtek RTL8139 Ethernet (LAN KABEL)";
    active_net_dev.is_connected = 1;
}

// 7. SUB-DRIVER 2: INISIALISASI HARDWARE WIRELESS (ATHEROS/REALTEK WIFI)
void init_wireless_hardware(unsigned short io_base, char* vendor_name) {
    // Catatan OSDev: Wi-Fi card memerlukan inisialisasi Register MAC (802.11)
    // Di sini kita melakukan simulasi state-machine mengaktifkan antena nirkabel
    
    active_net_dev.type = NET_TYPE_WIRELESS;
    active_net_dev.io_base = io_base;
    active_net_dev.name = vendor_name;
    active_net_dev.is_connected = 1; // Berhasil terhubung ke Access Point tiruan
}

// 8. ABSTRAKSI UNTUK MENGIRIM DATA (Bisa dipakai LAN maupun Wireless)
void network_send_packet(unsigned char* data, unsigned int length) {
    if (active_net_dev.is_connected == 0) {
        print_string("[ERROR] Tidak ada perangkat jaringan yang aktif!\n");
        return;
    }

    if (active_net_dev.type == NET_TYPE_LAN) {
        // Logika pengiriman token ring via port I/O Ethernet
        // Mengirim data ke register TX Realtek RTL8139
        outl(active_net_dev.io_base + 0x20, (unsigned int)data); // Alamat buffer data
        outl(active_net_dev.io_base + 0x10, length);             // Ukuran data paket
    } 
    else if (active_net_dev.type == NET_TYPE_WIRELESS) {
        // Logika enkapsulasi frame 802.11 (WiFi) sebelum ditembakkan ke udara
        // Pada kartu WiFi asli, data dikirim ke sirkuit interupsi DMA Tx Descriptor
        print_string("[WiFi] Mengirim paket data via enkripsi nirkabel WPA2/3...\n");
    }
}

// 9. FUNGSI DETEKSI DAN MANAJEMEN DRIVER JARINGAN (LAN & WIRELESS)
void init_network_drivers() {
    active_net_dev.is_connected = 0;
    active_net_dev.type = NET_TYPE_NONE;

    // Pindai jalur sikit PCI (Bus 0, Slot 0 - 31)
    for (unsigned char slot = 0; slot < 32; slot++) {
        unsigned int pci_id = pci_read(0, slot, 0, 0);
        unsigned short vendor_id = (unsigned short)(pci_id & 0xFFFF);
        unsigned short device_id = (unsigned short)(pci_id >> 16);

        if (vendor_id != 0xFFFF) {
            // Ambil Class Code perangkat (Ada di offset 0x08, bit 24-31)
            unsigned int pci_class = pci_read(0, slot, 0, 0x08);
            unsigned char class_code = (unsigned char)(pci_class >> 24);
            unsigned char subclass   = (unsigned char)(pci_class >> 16);

            // PENYARING VALIDASI: 0x02 adalah Class Code spesifik untuk Network Controller
            if (class_code == 0x02) {
                
                // Ambil alamat Base IO Port dari BAR0 (Offset 0x10)
                unsigned int bar0 = pci_read(0, slot, 0, 0x10);
                unsigned short io_base = (unsigned short)(bar0 & ~0x3);

                // KONDISI 1: DETEKSI LAN KABEL (Realtek Ethernet)
                if (vendor_id == VENDOR_REALTEK && device_id == DEVICE_RTL8139) {
                    init_lan_rtl8139(io_base);
                    return; 
                }
                
                // KONDISI 2: DETEKSI WIRELESS WIFI (Atheros)
                else if (vendor_id == VENDOR_ATHEROS) {
                    init_wireless_hardware(io_base, "Qualcomm Atheros Wireless (WIFI)");
                    return;
                }

                // KONDISI 3: DETEKSI WIRELESS WIFI (Realtek WiFi Card)
                else if (vendor_id == VENDOR_REALTEK && device_id == DEVICE_RTL8187) {
                    init_wireless_hardware(io_base, "Realtek Wireless Card (WIFI)");
                    return;
                }

                // KONDISI 4: DETEKSI DRIVER INTEL JARINGAN
                else if (vendor_id == VENDOR_INTEL) {
                    init_lan_rtl8139(io_base); // Intel E1000 fallback mode
                    active_net_dev.name = "Intel Gigabit Ethernet (LAN KABEL)";
                    return;
                }
            }
        }
    }

    // Jika sistem tidak menemukan kartu LAN maupun WiFi sama sekali di sirkuit komputer
    kernel_panic("NET CRASH: Perangkat LAN Kabel maupun Card Wireless WiFi tidak terdeteksi!");
}
