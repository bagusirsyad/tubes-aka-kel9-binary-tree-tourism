// ============================================================
// Tugas Besar Analisis Kompleksitas Algoritma 2026/2027
// Topik : Traversal Pohon Biner (Preorder/Inorder/Postorder)
// Kasus : Menelusuri BST hasil pengindeksan destinasi wisata untuk
//         menghasilkan daftar destinasi terurut berdasarkan jumlah kunjungan
// Versi : ITERATIF (stack eksplisit)  -> O(n)
// Kompilasi: g++ -O2 -std=c++17 bst_iteratif.cpp -o bst_iteratif
// ============================================================
#include <iostream>
#include <vector>
#include <stack>
#include <string>
#include <random>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <algorithm>
using namespace std;

// ---------------- Data & struktur BST ----------------
struct Destinasi {
    string nama;
    long long kunjungan;
};

struct Node {
    Destinasi d;
    Node *kiri, *kanan;
    explicit Node(const Destinasi &x) : d(x), kiri(nullptr), kanan(nullptr) {}
};

// Kunci BST: jumlah kunjungan (jika sama, dibandingkan nama)
bool lebihKecil(const Destinasi &a, const Destinasi &b) {
    if (a.kunjungan != b.kunjungan) return a.kunjungan < b.kunjungan;
    return a.nama < b.nama;
}

// Pembuatan pohon (insert) dibuat iteratif agar tidak mempengaruhi
// pengukuran/perilaku rekursi pada traversal.
Node* sisip(Node *root, const Destinasi &x) {
    Node *baru = new Node(x);
    if (!root) return baru;
    Node *cur = root;
    while (true) {
        if (lebihKecil(x, cur->d)) {
            if (!cur->kiri) { cur->kiri = baru; break; }
            cur = cur->kiri;
        } else {
            if (!cur->kanan) { cur->kanan = baru; break; }
            cur = cur->kanan;
        }
    }
    return root;
}

void hapusPohon(Node *root) {
    if (!root) return;
    stack<Node*> st;
    st.push(root);
    while (!st.empty()) {
        Node *n = st.top(); st.pop();
        if (n->kiri)  st.push(n->kiri);
        if (n->kanan) st.push(n->kanan);
        delete n;
    }
}

// Dataset Kaggle tidak punya kolom "jumlah kunjungan" langsung,
// jadi nilainya disimulasikan acak (seed tetap -> hasil bisa diulang).
// terurut=true -> pohon miring (worst case).
Node* bangunPohon(int n, unsigned seed, bool terurut) {
    mt19937_64 rng(seed);
    uniform_int_distribution<long long> dist(1000, 10000000);
    Node *root = nullptr;
    for (int i = 0; i < n; i++) {
        Destinasi d{"Destinasi_" + to_string(i + 1),
                    terurut ? (long long)(i + 1) * 100 : dist(rng)};
        root = sisip(root, d);
    }
    return root;
}

using Hasil = vector<const Destinasi*>;
enum Order { PRE = 0, IN = 1, POST = 2 };
const char *namaOrder[] = {"Preorder", "Inorder", "Postorder"};

// ---------------- Traversal ITERATIF ----------------
const char *NAMA_ALGO = "Iteratif";
const char *FILE_CSV  = "hasil_iteratif.csv";

void preorderIter(const Node *root, Hasil &out) {
    if (!root) return;
    stack<const Node*> st;
    st.push(root);
    while (!st.empty()) {
        const Node *n = st.top(); st.pop();
        out.push_back(&n->d);          // kunjungi akar
        if (n->kanan) st.push(n->kanan);
        if (n->kiri)  st.push(n->kiri);
    }
}

void inorderIter(const Node *root, Hasil &out) {
    stack<const Node*> st;
    const Node *cur = root;
    while (cur || !st.empty()) {
        while (cur) { st.push(cur); cur = cur->kiri; }
        cur = st.top(); st.pop();
        out.push_back(&cur->d);        // kunjungi akar setelah kiri
        cur = cur->kanan;
    }
}

void postorderIter(const Node *root, Hasil &out) {
    stack<const Node*> st;
    const Node *cur = root, *terakhir = nullptr;
    while (cur || !st.empty()) {
        while (cur) { st.push(cur); cur = cur->kiri; }
        const Node *atas = st.top();
        if (atas->kanan && terakhir != atas->kanan) {
            cur = atas->kanan;
        } else {
            out.push_back(&atas->d);   // kunjungi akar setelah kiri & kanan
            terakhir = atas;
            st.pop();
        }
    }
}

void jalankan(const Node *root, Order o, Hasil &out) {
    out.clear();
    if (o == PRE) preorderIter(root, out);
    else if (o == IN) inorderIter(root, out);
    else postorderIter(root, out);
}

// Rata-rata waktu (mikrodetik) untuk satu kali traversal penuh
double ukurWaktu(const Node *root, int n, Order o) {
    Hasil out;
    out.reserve(n);
    int reps = max(5, min(2000, 1000000 / max(n, 1)));
    jalankan(root, o, out);  // pemanasan
    auto t0 = chrono::high_resolution_clock::now();
    for (int r = 0; r < reps; r++) jalankan(root, o, out);
    auto t1 = chrono::high_resolution_clock::now();
    return chrono::duration<double, micro>(t1 - t0).count() / reps;
}

// ---------------- Menu ----------------
int bacaInt(const string &prompt, int lo, int hi) {
    int x;
    while (true) {
        cout << prompt;
        if (cin >> x && x >= lo && x <= hi) return x;
        if (cin.eof()) exit(0);
        cin.clear();
        cin.ignore(10000, '\n');
        cout << "Input tidak valid (" << lo << "-" << hi << ").\n";
    }
}

void demo() {
    int n = 10;
    Node *root = bangunPohon(n, 42, false);
    Hasil out;
    jalankan(root, IN, out);
    cout << "\nInorder = destinasi terurut berdasarkan kunjungan (n=" << n << ")\n";
    cout << left << setw(4) << "No" << setw(18) << "Destinasi" << "Kunjungan\n";
    for (size_t i = 0; i < out.size(); i++)
        cout << setw(4) << i + 1 << setw(18) << out[i]->nama << out[i]->kunjungan << "\n";
    hapusPohon(root);
}

void ujiSatu() {
    int n = bacaInt("Ukuran input n (1-100000): ", 1, 100000);
    int o = bacaInt("Traversal (1=Preorder 2=Inorder 3=Postorder): ", 1, 3) - 1;
    int w = bacaInt("Data (1=Acak 2=Terurut/worst-case): ", 1, 2);
    Node *root = bangunPohon(n, 42, w == 2);
    cout << fixed << setprecision(3);
    cout << "\n" << NAMA_ALGO << " | " << namaOrder[o] << " | n=" << n << " -> "
         << ukurWaktu(root, n, (Order)o) << " us\n";
    hapusPohon(root);
}

void benchmark() {
    int w = bacaInt("Data (1=Acak 2=Terurut/worst-case): ", 1, 2);
    vector<int> ukuran = {1, 10, 100, 500, 1000, 2000, 3000, 4000, 5000,
                          6000, 7000, 8000, 9000, 10000};
    ofstream csv(FILE_CSV);
    csv << "n,preorder_us,inorder_us,postorder_us\n";
    cout << fixed << setprecision(3);
    cout << "\n" << NAMA_ALGO << " - waktu rata-rata per traversal (mikrodetik)\n";
    cout << setw(7) << "n" << setw(13) << "Preorder" << setw(13) << "Inorder"
         << setw(13) << "Postorder" << "\n";
    for (int n : ukuran) {
        Node *root = bangunPohon(n, 42, w == 2);
        cout << setw(7) << n;
        csv << n;
        for (int o = 0; o < 3; o++) {
            double t = ukurWaktu(root, n, (Order)o);
            cout << setw(13) << t;
            csv << "," << t;
        }
        cout << "\n";
        csv << "\n";
        hapusPohon(root);
    }
    cout << "\nTabel disimpan ke " << FILE_CSV << "\n";
}

int main() {
    while (true) {
        cout << "\n=== Traversal BST Destinasi Wisata (" << NAMA_ALGO << ") ===\n"
             << "1. Demo (n=10, tampilkan hasil)\n"
             << "2. Uji satu ukuran input\n"
             << "3. Benchmark banyak ukuran input (tabel + CSV)\n"
             << "0. Keluar\n";
        int p = bacaInt("Pilih: ", 0, 3);
        if (p == 0) break;
        if (p == 1) demo();
        else if (p == 2) ujiSatu();
        else benchmark();
    }
    return 0;
}
