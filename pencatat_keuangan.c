/*
 * Nama Kelompok : [Prayata Rafif Nugraha, Atep Daffa Maulana, Farell Athallah Ardiansyah, Harzan Arumi Dalimunthe & 2610511172, 2610511199, 261051186, 2610511173]
 * Kelas         : [E]
 * Judul Program : Pencatat Keuangan Harian Sederhana
 * Deskripsi     : Aplikasi pencatatan keuangan harian berbasis terminal dengan
 *                 menerapkan materi Praktikum Dasar Pemrograman Modul 1-15.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* Konstanta Kapasitas & Batasan (Modul 2, 8, 9, 12) */
#define MAX_TRANSAKSI 100
#define MAX_HARI 31
#define MAX_KATEGORI 4
#define PANJANG_KODE 16
#define PANJANG_KET 100
#define NAMA_FILE "data_keuangan.txt"

/* Representasi Record Transaksi (Modul 12 & 15) */
typedef struct
{
    int hari;   /* 1 - 31 */
    int bulan;  /* 1 - 12 */
    int tahun;  /* 2000 - 2100 */
} Tanggal;

typedef struct
{
    char kode[16];
    Tanggal tanggal;    /* Nested struct menggantikan int hari */
    int jenis;          /* 1 = Pemasukan, 2 = Pengeluaran */
    int kategori;
    char keterangan[64];
    double nominal;
} Transaksi;

/* ========================================================================== */
/* PROTOTYPE FUNGSI HELPER INPUT AMAN (Sudah Disediakan)                      */
/* ========================================================================== */
void bersihkan_sisa_input(void);

int baca_baris(char teks[], int kapasitas);
int hanya_whitespace(const char teks[]);
int baca_bilangan_dalam_rentang(const char prompt[], int minimum, int maksimum);
double baca_bilangan_positif(const char prompt[]);
const char *nama_kategori(int jenis, int kategori); 
void format_rupiah(double nilai, char hasil[], int kapasitas);

/* ========================================================================== */
/* PROTOTYPE FUNGSI FITUR UTAMA                                               */
/* ========================================================================== */

/* Tahap 1: CRUD Dasar & Pointer ke Struct (Modul 5, 10, 11, 12, 15) */
int cari_indeks_kode(const Transaksi daftar[], int jumlah, const char kode_target[]);
void tambah_transaksi(Transaksi daftar[], int *jumlah);
void tampilkan_semua_transaksi(const Transaksi daftar[], int jumlah);
int perbarui_nominal(Transaksi daftar[], int jumlah, const char kode_target[], double nominal_baru);
int hapus_transaksi(Transaksi daftar[], int *jumlah, const char kode_target[]);

/* Tahap 2: Rekursi & Statistik Pointer Output (Modul 3, 4, 7, 11) */
double hitung_total_jenis_rekursif(const Transaksi daftar[], int jumlah, int jenis_target);
void hitung_ringkasan_keuangan(
    const Transaksi daftar[],
    int jumlah,
    double *total_masuk,
    double *total_keluar,
    double *saldo_akhir,
    int *indeks_keluar_terbesar
);

/* Tahap 3: Array 2D & Nested Loop (Modul 6, 8, 9) */
void tampilkan_matriks_pengeluaran(const Transaksi daftar[], int jumlah);

/* Tahap 4: Searching & Sorting (Modul 10, 13, 14) */
void cari_transaksi_keterangan(
    const Transaksi daftar[],
    int jumlah,
    const char kata_kunci[],
    int filter_jenis
);

void urutkan_dan_tampilkan_transaksi(
    const Transaksi daftar[],
    int jumlah,
    int filter_jenis,
    int menurun
);
int binary_search_kode(const Transaksi daftar[], int jumlah, const char kode_target[]);

/* Tahap 5: Operasi File (Modul 14) */
int simpan_ke_file(const Transaksi daftar[], int jumlah, const char nama_file[]);
int muat_dari_file(Transaksi daftar[], int *jumlah, int kapasitas, const char nama_file[]);

/* Tahap 6: Tanggal*/
int tanggal_valid(Tanggal t);
Tanggal baca_tanggal_valid(void);
/* ========================================================================== */
/* FUNGSI UTAMA (MAIN)                                                        */
/* ========================================================================== */
int main(void)
{
    Transaksi daftar[MAX_TRANSAKSI];
    int jumlah_transaksi = 0;
    int pilihan;

    do
    {
        printf("\n====================================================\n");
        printf("         PENCATAT KEUANGAN HARIAN SEDERHANA         \n");
        printf("====================================================\n");
        printf("Catatan tersimpan: %d / %d\n", jumlah_transaksi, MAX_TRANSAKSI);
        printf("----------------------------------------------------\n");
        printf("1. Tambah Transaksi Baru\n");
        printf("2. Tampilkan Semua Transaksi\n");
        printf("3. Ringkasan Saldo & Statistik\n");
        printf("4. Rekap Pengeluaran Matriks (Hari x Kategori)\n");
        printf("5. Cari Transaksi (Kode / Kata Kunci)\n");
        printf("6. Urutkan Transaksi (Sorting)\n");
        printf("7. Perbarui Nominal Transaksi\n");
        printf("8. Hapus Transaksi\n");
        printf("9. Simpan Data ke File\n");
        printf("10. Muat Data dari File\n");
        printf("0. Keluar\n");
        printf("----------------------------------------------------\n");

        pilihan = baca_bilangan_dalam_rentang("Pilih menu (0-10): ", 0, 10);

        switch (pilihan)
        {
            case 1:
                tambah_transaksi(daftar, &jumlah_transaksi);
                break;

            case 2:
                tampilkan_semua_transaksi(daftar, jumlah_transaksi);
                break;   /* <-- Pastikan break; ini ada! */

            case 3:
            {
                double total_masuk = 0.0;
                double total_keluar = 0.0;
                double saldo_akhir = 0.0;
                int idx_terbesar = -1;

                hitung_ringkasan_keuangan(
                    daftar, jumlah_transaksi,
                    &total_masuk, &total_keluar, &saldo_akhir, &idx_terbesar
                );

                printf("\n--- RINGKASAN KEUANGAN ---\n");
                printf("Total Pemasukan   : Rp%.2f\n", total_masuk);
                printf("Total Pengeluaran : Rp%.2f\n", total_keluar);
                printf("Saldo Akhir       : Rp%.2f\n", saldo_akhir);

                if (saldo_akhir > 0.0)
                {
                    printf("Status Keuangan   : SURPLUS\n");
                }
                else if (saldo_akhir < 0.0)
                {
                    printf("Status Keuangan   : DEFISIT\n");
                }
                else
                {
                    printf("Status Keuangan   : IMPAS\n");
                }

                if (idx_terbesar != -1)
                {
                    printf("Pengeluaran Terbesar: %s - %s (Rp%.2f)\n",
                           daftar[idx_terbesar].kode,
                           daftar[idx_terbesar].keterangan,
                           daftar[idx_terbesar].nominal);
                }
                break;
            }

            case 4:
                tampilkan_matriks_pengeluaran(daftar, jumlah_transaksi);
                break;

            case 5:
            {
                char kunci[PANJANG_KET];
                int filter_jenis = baca_bilangan_dalam_rentang(
                    "Filter jenis (1 = Pemasukan, 2 = Pengeluaran, 3 = Campuran): ",
                    1, 3
                );
                printf("Masukkan kata kunci keterangan: ");
                if (baca_baris(kunci, PANJANG_KET) && !hanya_whitespace(kunci))
                {
                    cari_transaksi_keterangan(daftar, jumlah_transaksi, kunci, filter_jenis);
                }
                else
                {
                    printf("Kata kunci tidak boleh kosong.\n");
                }
                break;
            }

            case 6:
            {
                int filter_jenis = baca_bilangan_dalam_rentang(
                    "Urutkan jenis (1 = Pemasukan, 2 = Pengeluaran, 3 = Campuran): ",
                    1, 3
                );
                int arah = baca_bilangan_dalam_rentang(
                    "Arah pengurutan (1 = Naik / Terkecil ke Terbesar, 2 = Turun / Terbesar ke Terkecil): ",
                    1, 2
                );
                urutkan_dan_tampilkan_transaksi(daftar, jumlah_transaksi, filter_jenis, (arah == 2));
                break;
            }

            case 7:
            {
                char kode_target[PANJANG_KODE];
                double nominal_baru;
                printf("Masukkan kode transaksi yang akan diperbarui: ");
                if (baca_baris(kode_target, PANJANG_KODE))
                {
                    nominal_baru = baca_bilangan_positif("Masukkan nominal baru: ");
                    if (perbarui_nominal(daftar, jumlah_transaksi, kode_target, nominal_baru))
                    {
                        printf("Nominal transaksi berhasil diperbarui.\n");
                    }
                    else
                    {
                        printf("Kode transaksi tidak ditemukan.\n");
                    }
                }
                break;
            }

            case 8:
            {
                char kode_target[PANJANG_KODE];
                printf("Masukkan kode transaksi yang akan dihapus: ");
                if (baca_baris(kode_target, PANJANG_KODE))
                {
                    if (hapus_transaksi(daftar, &jumlah_transaksi, kode_target))
                    {
                        printf("Transaksi berhasil dihapus.\n");
                    }
                    else
                    {
                        printf("Kode transaksi tidak ditemukan.\n");
                    }
                }
                break;
            }

            case 9:
                if (simpan_ke_file(daftar, jumlah_transaksi, "data_keuangan.txt"))
                {
                    printf("Data berhasil disimpan ke %s.\n", NAMA_FILE);
                }
                else
                {
                    printf("Gagal menyimpan data ke file.\n");
                }
                break;

            case 10:
                if (muat_dari_file(daftar, &jumlah_transaksi, MAX_TRANSAKSI, "data_keuangan.txt"))
                {
                    printf("Data berhasil dimuat dari %s.\n", NAMA_FILE);
                }
                else
                {
                    printf("Gagal memuat data dari file.\n");
                }
                break;

            case 0:
                printf("\nTerima kasih! Program selesai.\n");
                break;

            default:
                printf("\nPilihan tidak valid.\n");
                break;
        }
    }
    while (pilihan != 0);

    return 0;
}

int tanggal_valid(Tanggal t)
{
    int maks_hari = 31;

    if ((t.tahun < 2000) || (t.tahun > 2100) || (t.bulan < 1) || (t.bulan > 12))
    {
        return 0;
    }

    if ((t.bulan == 4) || (t.bulan == 6) || (t.bulan == 9) || (t.bulan == 11))
    {
        maks_hari = 30;
    }
    else if (t.bulan == 2)
    {
        int kabisat = ((t.tahun % 4 == 0 && t.tahun % 100 != 0) || (t.tahun % 400 == 0));
        maks_hari = kabisat ? 29 : 28;
    }

    return ((t.hari >= 1) && (t.hari <= maks_hari));
}

Tanggal baca_tanggal_valid(void)
{
    char baris[32];
    Tanggal t = {0, 0, 0};

    while (1)
    {
        printf("Tanggal (DD/MM/YYYY, misal 03/12/2026): ");
        if (!baca_baris(baris, sizeof(baris)))
        {
            continue;
        }

        if ((sscanf(baris, "%d/%d/%d", &t.hari, &t.bulan, &t.tahun) == 3) && tanggal_valid(t))
        {
            return t;
        }
        printf("Format atau tanggal kalender tidak valid! Gunakan DD/MM/YYYY.\n");
    }
}

/* ========================================================================== */
/* IMPLEMENTASI HELPER INPUT (Sudah Disediakan)                               */
/* ========================================================================== */
void bersihkan_sisa_input(void)
{
    int karakter;
    while ((karakter = getchar()) != '\n' && karakter != EOF)
    {
    }
}

int baca_baris(char teks[], int kapasitas)
{
    size_t panjang;
    if ((teks == NULL) || (kapasitas <= 1))
    {
        return 0;
    }
    if (fgets(teks, kapasitas, stdin) == NULL)
    {
        return 0;
    }
    panjang = strlen(teks);
    if ((panjang > 0) && (teks[panjang - 1] == '\n'))
    {
        teks[panjang - 1] = '\0';
    }
    else
    {
        bersihkan_sisa_input();
    }
    return 1;
}

int hanya_whitespace(const char teks[])
{
    int i;
    if (teks == NULL)
    {
        return 1;
    }
    for (i = 0; teks[i] != '\0'; i++)
    {
        if (!isspace((unsigned char) teks[i]))
        {
            return 0;
        }
    }
    return 1;
}

int baca_bilangan_dalam_rentang(const char prompt[], int minimum, int maksimum)
{
    int nilai;
    int status_baca;
    do
    {
        printf("%s", prompt);
        status_baca = scanf("%d", &nilai);
        bersihkan_sisa_input();
        if ((status_baca != 1) || (nilai < minimum) || (nilai > maksimum))
        {
            printf("Input tidak valid! Masukkan angka %d s.d. %d.\n", minimum, maksimum);
        }
    }
    while ((status_baca != 1) || (nilai < minimum) || (nilai > maksimum));
    return nilai;
}

double baca_bilangan_positif(const char prompt[])
{
    double nilai;
    int status_baca;
    do
    {
        printf("%s", prompt);
        status_baca = scanf("%lf", &nilai);
        bersihkan_sisa_input();
        if ((status_baca != 1) || (nilai <= 0.0))
        {
            printf("Input tidak valid! Nominal harus lebih dari 0.\n");
        }
    }
    while ((status_baca != 1) || (nilai <= 0.0));
    return nilai;
}

//Percabangan fungsi pemasukan dan pengenluaran
const char *nama_kategori(int jenis, int kategori)
{
    if (jenis == 1)
    {
        switch (kategori)
        {
            case 1: return "Utama";
            case 2: return "Sekunder";
            default: return "Tidak Diketahui";
        }
    }
    else
    {
        switch (kategori)
        {
            case 1: return "Makan/Minum";
            case 2: return "Transport";
            case 3: return "Tagihan";
            case 4: return "Lainnya";
            default: return "Tidak Diketahui";
        }
    }
}
//Format Rupiah
void format_rupiah(double nilai, char hasil[], int kapasitas)
{
    char sementara[64];
    long long bulat;
    int sen;
    int negatif = 0;
    int panjang;
    int i;
    int hitung_digit = 0;
    int pos = 0;

    if ((hasil == NULL) || (kapasitas <= 1))
    {
        return;
    }

    if (nilai < 0.0)
    {
        negatif = 1;
        nilai = -nilai;
    }

    /* Pisahkan bagian bulat dan 2 digit desimal (sen) */
    bulat = (long long)(nilai + 0.005);
    sen = (int)(((nilai - (double)bulat) * 100.0) + 0.5);
    if (sen < 0)
    {
        sen = 0;
    }
    if (sen >= 100)
    {
        bulat += 1;
        sen -= 100;
    }

    /* Susun digit dari belakang ke depan dengan titik setiap 3 angka */
    if (bulat == 0)
    {
        sementara[pos++] = '0';
    }
    else
    {
        while (bulat > 0 && pos < 50)
        {
            if ((hitung_digit > 0) && (hitung_digit % 3 == 0))
            {
                sementara[pos++] = '.';
            }
            sementara[pos++] = (char)('0' + (bulat % 10));
            bulat /= 10;
            hitung_digit++;
        }
    }

    if (negatif && pos < 55)
    {
        sementara[pos++] = '-';
    }

    /* Balikkan urutan karakter ke string hasil (Modul 10) */
    panjang = pos;
    if (panjang + 4 >= kapasitas)
    {
        snprintf(hasil, kapasitas, "%.2f", negatif ? -nilai : nilai);
        return;
    }

    for (i = 0; i < panjang; i++)
    {
        hasil[i] = sementara[panjang - 1 - i];
    }
    hasil[panjang] = '\0';

    /* Jika ingin tanpa desimal (,00), cukup hapus 3 baris snprintf di bawah ini */
    snprintf(hasil + panjang, kapasitas - panjang, ",%02d", sen);
}

/* ========================================================================== */
/* IMPLEMENTASI FITUR MANDIRI (Kerjakan Bertahap dari Tahap 1 s.d. Tahap 5)   */
/* ========================================================================== */
//Tahap 1
int cari_indeks_kode(const Transaksi daftar[], int jumlah, const char kode_target[])
{
    int i;
    for (i = 0; i < jumlah; i++)
    {
        if (strcmp(daftar[i].kode, kode_target) == 0)
        {
            return i; /* Mengembalikan indeks jika kode ditemukan */
        }
    }
    return -1; /* Tidak ditemukan */
}
//Fitur Pertama
void tambah_transaksi(Transaksi daftar[], int *jumlah)
{
    Transaksi baru;
    int duplikat;

    if ((daftar == NULL) || (jumlah == NULL))
    {
        return;
    }

    if (*jumlah >= MAX_TRANSAKSI)
    {
        printf("\nKapasitas penyimpanan penuh! Maksimal %d transaksi.\n", MAX_TRANSAKSI);
        return;
    }

    printf("\n--- TAMBAH TRANSAKSI BARU ---\n");

    /* 1. Input & validasi kode unik (Modul 10 & 12) */
    do
    {
        duplikat = 0;
        printf("Kode Transaksi (misal TRX01): ");
        if (!baca_baris(baru.kode, PANJANG_KODE) || hanya_whitespace(baru.kode))
        {
            printf("Kode tidak boleh kosong!\n");
            duplikat = 1;
        }
        else if (cari_indeks_kode(daftar, *jumlah, baru.kode) != -1)
        {
            printf("Kode '%s' sudah terdaftar! Gunakan kode lain.\n", baru.kode);
            duplikat = 1;
        }
    }
    while (duplikat);

   /* 2. Input atribut numerik dengan rentang tervalidasi (Modul 4, 5, 7) */
    baru.tanggal = baru.tanggal = baca_tanggal_valid();
    baru.jenis = baca_bilangan_dalam_rentang("Jenis (1 = Pemasukan, 2 = Pengeluaran): ", 1, 2);

    if (baru.jenis == 1)
    {
        /* Jalur khusus Pemasukan (1 = Utama, 2 = Sekunder) */
        baru.kategori = baca_bilangan_dalam_rentang(
            "Kategori Pemasukan (1 = Utama, 2 = Sekunder): ",
            1, 2
        );
    }
    else
    {
        /* Jalur khusus Pengeluaran (1 = Makan, 2 = Transport, 3 = Tagihan, 4 = Lainnya) */
        baru.kategori = baca_bilangan_dalam_rentang(
            "Kategori Pengeluaran (1 = Makan, 2 = Transport, 3 = Tagihan, 4 = Lainnya): ",
            1, MAX_KATEGORI
        );
    }

    /* 3. Input keterangan berspasi (Modul 10) */
    do
    {
        printf("Keterangan transaksi: ");
        if (!baca_baris(baru.keterangan, PANJANG_KET) || hanya_whitespace(baru.keterangan))
        {
            printf("Keterangan tidak boleh kosong!\n");
        }
    }
    while (hanya_whitespace(baru.keterangan));

    /* 4. Input nominal positif (Modul 2 & 5) */
    baru.nominal = baca_bilangan_positif("Nominal (Rp): ");

    /* 5. Simpan record ke array dan perbarui jumlah data (Modul 8, 11, 12) */
    daftar[*jumlah] = baru;
    (*jumlah)++;

    printf("Transaksi '%s' berhasil ditambahkan!\n", baru.kode);
}

//fungsi yang menampilkan seluruh transaksi
void tampilkan_semua_transaksi(const Transaksi daftar[], int jumlah)
{
    int i;

    if ((daftar == NULL) || (jumlah <= 0))
    {
        printf("\nBelum ada transaksi yang tercatat.\n");
        return;
    }

    printf("\n==================================================================================================\n");
    printf("%-4s %-10s %-12s %-12s %-14s %-25s %15s\n",
           "No", "Kode", "Tanggal", "Jenis", "Kategori", "Keterangan", "Nominal");
    printf("--------------------------------------------------------------------------------------------------\n");

    for (i = 0; i < jumlah; i++)
    {
        char teks_tgl[16];
        char teks_nominal[32];

        snprintf(teks_tgl, sizeof(teks_tgl), "%02d/%02d/%04d",
                 daftar[i].tanggal.hari,
                 daftar[i].tanggal.bulan,
                 daftar[i].tanggal.tahun);

        format_rupiah(daftar[i].nominal, teks_nominal, sizeof(teks_nominal));

    if ((daftar == NULL) || (jumlah <= 0))
    {
        printf("\nBelum ada transaksi yang tercatat.\n");
        return;
    }
    
    for (i = 0; i < jumlah; i++)
    {
        format_rupiah(daftar[i].nominal, teks_nominal, sizeof(teks_nominal));
        printf("%-4d %-10s %-12s %-12s %-14s %-25s %15s\n",
               i + 1,
               daftar[i].kode,
               teks_tgl,
               (daftar[i].jenis == 1) ? "Pemasukan" : "Pengeluaran",
               nama_kategori(daftar[i].jenis, daftar[i].kategori),
               daftar[i].keterangan,
               teks_nominal);
    }
    printf("==================================================================================================\n");
}
}

//fungsi yang memperbaharui nominal
int perbarui_nominal(Transaksi daftar[], int jumlah, const char kode_target[], double nominal_baru)
{
    int indeks;
    Transaksi *ptr = NULL;

    if ((daftar == NULL) || (kode_target == NULL) || (nominal_baru <= 0.0))
    {
        return 0;
    }

    indeks = cari_indeks_kode(daftar, jumlah, kode_target);
    if (indeks == -1)
    {
        return 0; /* Kode tidak ditemukan */
    }

    /* Mengubah member struct melalui pointer dan operator -> (Modul 11 & 12) */
    ptr = &daftar[indeks];
    ptr->nominal = nominal_baru;

    return 1;
}

//fungsi yang menghapus transaksi
int hapus_transaksi(Transaksi daftar[], int *jumlah, const char kode_target[])
{
    int indeks;
    int i;

    if ((daftar == NULL) || (jumlah == NULL) || (kode_target == NULL))
    {
        return 0;
    }

    indeks = cari_indeks_kode(daftar, *jumlah, kode_target);
    if (indeks == -1)
    {
        return 0; /* Kode tidak ditemukan bali ke fungsi void*/
    }

    /* Menggeser elemen setelah indeks target satu langkah ke kiri (Modul 8) */
    for (i = indeks; i < (*jumlah) - 1; i++)
    {
        daftar[i] = daftar[i + 1];
    }

    (*jumlah)--;
    return 1;
} 
// Tahap 2
double hitung_total_jenis_rekursif(const Transaksi daftar[], int jumlah, int jenis_target)
{
    double kontribusi_sekarang = 0.0;

    /* Base case: berhenti jika tidak ada elemen lagi yang diperiksa (Modul 7) */
    if ((daftar == NULL) || (jumlah <= 0))
    {
        return 0.0;
    }

    /* Periksa elemen terakhir pada indeks (jumlah - 1) */
    if (daftar[jumlah - 1].jenis == jenis_target)
    {
        kontribusi_sekarang = daftar[jumlah - 1].nominal;
    }

    /* Recursive case: jumlahkan dengan sisa elemen (jumlah - 1) */
    return kontribusi_sekarang + hitung_total_jenis_rekursif(daftar, jumlah - 1, jenis_target);
}

void hitung_ringkasan_keuangan(
    const Transaksi daftar[],
    int jumlah,
    double *total_masuk,
    double *total_keluar,
    double *saldo_akhir,
    int *indeks_keluar_terbesar
)
{
    int i;
    double nominal_terbesar = -1.0;

    /* Pemeriksaan pointer output terhadap NULL sebelum dereference (Modul 11) */
    if ((total_masuk == NULL) || (total_keluar == NULL) ||
        (saldo_akhir == NULL) || (indeks_keluar_terbesar == NULL))
    {
        return;
    }

    if ((daftar == NULL) || (jumlah <= 0))
    {
        *total_masuk = 0.0;
        *total_keluar = 0.0;
        *saldo_akhir = 0.0;
        *indeks_keluar_terbesar = -1;
        return;
    }

    /* Hitung total pemasukan (jenis 1) & pengeluaran (jenis 2) secara rekursif */
    *total_masuk = hitung_total_jenis_rekursif(daftar, jumlah, 1);
    *total_keluar = hitung_total_jenis_rekursif(daftar, jumlah, 2);
    *saldo_akhir = (*total_masuk) - (*total_keluar);

    /* Cari indeks transaksi pengeluaran dengan nominal terbesar (Modul 8 & 11) */
    *indeks_keluar_terbesar = -1;
    for (i = 0; i < jumlah; i++)
    {
        if ((daftar[i].jenis == 2) && (daftar[i].nominal > nominal_terbesar))
        {
            nominal_terbesar = daftar[i].nominal;
            *indeks_keluar_terbesar = i;
        }
    }
}
//Tahap 3
void tampilkan_matriks_pengeluaran(const Transaksi daftar[], int jumlah)
{
    double matriks[MAX_HARI][MAX_KATEGORI] = {{0.0}};
    double total_kolom[MAX_KATEGORI] = {0.0};
    double total_keseluruhan = 0.0;
    int ada_pengeluaran = 0;
    int i, h, k;
    char teks_angka[32];

    if ((daftar == NULL) || (jumlah <= 0))
    {
        printf("\nBelum ada transaksi untuk direkap.\n");
        return;
    }

    /* 1. Isi matriks 2D hanya dari transaksi Pengeluaran (jenis == 2) */
    for (i = 0; i < jumlah; i++)
    {
        if (daftar[i].jenis == 2)
        {
            int baris = daftar[i].tanggal.hari - 1;
            int kolom = daftar[i].kategori - 1;

            if ((baris >= 0) && (baris < MAX_HARI) &&
                (kolom >= 0) && (kolom < MAX_KATEGORI))
            {
                matriks[baris][kolom] += daftar[i].nominal;
                ada_pengeluaran = 1;
            }
        }
    }

    if (!ada_pengeluaran)
    {
        printf("\nBelum ada catatan pengeluaran untuk ditampilkan dalam matriks.\n");
        return;
    }

    /* 2. Cetak header tabel matriks 2D */
    printf("\n========================================================================================================\n");
    printf("                           REKAP PENGELUARAN MATRIKS (HARI x KATEGORI)                                  \n");
    printf("========================================================================================================\n");
    printf("%-8s %16s %16s %16s %16s %18s\n",
           "Hari", "Makan/Minum", "Transport", "Tagihan", "Lainnya", "Total Harian");
    printf("--------------------------------------------------------------------------------------------------------\n");

    /* 3. Nested loop: baris = hari (0..30), kolom = kategori (0..3) (Modul 6 & 9) */
    for (h = 0; h < MAX_HARI; h++)
    {
        double total_baris = 0.0; /* Accumulator per baris direset setiap hari */

        /* Hitung total baris dulu untuk mengecek apakah hari ke-(h+1) ada pengeluaran */
        for (k = 0; k < MAX_KATEGORI; k++)
        {
            total_baris += matriks[h][k];
        }

        /* Tampilkan hanya hari yang memiliki pengeluaran agar tabel ringkas */
        if (total_baris > 0.0)
        {
            printf("Hari %-3d ", h + 1);

            for (k = 0; k < MAX_KATEGORI; k++)
            {
                format_rupiah(matriks[h][k], teks_angka, sizeof(teks_angka));
                printf("%16s ", teks_angka);

                total_kolom[k] += matriks[h][k];
            }

            format_rupiah(total_baris, teks_angka, sizeof(teks_angka));
            printf("%18s\n", teks_angka);

            total_keseluruhan += total_baris;
        }
    }

    /* 4. Cetak baris total per kolom (per kategori) dan total keseluruhan */
    printf("--------------------------------------------------------------------------------------------------------\n");
    printf("%-8s ", "Total");
    for (k = 0; k < MAX_KATEGORI; k++)
    {
        format_rupiah(total_kolom[k], teks_angka, sizeof(teks_angka));
        printf("%16s ", teks_angka);
    }
    format_rupiah(total_keseluruhan, teks_angka, sizeof(teks_angka));
    printf("%18s\n", teks_angka);
    printf("========================================================================================================\n");
}
//Tahap 4
/* Helper lokal untuk mengubah salinan string menjadi huruf kecil semua (Modul 10) */
static void ke_huruf_kecil(const char sumber[], char tujuan[], int kapasitas)
{
    int i;
    if ((sumber == NULL) || (tujuan == NULL) || (kapasitas <= 1))
    {
        return;
    }

    for (i = 0; (sumber[i] != '\0') && (i < kapasitas - 1); i++)
    {
        tujuan[i] = (char) tolower((unsigned char) sumber[i]);
    }
    tujuan[i] = '\0';
}

void cari_transaksi_keterangan(
    const Transaksi daftar[],
    int jumlah,
    const char kata_kunci[],
    int filter_jenis
)
{
    char kunci_kecil[PANJANG_KET];
    char ket_kecil[PANJANG_KET];
    char teks_nominal[32];
    int ditemukan = 0;
    int i;

    if ((daftar == NULL) || (jumlah <= 0) || (kata_kunci == NULL))
    {
        printf("\nBelum ada data transaksi untuk dicari.\n");
        return;
    }

    ke_huruf_kecil(kata_kunci, kunci_kecil, sizeof(kunci_kecil));

    printf("\n--- HASIL PENCARIAN KATA KUNCI: \"%s\" ---\n", kata_kunci);
    for (i = 0; i < jumlah; i++)
    {
        /* Lewati data jika tidak sesuai filter (1=Masuk, 2=Keluar, 3=Campuran) */
        if ((filter_jenis != 3) && (daftar[i].jenis != filter_jenis))
        {
            continue;
        }

        ke_huruf_kecil(daftar[i].keterangan, ket_kecil, sizeof(ket_kecil));

        if (strstr(ket_kecil, kunci_kecil) != NULL)
        {
            format_rupiah(daftar[i].nominal, teks_nominal, sizeof(teks_nominal));
            printf("%d. [%s] Hari-%d | %s (%s) | %s | Rp%s\n",
                   ditemukan + 1,
                   daftar[i].kode,
                   daftar[i].tanggal,
                   (daftar[i].jenis == 1) ? "Pemasukan" : "Pengeluaran",
                   nama_kategori(daftar[i].jenis, daftar[i].kategori),
                   daftar[i].keterangan,
                   teks_nominal);
            ditemukan++;
        }
    }

    if (ditemukan == 0)
    {
        printf("Tidak ditemukan transaksi yang sesuai dengan filter dan kata kunci tersebut.\n");
    }
    else
    {
        printf("Total ditemukan: %d transaksi.\n", ditemukan);
    }
}

void urutkan_dan_tampilkan_transaksi(
    const Transaksi daftar[],
    int jumlah,
    int filter_jenis,
    int menurun
)
{
    Transaksi hasil_filter[MAX_TRANSAKSI];
    int jumlah_terfilter = 0;
    int i, j;
    Transaksi sementara;

    if ((daftar == NULL) || (jumlah <= 0))
    {
        printf("\nBelum ada data transaksi untuk diurutkan.\n");
        return;
    }

    /* 1. Salin elemen yang sesuai kategori jenis ke array sementara (Modul 8 & 12) */
    for (i = 0; i < jumlah; i++)
    {
        if ((filter_jenis == 3) || (daftar[i].jenis == filter_jenis))
        {
            hasil_filter[jumlah_terfilter] = daftar[i];
            jumlah_terfilter++;
        }
    }

    if (jumlah_terfilter == 0)
    {
        printf("\nTidak ada transaksi pada kategori jenis yang dipilih.\n");
        return;
    }

    /* 2. Urutkan array hasil_filter dengan Bubble Sort (Naik / Turun) (Modul 14) */
    for (i = 0; i < jumlah_terfilter - 1; i++)
    {
        for (j = 0; j < jumlah_terfilter - i - 1; j++)
        {
            int perlu_tukar = 0;

            if (menurun)
            {
                /* Turun (Descending): besar ke kecil */
                if (hasil_filter[j].nominal < hasil_filter[j + 1].nominal)
                {
                    perlu_tukar = 1;
                }
            }
            else
            {
                /* Naik (Ascending): kecil ke besar */
                if (hasil_filter[j].nominal > hasil_filter[j + 1].nominal)
                {
                    perlu_tukar = 1;
                }
            }

            if (perlu_tukar)
            {
                sementara = hasil_filter[j];
                hasil_filter[j] = hasil_filter[j + 1];
                hasil_filter[j + 1] = sementara;
            }
        }
    }

    /* 3. Tampilkan hasil pengurutan memakai fungsi tampilan tabel yang sudah ada */
    printf("\n--- HASIL PENGURUTAN (%s - %s) ---",
           (filter_jenis == 1) ? "PEMASUKAN" : (filter_jenis == 2 ? "PENGELUARAN" : "CAMPURAN"),
           menurun ? "TURUN / DESCENDING" : "NAIK / ASCENDING");
    tampilkan_semua_transaksi(hasil_filter, jumlah_terfilter);
}

int binary_search_kode(const Transaksi daftar[], int jumlah, const char kode_target[])
{
    int kiri = 0;
    int kanan = jumlah - 1;

    if ((daftar == NULL) || (jumlah <= 0) || (kode_target == NULL))
    {
        return -1;
    }

    /* Binary Search (syarat: array daftar sudah terurut menaik berdasarkan kode) (Modul 14) */
    while (kiri <= kanan)
    {
        int tengah = kiri + (kanan - kiri) / 2;
        int hasil_banding = strcmp(daftar[tengah].kode, kode_target);

        if (hasil_banding == 0)
        {
            return tengah;
        }
        else if (hasil_banding < 0)
        {
            kiri = tengah + 1; /* Cari di bagian kanan */
        }
        else
        {
            kanan = tengah - 1; /* Cari di bagian kiri */
        }
    }

    return -1;
}

int simpan_ke_file(const Transaksi daftar[], int jumlah, const char nama_file[])
{
    FILE *fp = NULL;
    int i;

    if ((daftar == NULL) || (nama_file == NULL) || (jumlah < 0))
    {
        return 0;
    }

    /* Buka file dalam mode tulis teks ("w") (Modul 14/15) */
    fp = fopen(nama_file, "w");
    if (fp == NULL)
    {
        return 0; /* Gagal membuka/membuat file */
    }

    for (i = 0; i < jumlah; i++)
    {
        fprintf(fp, "%s;%02d/%02d/%04d;%d;%d;%s;%.2f\n",
                daftar[i].kode,
                daftar[i].tanggal.hari,
                daftar[i].tanggal.bulan,
                daftar[i].tanggal.tahun,
                daftar[i].jenis,
                daftar[i].kategori,
                daftar[i].keterangan,
                daftar[i].nominal);
    }

    fclose(fp);
    return 1;
}

int muat_dari_file(Transaksi daftar[], int *jumlah, int kapasitas, const char nama_file[])
{
    FILE *fp = NULL;
    char baris[256];
    int jumlah_dimuat = 0;

    if ((daftar == NULL) || (jumlah == NULL) || (nama_file == NULL) || (kapasitas <= 0))
    {
        return 0;
    }

    /* Buka file dalam mode baca teks ("r") */
    fp = fopen(nama_file, "r");
    if (fp == NULL)
    {
        return 0; /* File belum ada atau gagal dibuka */
    }

    while ((fgets(baris, sizeof(baris), fp) != NULL) && (jumlah_dimuat < kapasitas))
    {
        Transaksi temp;

        /* Hapus karakter newline (\r atau \n) di akhir baris */
        baris[strcspn(baris, "\r\n")] = '\0';
        if (baris[0] == '\0')
        {
            continue; /* Lewati baris kosong */
        }

        /* Parsing 6 atribut dipisah titik koma (;) memakai scanset %[^;] */
        if (sscanf(baris, "%15[^;];%d/%d/%d;%d;%d;%63[^;];%lf",
           temp.kode,
           &temp.tanggal.hari,
           &temp.tanggal.bulan,
           &temp.tanggal.tahun,
           &temp.jenis,
           &temp.kategori,
           temp.keterangan,
           &temp.nominal) == 8 && tanggal_valid(temp.tanggal))
        {
            daftar[jumlah_dimuat] = temp;
            jumlah_dimuat++;
        }
    }

    fclose(fp);
    *jumlah = jumlah_dimuat;
    return 1;
}