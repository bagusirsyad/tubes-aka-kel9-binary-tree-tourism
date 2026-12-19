#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include <vector>
#include <iomanip>
#include <stdexcept>

using namespace std;

struct Destination {
    int id{};
    string name, city, category;
    int ratingCount{};
};

struct Node {
    Destination data;
    Node *left = nullptr, *right = nullptr;
    explicit Node(const Destination& d) : data(d) {}
};

// Membaca CSV dengan dukungan koma dan tanda kutip di dalam kolom.
vector<vector<string>> readCSV(const string& filename) {
    ifstream file(filename, ios::binary);
    if (!file) throw runtime_error("File tidak ditemukan: " + filename);

    vector<vector<string>> rows;
    vector<string> row;
    string field;
    bool inQuotes = false;
    char c;

    while (file.get(c)) {
        if (c == '"') {
            if (inQuotes && file.peek() == '"') {
                field += '"';
                file.get(c);
            } else {
                inQuotes = !inQuotes;
            }
        } else if (c == ',' && !inQuotes) {
            row.push_back(field);
            field.clear();
        } else if ((c == '\n' || c == '\r') && !inQuotes) {
            if (c == '\r' && file.peek() == '\n') file.get(c);
            row.push_back(field);
            field.clear();
            if (!(row.size() == 1 && row[0].empty())) rows.push_back(row);
            row.clear();
        } else {
            field += c;
        }
    }
    if (!field.empty() || !row.empty()) {
        row.push_back(field);
        rows.push_back(row);
    }
    return rows;
}

int columnIndex(const vector<string>& header, const string& name) {
    for (int i = 0; i < (int)header.size(); ++i)
        if (header[i] == name) return i;
    throw runtime_error("Kolom tidak ditemukan: " + name);
}

bool comesBefore(const Destination& a, const Destination& b) {
    if (a.ratingCount != b.ratingCount)
        return a.ratingCount < b.ratingCount;
    return a.id < b.id;
}

Node* insertNode(Node* root, const Destination& d) {
    if (!root) return new Node(d);
    if (comesBefore(d, root->data))
        root->left = insertNode(root->left, d);
    else
        root->right = insertNode(root->right, d);
    return root;
}

void recursiveDescending(Node* root, vector<Destination>& result) {
    if (!root) return;
    recursiveDescending(root->right, result);
    result.push_back(root->data);
    recursiveDescending(root->left, result);
}

void iterativeDescending(Node* root, vector<Destination>& result) {
    vector<Node*> st;
    Node* current = root;
    while (current || !st.empty()) {
        while (current) {
            st.push_back(current);
            current = current->right;
        }
        current = st.back();
        st.pop_back();
        result.push_back(current->data);
        current = current->left;
    }
}

void deleteTree(Node* root) {
    if (!root) return;
    deleteTree(root->left);
    deleteTree(root->right);
    delete root;
}

Node* buildTree(const vector<Destination>& data, int n) {
    Node* root = nullptr;
    for (int i = 0; i < n; ++i) root = insertNode(root, data[i]);
    return root;
}

double benchmark(Node* root, bool iterative, int repetitions = 2000) {
    volatile size_t checksum = 0;
    auto start = chrono::steady_clock::now();

    for (int i = 0; i < repetitions; ++i) {
        vector<Destination> result;
        if (iterative) iterativeDescending(root, result);
        else recursiveDescending(root, result);
        checksum = checksum + result.size();
    }

    auto finish = chrono::steady_clock::now();
    (void)checksum;
    return chrono::duration<double, milli>(finish - start).count() / repetitions;
}

void printDestinations(const vector<Destination>& result) {
    cout << "\nDAFTAR DESTINASI (rating terbanyak ke tersedikit)\n";
    cout << left << setw(6) << "No" << setw(34) << "Nama Destinasi"
         << setw(20) << "Kota" << "Jumlah Rating\n";
    cout << string(78, '-') << '\n';
    for (size_t i = 0; i < result.size(); ++i) {
        cout << left << setw(6) << i + 1
             << setw(34) << result[i].name.substr(0, 32)
             << setw(20) << result[i].city.substr(0, 18)
             << result[i].ratingCount << '\n';
    }
}

void writeGraphHTML(const vector<int>& sizes,
                    const vector<double>& iterative,
                    const vector<double>& recursive) {
    ofstream out("grafik_running_time.html");
    if (!out) throw runtime_error("Tidak dapat membuat file grafik.");

    const double maxValue = max(*max_element(iterative.begin(), iterative.end()),
                                *max_element(recursive.begin(), recursive.end())) * 1.15;
    const int left = 80, top = 45, width = 720, height = 360;
    auto x = [&](int i) { return left + (sizes.size() == 1 ? width / 2 :
                                  i * width / (int)(sizes.size() - 1)); };
    auto y = [&](double v) { return top + height - (int)(v / maxValue * height); };

    out << "<!DOCTYPE html><html lang='id'><head><meta charset='UTF-8'>"
        << "<title>Grafik Running Time BST</title><style>"
        << "body{font-family:Arial;margin:30px;color:#222}svg{max-width:100%;height:auto}"
        << ".note{color:#555}</style></head><body>"
        << "<h2>Grafik Perbandingan Running Time BST</h2>"
        << "<p>Traversal iteratif dan rekursif (rata-rata 2.000 pengulangan).</p>"
        << "<svg xmlns='http://www.w3.org/2000/svg' width='900' height='470' viewBox='0 0 900 470'>"
        << "<rect width='900' height='470' fill='white'/>";
    for (int k = 0; k <= 5; ++k) {
        int yy = top + k * height / 5;
        double val = maxValue * (5-k) / 5.0;
        out << "<line x1='" << left << "' y1='" << yy << "' x2='" << left+width
            << "' y2='" << yy << "' stroke='#ddd'/>"
            << "<text x='10' y='" << yy+5 << "' font-size='12'>" << fixed
            << setprecision(4) << val << "</text>";
    }
    out << "<line x1='" << left << "' y1='" << top+height << "' x2='" << left+width
        << "' y2='" << top+height << "' stroke='black'/>"
        << "<line x1='" << left << "' y1='" << top << "' x2='" << left
        << "' y2='" << top+height << "' stroke='black'/>";

    auto drawLine = [&](const vector<double>& values, const string& color) {
        out << "<polyline fill='none' stroke='" << color
            << "' stroke-width='3' points='";
        for (int i = 0; i < (int)values.size(); ++i)
            out << x(i) << ',' << y(values[i]) << ' ';
        out << "'/>";
        for (int i = 0; i < (int)values.size(); ++i)
            out << "<circle cx='" << x(i) << "' cy='" << y(values[i])
                << "' r='5' fill='" << color << "'/>";
    };
    drawLine(iterative, "#2878c8");
    drawLine(recursive, "#e07a22");

    for (int i = 0; i < (int)sizes.size(); ++i)
        out << "<text x='" << x(i)-10 << "' y='" << top+height+23
            << "' font-size='12'>" << sizes[i] << "</text>";

    out << "<text x='390' y='455' font-size='14'>Jumlah data (n)</text>"
        << "<text x='20' y='20' font-size='12'>Waktu (ms)</text>"
        << "<line x1='600' y1='25' x2='630' y2='25' stroke='#2878c8' stroke-width='3'/>"
        << "<text x='638' y='30' font-size='13'>Iteratif</text>"
        << "<line x1='720' y1='25' x2='750' y2='25' stroke='#e07a22' stroke-width='3'/>"
        << "<text x='758' y='30' font-size='13'>Rekursif</text></svg>"
        << "<p class='note'>Catatan: jumlah rating merupakan proksi popularitas, bukan jumlah kunjungan aktual.</p>"
        << "</body></html>";
}

int main() {
    try {
        // 1. Membaca dataset asli terlebih dahulu.
        auto placesRows = readCSV("tourism_with_id.csv");
        if (placesRows.size() < 2) throw runtime_error("Data destinasi kosong.");

        const auto& ph = placesRows[0];
        int idCol = columnIndex(ph, "Place_Id");
        int nameCol = columnIndex(ph, "Place_Name");
        int cityCol = columnIndex(ph, "City");
        int catCol = columnIndex(ph, "Category");

        map<int, Destination> places;
        for (size_t i = 1; i < placesRows.size(); ++i) {
            const auto& r = placesRows[i];
            if ((int)r.size() <= max({idCol, nameCol, cityCol, catCol})) continue;
            try {
                Destination d;
                d.id = stoi(r[idCol]);
                d.name = r[nameCol];
                d.city = r[cityCol];
                d.category = r[catCol];
                places[d.id] = d;
            } catch (...) {}
        }

        auto ratingRows = readCSV("tourism_rating.csv");
        if (ratingRows.size() < 2) throw runtime_error("Data rating kosong.");
        int ratingIdCol = columnIndex(ratingRows[0], "Place_Id");
        int validRatings = 0;

        for (size_t i = 1; i < ratingRows.size(); ++i) {
            const auto& r = ratingRows[i];
            if ((int)r.size() <= ratingIdCol) continue;
            try {
                int id = stoi(r[ratingIdCol]);
                auto it = places.find(id);
                if (it != places.end()) {
                    it->second.ratingCount++;
                    validRatings++;
                }
            } catch (...) {}
        }

        vector<Destination> data;
        for (const auto& item : places) data.push_back(item.second);
        if (data.empty()) throw runtime_error("Tidak ada destinasi yang valid.");

        // Acak urutan sebelum membangun BST agar bentuk pohon tidak mengikuti urutan ID.
        mt19937 rng(2026);
        shuffle(data.begin(), data.end(), rng);
        const int total = (int)data.size();

        // Tampilkan ringkasan dan seluruh isi dataset saat program pertama kali dibuka.
        cout << "\n====================================================\n";
        cout << "       DATASET DESTINASI WISATA INDONESIA\n";
        cout << "====================================================\n";
        cout << "Jumlah destinasi terbaca : " << total << '\n';
        cout << "Jumlah rating yang cocok : " << validRatings << '\n';
        cout << "\nDATA DESTINASI (diurutkan berdasarkan Place_Id)\n";
        cout << left << setw(8) << "ID" << setw(38) << "Nama Destinasi"
             << setw(20) << "Kota" << "Jumlah Rating\n";
        cout << string(82, '-') << '\n';

        // Salinan untuk tampilan dataset, diurutkan menurut ID.
        vector<Destination> displayData = data;
        sort(displayData.begin(), displayData.end(),
             [](const Destination& a, const Destination& b) { return a.id < b.id; });

        for (const auto& d : displayData) {
            cout << left << setw(8) << d.id
                 << setw(38) << d.name.substr(0, 36)
                 << setw(20) << d.city.substr(0, 18)
                 << d.ratingCount << '\n';
        }

        cout << "\nCatatan: jumlah rating merupakan proksi popularitas, "
             << "bukan jumlah kunjungan aktual.\n";

        bool running = true;
        while (running) {
            cout << "\n==================== MENU UTAMA ====================\n";
            cout << "1. Tampilkan kembali dataset\n";
            cout << "2. Uji traversal (masukkan input size dan pilih algoritma)\n";
            cout << "3. Tabel perbandingan running time\n";
            cout << "4. Buat grafik running time\n";
            cout << "5. Keluar\n";
            cout << "Pilih menu: ";

            int menu;
            if (!(cin >> menu)) break;

            if (menu == 1) {
                cout << "\nDATASET DESTINASI WISATA INDONESIA\n";
                cout << left << setw(8) << "ID" << setw(38) << "Nama Destinasi"
                     << setw(20) << "Kota" << "Jumlah Rating\n";
                cout << string(82, '-') << '\n';
                for (const auto& d : displayData) {
                    cout << left << setw(8) << d.id
                         << setw(38) << d.name.substr(0, 36)
                         << setw(20) << d.city.substr(0, 18)
                         << d.ratingCount << '\n';
                }
            } else if (menu == 2) {
                int n, method;
                cout << "\nMasukkan jumlah data yang ingin diuji (1-" << total << "): ";
                if (!(cin >> n)) break;
                if (n < 1 || n > total) {
                    cout << "Input size harus antara 1 sampai " << total << ".\n";
                    continue;
                }

                cout << "\nPilih algoritma yang ingin digunakan:\n";
                cout << "1. Iteratif\n";
                cout << "2. Rekursif\n";
                cout << "Pilihan algoritma: ";
                if (!(cin >> method)) break;
                if (method != 1 && method != 2) {
                    cout << "Pilihan algoritma tidak valid.\n";
                    continue;
                }

                Node* root = buildTree(data, n);
                vector<Destination> result;
                auto begin = chrono::steady_clock::now();
                if (method == 1) iterativeDescending(root, result);
                else recursiveDescending(root, result);
                auto finish = chrono::steady_clock::now();
                double elapsed = chrono::duration<double, milli>(finish - begin).count();

                cout << "\n=============== HASIL PENGUJIAN ===============\n";
                cout << "Jumlah data       : " << n << '\n';
                cout << "Algoritma         : " << (method == 1 ? "Iteratif" : "Rekursif") << '\n';
                cout << "Waktu eksekusi    : " << fixed << setprecision(6)
                     << elapsed << " ms\n";
                printDestinations(result);
                deleteTree(root);
            } else if (menu == 3 || menu == 4) {
                vector<int> sizes = {1, 10, 20, 50, 100, 200, 300, total};
                vector<int> validSizes;
                for (int n : sizes)
                    if (n <= total && (validSizes.empty() || validSizes.back() != n))
                        validSizes.push_back(n);

                vector<double> iterTimes, recTimes;
                cout << "\nTABEL PERBANDINGAN RUNNING TIME\n";
                cout << "Rata-rata dari 2.000 pengulangan per metode\n";
                cout << left << setw(12) << "Input size"
                     << setw(20) << "Iteratif (ms)" << "Rekursif (ms)\n";
                cout << string(52, '-') << '\n';

                for (int n : validSizes) {
                    Node* root = buildTree(data, n);
                    double ti = benchmark(root, true);
                    double tr = benchmark(root, false);
                    iterTimes.push_back(ti);
                    recTimes.push_back(tr);
                    cout << left << setw(12) << n << setw(20) << fixed
                         << setprecision(6) << ti << tr << '\n';
                    deleteTree(root);
                }

                if (menu == 4) {
                    writeGraphHTML(validSizes, iterTimes, recTimes);
                    cout << "\nGrafik berhasil dibuat: grafik_running_time.html\n";
                    cout << "Buka file tersebut melalui File Explorer/browser.\n";
                }
            } else if (menu == 5) {
                running = false;
                cout << "Terima kasih. Program selesai.\n";
            } else {
                cout << "Menu tidak tersedia. Pilih 1 sampai 5.\n";
            }
        }
    } catch (const exception& e) {
        cerr << "\nERROR: " << e.what() << '\n';
        cerr << "Pastikan tourism_with_id.csv dan tourism_rating.csv "
             << "berada satu folder dengan file program.\n";
        return 1;
    }
    return 0;
}