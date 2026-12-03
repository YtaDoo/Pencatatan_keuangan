/* Aktifkan Visual Styles modern Windows 10/11 tanpa file manifest eksternal */
#pragma comment(linker,"\"/manifestdependency:type='win32' \
name='Microsoft.Windows.Common-Controls' version='6.0.0.0' \
processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_TRANSAKSI 100

/* ID Kontrol UI */
#define ID_EDIT_KODE        101
#define ID_EDIT_TANGGAL     102
#define ID_COMBO_JENIS      103
#define ID_COMBO_KAT        104
#define ID_EDIT_KET         105
#define ID_EDIT_NOMINAL     106
#define ID_BTN_TAMBAH       107
#define ID_BTN_UPDATE       108
#define ID_BTN_HAPUS        109
#define ID_BTN_SORT_NAIK    110
#define ID_BTN_SORT_TURUN   111
#define ID_EDIT_CARI        112
#define ID_COMBO_FILTER     113
#define ID_LISTVIEW_DATA    115
#define ID_BTN_MATRIKS      116
#define ID_BTN_BUKA_FILE    117
#define ID_BTN_SIMPAN_KE    118
#define ID_BTN_EKSPOR_CSV   119

typedef struct
{
    int hari;   /* 1 - 31 */
    int bulan;  /* 1 - 12 */
    int tahun;  /* 2000 - 2100 */
} Tanggal;

typedef struct
{
    char kode[16];
    Tanggal tanggal;    /* Nested struct */
    int jenis;
    int kategori;
    char keterangan[64];
    double nominal;
} Transaksi;

static Transaksi daftar[MAX_TRANSAKSI];
static int indeks_tampil[MAX_TRANSAKSI];
static int jumlah_transaksi = 0;
static char file_aktif[MAX_PATH] = "data_keuangan.txt";

/* Handle Kontrol & Brush Warna */
static HWND hBanner, hEditKode, hEditTanggal, hComboJenis, hComboKat, hEditKet, hEditNominal;
static HWND hEditCari, hComboFilter, hListView;
static HWND hValMasuk, hValKeluar, hValSaldo;
static HWND hHintTanggal, hHintNominal;
static HBRUSH hBrushBg, hBrushHeader, hBrushCardMasuk, hBrushCardKeluar, hBrushCardSaldo, hBrushPutih;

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

const char *nama_kategori(int jenis, int kategori)
{
    if (jenis == 1)
    {
        return (kategori == 1) ? "Utama" : "Sekunder";
    }
    switch (kategori)
    {
        case 1: return "Makan/Minum";
        case 2: return "Transport";
        case 3: return "Tagihan";
        case 4: return "Lainnya";
        default: return "Lainnya";
    }
}

void format_rupiah(double nilai, char hasil[], int kapasitas)
{
    char sementara[64];
    long long bulat;
    int negatif = 0, panjang, i, hitung_digit = 0, pos = 0;

    if (nilai < 0.0)
    {
        negatif = 1;
        nilai = -nilai;
    }
    bulat = (long long)(nilai + 0.5);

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
    if (negatif)
    {
        sementara[pos++] = '-';
    }

    panjang = pos;
    if (panjang + 1 >= kapasitas)
    {
        snprintf(hasil, kapasitas, "%.0f", negatif ? -nilai : nilai);
        return;
    }
    for (i = 0; i < panjang; i++)
    {
        hasil[i] = sementara[panjang - 1 - i];
    }
    hasil[panjang] = '\0';
}

static int mengandung_kata_kunci(const char teks[], const char kunci[])
{
    char t_kecil[128], k_kecil[128];
    int i;
    if (kunci[0] == '\0')
    {
        return 1;
    }
    for (i = 0; teks[i] != '\0' && i < 127; i++)
    {
        t_kecil[i] = (char)tolower((unsigned char)teks[i]);
    }
    t_kecil[i] = '\0';

    for (i = 0; kunci[i] != '\0' && i < 127; i++)
    {
        k_kecil[i] = (char)tolower((unsigned char)kunci[i]);
    }
    k_kecil[i] = '\0';

    return (strstr(t_kecil, k_kecil) != NULL);
}

void perbarui_judul_banner(void)
{
    const char *nama_saja = strrchr(file_aktif, '\\');
    char judul[320];
    nama_saja = (nama_saja != NULL) ? (nama_saja + 1) : file_aktif;
    snprintf(judul, sizeof(judul), "   PENCATAT KEUANGAN HARIAN   [File Aktif: %s]", nama_saja);
    SetWindowText(hBanner, judul);
}

int muat_data(const char nama_file[])
{
    FILE *fp = fopen(nama_file, "r");
    char baris[256];
    jumlah_transaksi = 0;
    if (fp == NULL)
    {
        return 0;
    }
    while (fgets(baris, sizeof(baris), fp) != NULL && jumlah_transaksi < MAX_TRANSAKSI)
    {
        Transaksi temp;
        baris[strcspn(baris, "\r\n")] = '\0';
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
            daftar[jumlah_transaksi++] = temp;
        }
    }
    fclose(fp);
    return 1;
}

int simpan_data(const char nama_file[])
{
    FILE *fp = fopen(nama_file, "w");
    int i;
    if (fp == NULL)
    {
        return 0;
    }
    for (i = 0; i < jumlah_transaksi; i++)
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

int ekspor_ke_csv(const char nama_file[])
{
    FILE *fp = fopen(nama_file, "w");
    int i;
    double tot_masuk = 0.0, tot_keluar = 0.0;

    if (fp == NULL)
    {
        return 0;
    }

    /* Header kolom standar Excel Indonesia (pemisah titik koma ;) */
    fprintf(fp, "No;Kode;Tanggal;Jenis;Kategori;Keterangan;Nominal\n");

    for (i = 0; i < jumlah_transaksi; i++)
    {
        fprintf(fp, "%d;%s;%02d/%02d/%04d;%s;%s;\"%s\";%.2f\n",
                i + 1,
                daftar[i].kode,
                daftar[i].tanggal.hari,
                daftar[i].tanggal.bulan,
                daftar[i].tanggal.tahun,
                (daftar[i].jenis == 1) ? "Pemasukan" : "Pengeluaran",
                nama_kategori(daftar[i].jenis, daftar[i].kategori),
                daftar[i].keterangan,
                daftar[i].nominal);

        if (daftar[i].jenis == 1) tot_masuk += daftar[i].nominal;
        else tot_keluar += daftar[i].nominal;
    }

    fprintf(fp, "\n;;;;;Total Pemasukan;%.2f\n", tot_masuk);
    fprintf(fp, ";;;;;Total Pengeluaran;%.2f\n", tot_keluar);
    fprintf(fp, ";;;;;Saldo Akhir;%.2f\n", tot_masuk - tot_keluar);

    fclose(fp);
    return 1;
}

void isi_opsi_kategori(int jenis)
{
    SendMessage(hComboKat, CB_RESETCONTENT, 0, 0);
    if (jenis == 1)
    {
        SendMessage(hComboKat, CB_ADDSTRING, 0, (LPARAM)"1 - Utama");
        SendMessage(hComboKat, CB_ADDSTRING, 0, (LPARAM)"2 - Sekunder");
    }
    else
    {
        SendMessage(hComboKat, CB_ADDSTRING, 0, (LPARAM)"1 - Makan/Minum");
        SendMessage(hComboKat, CB_ADDSTRING, 0, (LPARAM)"2 - Transport");
        SendMessage(hComboKat, CB_ADDSTRING, 0, (LPARAM)"3 - Tagihan");
        SendMessage(hComboKat, CB_ADDSTRING, 0, (LPARAM)"4 - Lainnya");
    }
    SendMessage(hComboKat, CB_SETCURSEL, 0, 0);
}

void perbarui_tampilan(void)
{
    int i, baris_lv = 0;
    double total_masuk = 0.0, total_keluar = 0.0;
    char teks_nom[32], teks_masuk[32], teks_keluar[32], teks_saldo[32];
    char lbl_masuk[48], lbl_keluar[48], lbl_saldo[48];
    char kata_kunci[64];
    int filter_idx = (int)SendMessage(hComboFilter, CB_GETCURSEL, 0, 0);

    GetWindowText(hEditCari, kata_kunci, sizeof(kata_kunci));
    ListView_DeleteAllItems(hListView);

    for (i = 0; i < jumlah_transaksi; i++)
    {
        if (daftar[i].jenis == 1)
        {
            total_masuk += daftar[i].nominal;
        }
        else
        {
            total_keluar += daftar[i].nominal;
        }

        char buf_tgl[16];
        snprintf(buf_tgl, sizeof(buf_tgl), "%02d/%02d/%04d",
                 daftar[i].tanggal.hari, daftar[i].tanggal.bulan, daftar[i].tanggal.tahun);

        if (filter_idx == 1 && daftar[i].jenis != 1) continue;
        if (filter_idx == 2 && daftar[i].jenis != 2) continue;
        if (!mengandung_kata_kunci(daftar[i].keterangan, kata_kunci) &&
            !mengandung_kata_kunci(daftar[i].kode, kata_kunci) &&
            !mengandung_kata_kunci(buf_tgl, kata_kunci))
        {
            continue;
        }

        LVITEM lvi = {0};
        char buf_rp[40];

        lvi.mask = LVIF_TEXT;
        lvi.iItem = baris_lv;
        lvi.pszText = daftar[i].kode;
        ListView_InsertItem(hListView, &lvi);

        ListView_SetItemText(hListView, baris_lv, 1, buf_tgl);
        ListView_SetItemText(hListView, baris_lv, 2, (daftar[i].jenis == 1) ? "Pemasukan" : "Pengeluaran");
        ListView_SetItemText(hListView, baris_lv, 3, (char *)nama_kategori(daftar[i].jenis, daftar[i].kategori));
        ListView_SetItemText(hListView, baris_lv, 4, daftar[i].keterangan);

        format_rupiah(daftar[i].nominal, teks_nom, sizeof(teks_nom));
        snprintf(buf_rp, sizeof(buf_rp), "Rp %s", teks_nom);
        ListView_SetItemText(hListView, baris_lv, 5, buf_rp);

        indeks_tampil[baris_lv] = i;
        baris_lv++;
    }

    format_rupiah(total_masuk, teks_masuk, sizeof(teks_masuk));
    format_rupiah(total_keluar, teks_keluar, sizeof(teks_keluar));
    format_rupiah(total_masuk - total_keluar, teks_saldo, sizeof(teks_saldo));

    snprintf(lbl_masuk, sizeof(lbl_masuk), "Rp %s", teks_masuk);
    snprintf(lbl_keluar, sizeof(lbl_keluar), "Rp %s", teks_keluar);
    snprintf(lbl_saldo, sizeof(lbl_saldo), "Rp %s", teks_saldo);

    SetWindowText(hValMasuk, lbl_masuk);
    SetWindowText(hValKeluar, lbl_keluar);
    SetWindowText(hValSaldo, lbl_saldo);
    perbarui_judul_banner();
}

void urutkan_nominal(int menurun)
{
    int i, j;
    for (i = 0; i < jumlah_transaksi - 1; i++)
    {
        for (j = 0; j < jumlah_transaksi - i - 1; j++)
        {
            int tukar = menurun ? (daftar[j].nominal < daftar[j + 1].nominal)
                                : (daftar[j].nominal > daftar[j + 1].nominal);
            if (tukar)
            {
                Transaksi tmp = daftar[j];
                daftar[j] = daftar[j + 1];
                daftar[j + 1] = tmp;
            }
        }
    }
    simpan_data(file_aktif);
    perbarui_tampilan();
}

void tampilkan_popup_matriks(HWND hwnd)
{
    double tot_kat[4] = {0.0};
    char b0[32], b1[32], b2[32], b3[32], pesan[512];
    int i;

    for (i = 0; i < jumlah_transaksi; i++)
    {
        if (daftar[i].jenis == 2 && daftar[i].kategori >= 1 && daftar[i].kategori <= 4)
        {
            tot_kat[daftar[i].kategori - 1] += daftar[i].nominal;
        }
    }
    format_rupiah(tot_kat[0], b0, sizeof(b0));
    format_rupiah(tot_kat[1], b1, sizeof(b1));
    format_rupiah(tot_kat[2], b2, sizeof(b2));
    format_rupiah(tot_kat[3], b3, sizeof(b3));

    snprintf(pesan, sizeof(pesan),
             "RINGKASAN PENGELUARAN PER KATEGORI:\n\n"
             "1. Makan / Minum  :  Rp %s\n"
             "2. Transport      :  Rp %s\n"
             "3. Tagihan        :  Rp %s\n"
             "4. Lainnya        :  Rp %s",
             b0, b1, b2, b3);
    MessageBox(hwnd, pesan, "Rekap Kategori Pengeluaran", MB_ICONINFORMATION);
}

void tambah_kolom_listview(HWND hLV, int indeks, const char *judul, int lebar, int rata)
{
    LVCOLUMN lvc = {0};
    lvc.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
    lvc.pszText = (char *)judul;
    lvc.cx = lebar;
    lvc.fmt = rata;
    ListView_InsertColumn(hLV, indeks, &lvc);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CREATE:
        {
            HFONT hFontTitle = CreateFont(20, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                          DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                          CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
            HFONT hFontCardVal = CreateFont(20, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
            HFONT hFontBold = CreateFont(15, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                         DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                         CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
            HFONT hFont = CreateFont(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                     DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                     CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
            HFONT hFontHint = CreateFont(12, 0, 0, 0, FW_NORMAL, TRUE, FALSE, FALSE,
                                         DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                         CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

            /* Header Atas Gelap Modern + Tombol File & Ekspor CSV */
            hBanner = CreateWindow("STATIC", "   PENCATAT KEUANGAN HARIAN", WS_VISIBLE | WS_CHILD | SS_CENTERIMAGE,
                                   0, 0, 505, 52, hwnd, NULL, NULL, NULL);
            SendMessage(hBanner, WM_SETFONT, (WPARAM)hFontTitle, TRUE);

            HWND btnBukaFile  = CreateWindow("BUTTON", "Buka File...", WS_VISIBLE | WS_CHILD,
                                             512, 12, 92, 28, hwnd, (HMENU)ID_BTN_BUKA_FILE, NULL, NULL);
            HWND btnSimpanKe  = CreateWindow("BUTTON", "Simpan Ke...", WS_VISIBLE | WS_CHILD,
                                             610, 12, 96, 28, hwnd, (HMENU)ID_BTN_SIMPAN_KE, NULL, NULL);
            HWND btnEksporCsv = CreateWindow("BUTTON", "Ekspor Excel", WS_VISIBLE | WS_CHILD,
                                             712, 12, 113, 28, hwnd, (HMENU)ID_BTN_EKSPOR_CSV, NULL, NULL);

            /* 3 Kartu Dashboard Statistik */
            HWND c1Lbl = CreateWindow("STATIC", "TOTAL PEMASUKAN", WS_VISIBLE | WS_CHILD | SS_CENTER, 20, 68, 255, 22, hwnd, NULL, NULL, NULL);
            hValMasuk  = CreateWindow("STATIC", "Rp 0", WS_VISIBLE | WS_CHILD | SS_CENTER, 20, 90, 255, 34, hwnd, NULL, NULL, NULL);

            HWND c2Lbl = CreateWindow("STATIC", "TOTAL PENGELUARAN", WS_VISIBLE | WS_CHILD | SS_CENTER, 295, 68, 255, 22, hwnd, NULL, NULL, NULL);
            hValKeluar = CreateWindow("STATIC", "Rp 0", WS_VISIBLE | WS_CHILD | SS_CENTER, 295, 90, 255, 34, hwnd, NULL, NULL, NULL);

            HWND c3Lbl = CreateWindow("STATIC", "SALDO AKHIR", WS_VISIBLE | WS_CHILD | SS_CENTER, 570, 68, 255, 22, hwnd, NULL, NULL, NULL);
            hValSaldo  = CreateWindow("STATIC", "Rp 0", WS_VISIBLE | WS_CHILD | SS_CENTER, 570, 90, 255, 34, hwnd, NULL, NULL, NULL);

            SendMessage(c1Lbl, WM_SETFONT, (WPARAM)hFontBold, TRUE);
            SendMessage(c2Lbl, WM_SETFONT, (WPARAM)hFontBold, TRUE);
            SendMessage(c3Lbl, WM_SETFONT, (WPARAM)hFontBold, TRUE);
            SendMessage(hValMasuk, WM_SETFONT, (WPARAM)hFontCardVal, TRUE);
            SendMessage(hValKeluar, WM_SETFONT, (WPARAM)hFontCardVal, TRUE);
            SendMessage(hValSaldo, WM_SETFONT, (WPARAM)hFontCardVal, TRUE);

            /* GroupBox Form Input Transaksi */
            HWND grpInput = CreateWindow("BUTTON", " Tambah / Perbarui Transaksi ", WS_VISIBLE | WS_CHILD | BS_GROUPBOX,
                                         20, 138, 805, 114, hwnd, NULL, NULL, NULL);
            SendMessage(grpInput, WM_SETFONT, (WPARAM)hFontBold, TRUE);

            HWND l1 = CreateWindow("STATIC", "Kode:", WS_VISIBLE | WS_CHILD, 35, 165, 42, 22, hwnd, NULL, NULL, NULL);
            hEditKode = CreateWindow("EDIT", "TRX02", WS_VISIBLE | WS_CHILD | WS_BORDER, 80, 162, 72, 25, hwnd, (HMENU)ID_EDIT_KODE, NULL, NULL);

            HWND l2 = CreateWindow("STATIC", "Tanggal:", WS_VISIBLE | WS_CHILD, 162, 165, 58, 22, hwnd, NULL, NULL, NULL);
            hEditTanggal = CreateWindow("EDIT", "03/12/2026", WS_VISIBLE | WS_CHILD | WS_BORDER, 222, 162, 92, 25, hwnd, (HMENU)ID_EDIT_TANGGAL, NULL, NULL);

            hHintTanggal = CreateWindow("STATIC", "*Format: DD/MM/YYYY", WS_VISIBLE | WS_CHILD,
                                        222, 188, 125, 16, hwnd, NULL, NULL, NULL);
            SendMessage(hHintTanggal, WM_SETFONT, (WPARAM)hFontHint, TRUE);

            HWND l3 = CreateWindow("STATIC", "Jenis:", WS_VISIBLE | WS_CHILD, 325, 165, 40, 22, hwnd, NULL, NULL, NULL);
            hComboJenis = CreateWindow("COMBOBOX", "", WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST, 368, 162, 125, 100, hwnd, (HMENU)ID_COMBO_JENIS, NULL, NULL);
            SendMessage(hComboJenis, CB_ADDSTRING, 0, (LPARAM)"1 - Pemasukan");
            SendMessage(hComboJenis, CB_ADDSTRING, 0, (LPARAM)"2 - Pengeluaran");
            SendMessage(hComboJenis, CB_SETCURSEL, 1, 0);

            HWND l4 = CreateWindow("STATIC", "Kategori:", WS_VISIBLE | WS_CHILD, 502, 165, 60, 22, hwnd, NULL, NULL, NULL);
            hComboKat = CreateWindow("COMBOBOX", "", WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST, 564, 162, 126, 140, hwnd, (HMENU)ID_COMBO_KAT, NULL, NULL);
            isi_opsi_kategori(2);

            HWND btnTambah = CreateWindow("BUTTON", "+ Simpan Data", WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
                                          702, 161, 110, 27, hwnd, (HMENU)ID_BTN_TAMBAH, NULL, NULL);

            HWND l5 = CreateWindow("STATIC", "Keterangan:", WS_VISIBLE | WS_CHILD, 35, 211, 80, 22, hwnd, NULL, NULL, NULL);
            hEditKet = CreateWindow("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER, 118, 208, 337, 25, hwnd, (HMENU)ID_EDIT_KET, NULL, NULL);

            HWND l6 = CreateWindow("STATIC", "Nominal (Rp):", WS_VISIBLE | WS_CHILD, 470, 211, 90, 22, hwnd, NULL, NULL, NULL);
            hEditNominal = CreateWindow("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_NUMBER, 562, 208, 128, 25, hwnd, (HMENU)ID_EDIT_NOMINAL, NULL, NULL);

            HWND btnUpdate = CreateWindow("BUTTON", "Ubah Nominal", WS_VISIBLE | WS_CHILD,
                                          702, 207, 110, 27, hwnd, (HMENU)ID_BTN_UPDATE, NULL, NULL);

            hHintNominal = CreateWindow("STATIC", "*Contoh: 50000 (tanpa titik)", WS_VISIBLE | WS_CHILD,
                                        562, 234, 155, 16, hwnd, NULL, NULL, NULL);
            SendMessage(hHintNominal, WM_SETFONT, (WPARAM)hFontHint, TRUE);

            /* Placeholder samar di dalam kotak input */
            SendMessageW(hEditTanggal, EM_SETCUEBANNER, FALSE, (LPARAM)L"DD/MM/YYYY");
            SendMessageW(hEditKet, EM_SETCUEBANNER, FALSE, (LPARAM)L"Contoh: Makan siang / Gaji");
            SendMessageW(hEditNominal, EM_SETCUEBANNER, FALSE, (LPARAM)L"Contoh: 25000");

            /* Toolbar Pencarian, Filter, Sorting & Aksi */
            HWND lCari = CreateWindow("STATIC", "Cari:", WS_VISIBLE | WS_CHILD, 20, 268, 35, 22, hwnd, NULL, NULL, NULL);
            hEditCari = CreateWindow("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER, 58, 265, 160, 25, hwnd, (HMENU)ID_EDIT_CARI, NULL, NULL);
            SendMessageW(hEditCari, EM_SETCUEBANNER, FALSE, (LPARAM)L"Ketik kata kunci / tgl...");

            hComboFilter = CreateWindow("COMBOBOX", "", WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST, 226, 265, 130, 120, hwnd, (HMENU)ID_COMBO_FILTER, NULL, NULL);
            SendMessage(hComboFilter, CB_ADDSTRING, 0, (LPARAM)"Semua Jenis");
            SendMessage(hComboFilter, CB_ADDSTRING, 0, (LPARAM)"Pemasukan");
            SendMessage(hComboFilter, CB_ADDSTRING, 0, (LPARAM)"Pengeluaran");
            SendMessage(hComboFilter, CB_SETCURSEL, 0, 0);

            HWND btnNaik    = CreateWindow("BUTTON", "Urut Naik", WS_VISIBLE | WS_CHILD, 366, 264, 88, 27, hwnd, (HMENU)ID_BTN_SORT_NAIK, NULL, NULL);
            HWND btnTurun   = CreateWindow("BUTTON", "Urut Turun", WS_VISIBLE | WS_CHILD, 460, 264, 92, 27, hwnd, (HMENU)ID_BTN_SORT_TURUN, NULL, NULL);
            HWND btnMatriks = CreateWindow("BUTTON", "Rekap Kategori", WS_VISIBLE | WS_CHILD, 558, 264, 112, 27, hwnd, (HMENU)ID_BTN_MATRIKS, NULL, NULL);
            HWND btnHapus   = CreateWindow("BUTTON", "Hapus Baris", WS_VISIBLE | WS_CHILD, 725, 264, 100, 27, hwnd, (HMENU)ID_BTN_HAPUS, NULL, NULL);

            /* Tabel Modern (SysListView32) */
            hListView = CreateWindowEx(WS_EX_CLIENTEDGE, WC_LISTVIEW, "",
                                       WS_VISIBLE | WS_CHILD | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                                       20, 302, 805, 260, hwnd, (HMENU)ID_LISTVIEW_DATA, NULL, NULL);
            ListView_SetExtendedListViewStyle(hListView, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);

            tambah_kolom_listview(hListView, 0, "Kode", 85, LVCFMT_LEFT);
            tambah_kolom_listview(hListView, 1, "Tanggal", 100, LVCFMT_CENTER);
            tambah_kolom_listview(hListView, 2, "Jenis", 105, LVCFMT_LEFT);
            tambah_kolom_listview(hListView, 3, "Kategori", 115, LVCFMT_LEFT);
            tambah_kolom_listview(hListView, 4, "Keterangan", 245, LVCFMT_LEFT);
            tambah_kolom_listview(hListView, 5, "Nominal", 145, LVCFMT_RIGHT);

            /* Terapkan Font Modern Segoe UI ke Seluruh Kontrol */
            HWND semua_kontrol[] = {
                btnBukaFile, btnSimpanKe, btnEksporCsv,
                l1, l2, l3, l4, l5, l6, lCari,
                hEditKode, hEditTanggal, hComboJenis, hComboKat, hEditKet, hEditNominal,
                hEditCari, hComboFilter, btnTambah, btnUpdate, btnNaik, btnTurun, btnMatriks, btnHapus, hListView
            };
            for (int k = 0; k < (int)(sizeof(semua_kontrol) / sizeof(semua_kontrol[0])); k++)
            {
                SendMessage(semua_kontrol[k], WM_SETFONT, (WPARAM)hFont, TRUE);
            }

            muat_data(file_aktif);
            perbarui_tampilan();
            break;
        }

        case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT rectTop = {0, 0, 860, 52};
            FillRect(hdc, &rectTop, hBrushHeader);
            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_CTLCOLORSTATIC:
        {
            HDC hdc = (HDC)wParam;
            HWND hCtrl = (HWND)lParam;
            char teks[64];
            GetWindowText(hCtrl, teks, sizeof(teks));

            if (hCtrl == hBanner)
            {
                SetTextColor(hdc, RGB(255, 255, 255));
                SetBkColor(hdc, RGB(30, 41, 59));
                return (LRESULT)hBrushHeader;
            }
            if (hCtrl == hValMasuk || strstr(teks, "TOTAL PEMASUKAN") != NULL)
            {
                SetTextColor(hdc, RGB(22, 101, 52));
                SetBkColor(hdc, RGB(220, 252, 231));
                return (LRESULT)hBrushCardMasuk;
            }
            if (hCtrl == hValKeluar || strstr(teks, "TOTAL PENGELUARAN") != NULL)
            {
                SetTextColor(hdc, RGB(153, 27, 27));
                SetBkColor(hdc, RGB(254, 226, 226));
                return (LRESULT)hBrushCardKeluar;
            }
            if (hCtrl == hValSaldo || strstr(teks, "SALDO AKHIR") != NULL)
            {
                SetTextColor(hdc, RGB(30, 64, 175));
                SetBkColor(hdc, RGB(219, 234, 254));
                return (LRESULT)hBrushCardSaldo;
            }
            if (hCtrl == hHintTanggal || hCtrl == hHintNominal)
            {
                SetBkMode(hdc, TRANSPARENT);
                SetTextColor(hdc, RGB(100, 116, 139));
                return (LRESULT)hBrushBg;
            }
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(51, 65, 85));
            return (LRESULT)hBrushBg;
        }

        case WM_COMMAND:
        {
            int id = LOWORD(wParam);
            int event = HIWORD(wParam);

            if (id == ID_COMBO_JENIS && event == CBN_SELCHANGE)
            {
                int sel = (int)SendMessage(hComboJenis, CB_GETCURSEL, 0, 0);
                isi_opsi_kategori(sel + 1);
            }
            else if ((id == ID_EDIT_CARI && event == EN_CHANGE) ||
                     (id == ID_COMBO_FILTER && event == CBN_SELCHANGE))
            {
                perbarui_tampilan();
            }
            else if (id == ID_BTN_BUKA_FILE)
            {
                OPENFILENAME ofn = {0};
                char path_pilih[MAX_PATH] = "";
                ofn.lStructSize = sizeof(ofn);
                ofn.hwndOwner = hwnd;
                ofn.lpstrFilter = "File Data Keuangan (*.txt)\0*.txt\0Semua File (*.*)\0*.*\0";
                ofn.lpstrFile = path_pilih;
                ofn.nMaxFile = MAX_PATH;
                ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

                if (GetOpenFileName(&ofn))
                {
                    strncpy(file_aktif, path_pilih, MAX_PATH - 1);
                    file_aktif[MAX_PATH - 1] = '\0';
                    muat_data(file_aktif);
                    perbarui_tampilan();
                }
            }
            else if (id == ID_BTN_SIMPAN_KE)
            {
                OPENFILENAME ofn = {0};
                char path_simpan[MAX_PATH] = "keuangan_baru.txt";
                ofn.lStructSize = sizeof(ofn);
                ofn.hwndOwner = hwnd;
                ofn.lpstrFilter = "File Data Keuangan (*.txt)\0*.txt\0";
                ofn.lpstrFile = path_simpan;
                ofn.nMaxFile = MAX_PATH;
                ofn.lpstrDefExt = "txt";
                ofn.Flags = OFN_OVERWRITEPROMPT;

                if (GetSaveFileName(&ofn))
                {
                    strncpy(file_aktif, path_simpan, MAX_PATH - 1);
                    file_aktif[MAX_PATH - 1] = '\0';
                    if (simpan_data(file_aktif))
                    {
                        perbarui_tampilan();
                        MessageBox(hwnd, "Data berhasil disimpan ke berkas baru!", "Simpan Ke", MB_ICONINFORMATION);
                    }
                }
            }
            else if (id == ID_BTN_EKSPOR_CSV)
            {
                OPENFILENAME ofn = {0};
                char path_csv[MAX_PATH] = "laporan_keuangan.csv";
                ofn.lStructSize = sizeof(ofn);
                ofn.hwndOwner = hwnd;
                ofn.lpstrFilter = "File Excel CSV (*.csv)\0*.csv\0";
                ofn.lpstrFile = path_csv;
                ofn.nMaxFile = MAX_PATH;
                ofn.lpstrDefExt = "csv";
                ofn.Flags = OFN_OVERWRITEPROMPT;

                if (GetSaveFileName(&ofn))
                {
                    if (ekspor_ke_csv(path_csv))
                    {
                        MessageBox(hwnd, "Laporan berhasil diekspor ke format Excel (.csv)!", "Ekspor Excel", MB_ICONINFORMATION);
                    }
                    else
                    {
                        MessageBox(hwnd, "Gagal mengekspor file CSV. Pastikan file tidak sedang terbuka di Excel.", "Gagal Ekspor", MB_ICONERROR);
                    }
                }
            }
            else if (id == ID_BTN_TAMBAH)
            {
                Transaksi baru = {0};
                char buf_tgl[24], buf_nom[32];
                int i;

                GetWindowText(hEditKode, baru.kode, sizeof(baru.kode));
                GetWindowText(hEditTanggal, buf_tgl, sizeof(buf_tgl));
                GetWindowText(hEditKet, baru.keterangan, sizeof(baru.keterangan));
                GetWindowText(hEditNominal, buf_nom, sizeof(buf_nom));

                baru.jenis = (int)SendMessage(hComboJenis, CB_GETCURSEL, 0, 0) + 1;
                baru.kategori = (int)SendMessage(hComboKat, CB_GETCURSEL, 0, 0) + 1;
                baru.nominal = atof(buf_nom);

                if (sscanf(buf_tgl, "%d/%d/%d", &baru.tanggal.hari, &baru.tanggal.bulan, &baru.tanggal.tahun) != 3 ||
                    !tanggal_valid(baru.tanggal))
                {
                    MessageBox(hwnd, "Format atau tanggal kalender tidak valid! Gunakan DD/MM/YYYY (contoh: 03/12/2026).", "Validasi Tanggal", MB_ICONWARNING);
                    break;
                }

                if (strlen(baru.kode) == 0 || strlen(baru.keterangan) == 0 || baru.nominal <= 0.0)
                {
                    MessageBox(hwnd, "Pastikan Kode, Keterangan, dan Nominal (> 0) terisi valid!", "Validasi Input", MB_ICONWARNING);
                    break;
                }

                for (i = 0; i < jumlah_transaksi; i++)
                {
                    if (strcmp(daftar[i].kode, baru.kode) == 0)
                    {
                        MessageBox(hwnd, "Kode transaksi sudah terdaftar! Gunakan kode unik lain.", "Kode Duplikat", MB_ICONWARNING);
                        return 0;
                    }
                }

                if (jumlah_transaksi < MAX_TRANSAKSI)
                {
                    daftar[jumlah_transaksi++] = baru;
                    simpan_data(file_aktif);
                    perbarui_tampilan();
                    SetWindowText(hEditKet, "");
                    SetWindowText(hEditNominal, "");
                }
            }
            else if (id == ID_BTN_UPDATE)
            {
                int sel = ListView_GetNextItem(hListView, -1, LVNI_SELECTED);
                char buf_nom[32];
                double nom_baru;

                if (sel == -1)
                {
                    MessageBox(hwnd, "Klik satu baris transaksi di tabel terlebih dahulu, isi Nominal baru, lalu klik 'Ubah Nominal'.", "Petunjuk Ubah", MB_ICONINFORMATION);
                    break;
                }
                GetWindowText(hEditNominal, buf_nom, sizeof(buf_nom));
                nom_baru = atof(buf_nom);
                if (nom_baru <= 0.0)
                {
                    MessageBox(hwnd, "Masukkan angka Nominal baru (> 0) pada kolom Nominal di atas.", "Validasi Nominal", MB_ICONWARNING);
                    break;
                }
                daftar[indeks_tampil[sel]].nominal = nom_baru;
                simpan_data(file_aktif);
                perbarui_tampilan();
                SetWindowText(hEditNominal, "");
            }
            else if (id == ID_BTN_HAPUS)
            {
                int sel = ListView_GetNextItem(hListView, -1, LVNI_SELECTED);
                int idx_asli, i;
                if (sel == -1)
                {
                    MessageBox(hwnd, "Pilih baris transaksi di tabel yang ingin dihapus.", "Info", MB_ICONINFORMATION);
                    break;
                }
                idx_asli = indeks_tampil[sel];
                for (i = idx_asli; i < jumlah_transaksi - 1; i++)
                {
                    daftar[i] = daftar[i + 1];
                }
                jumlah_transaksi--;
                simpan_data(file_aktif);
                perbarui_tampilan();
            }
            else if (id == ID_BTN_SORT_NAIK)
            {
                urutkan_nominal(0);
            }
            else if (id == ID_BTN_SORT_TURUN)
            {
                urutkan_nominal(1);
            }
            else if (id == ID_BTN_MATRIKS)
            {
                tampilkan_popup_matriks(hwnd);
            }
            break;
        }

        case WM_DESTROY:
            DeleteObject(hBrushBg);
            DeleteObject(hBrushHeader);
            DeleteObject(hBrushCardMasuk);
            DeleteObject(hBrushCardKeluar);
            DeleteObject(hBrushCardSaldo);
            DeleteObject(hBrushPutih);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    const char CLASS_NAME[] = "PencatatKeuanganModernGUI";
    WNDCLASS wc = {0};
    HWND hwnd;
    MSG msg = {0};
    INITCOMMONCONTROLSEX icex = {sizeof(INITCOMMONCONTROLSEX), ICC_LISTVIEW_CLASSES};

    (void)hPrevInstance;
    (void)lpCmdLine;

    InitCommonControlsEx(&icex);

    hBrushBg         = CreateSolidBrush(RGB(241, 245, 249));
    hBrushHeader     = CreateSolidBrush(RGB(30, 41, 59));
    hBrushCardMasuk  = CreateSolidBrush(RGB(220, 252, 231));
    hBrushCardKeluar = CreateSolidBrush(RGB(254, 226, 226));
    hBrushCardSaldo  = CreateSolidBrush(RGB(219, 234, 254));
    hBrushPutih      = CreateSolidBrush(RGB(255, 255, 255));

    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hbrBackground = hBrushBg;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);

    RegisterClass(&wc);

    hwnd = CreateWindowEx(
        0, CLASS_NAME, "Aplikasi Pencatat Keuangan Harian",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 860, 616,
        NULL, NULL, hInstance, NULL
    );

    if (hwnd == NULL)
    {
        return 0;
    }

    ShowWindow(hwnd, nCmdShow);

    while (GetMessage(&msg, NULL, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}