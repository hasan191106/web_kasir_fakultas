#include <iostream>
#include <string>
#include "httplib.h"
#include "json.hpp"

using namespace std;
using json = nlohmann::json;

struct Pesanan {
    string nama;
    string menu;
    int jumlah;
};

struct Node {
    Pesanan data;
    Node* next;
};

// --- QUEUE DENGAN LINKED LIST (Antrean) ---
class Queue {
private:
    Node* front;
    Node* rear;
public:
    Queue() { front = rear = nullptr; }
    
    void enqueue(Pesanan p) {
        Node* newNode = new Node();
        newNode->data = p;
        newNode->next = nullptr;
        if (rear == nullptr) {
            front = rear = newNode;
            return;
        }
        rear->next = newNode;
        rear = newNode;
    }
    
    bool dequeue(Pesanan& p) {
        if (front == nullptr) return false;
        Node* temp = front;
        p = temp->data;
        front = front->next;
        if (front == nullptr) rear = nullptr;
        delete temp;
        return true;
    }
    
    json display() {
        json arr = json::array();
        Node* temp = front;
        while (temp != nullptr) {
            arr.push_back({{"nama", temp->data.nama}, {"menu", temp->data.menu}, {"jumlah", temp->data.jumlah}});
            temp = temp->next;
        }
        return arr;
    }
};

// --- STACK DENGAN LINKED LIST (Riwayat) ---
class Stack {
private:
    Node* top;
public:
    Stack() { top = nullptr; }
    
    void push(Pesanan p) {
        Node* newNode = new Node();
        newNode->data = p;
        newNode->next = top;
        top = newNode;
    }
    
    json display() {
        json arr = json::array();
        Node* temp = top;
        while (temp != nullptr) {
            arr.push_back({{"nama", temp->data.nama}, {"menu", temp->data.menu}, {"jumlah", temp->data.jumlah}});
            temp = temp->next;
        }
        return arr;
    }
    
    json peekLast() {
        if (top == nullptr) return nullptr;
        return {{"nama", top->data.nama}, {"menu", top->data.menu}, {"jumlah", top->data.jumlah}};
    }
};

Queue antrean;
Stack riwayat;

int main() {
    httplib::Server svr;

    svr.set_default_headers({
        {"Access-Control-Allow-Origin", "*"},
        {"Access-Control-Allow-Methods", "POST, GET, OPTIONS"},
        {"Access-Control-Allow-Headers", "Content-Type"}
    });

    svr.Options(R"(.*)", [](const httplib::Request&, httplib::Response& res) {
        res.status = 200;
    });

    // M1: Tambah Pesanan
    svr.Post("/tambah", [](const httplib::Request& req, httplib::Response& res) {
        auto body = json::parse(req.body);
        Pesanan p = {body["nama"], body["menu"], body["jumlah"]};
        antrean.enqueue(p);
        
        // T1_3: Pesanan Berhasil Ditambahkan
        res.set_content(R"({"status": "sukses", "pesan": "Pesanan Berhasil Ditambahkan"})", "application/json");
    });

    // M2: Proses Pesanan
    svr.Post("/proses", [](const httplib::Request& req, httplib::Response& res) {
        Pesanan p;
        if (antrean.dequeue(p)) { // T2_1 (Tidak Kosong) -> T2_2b -> T2_3b
            riwayat.push(p);
            res.set_content(R"({"status": "sukses", "pesan": "Pesanan Diproses"})", "application/json"); // T2_4b
        } else { // T2_1 (Kosong)
            res.set_content(R"({"status": "gagal", "pesan": "Antrean Kosong"})", "application/json"); // T2_2a
        }
    });

    // M3: Lihat Pesanan Terakhir
    svr.Get("/terakhir", [](const httplib::Request& req, httplib::Response& res) {
        json data = riwayat.peekLast(); // T3_1
        if(data == nullptr) { // Kosong
            res.set_content(R"({"status": "gagal", "pesan": "Riwayat Kosong"})", "application/json"); // T3_2a
        } else { // Tidak Kosong
            res.set_content(data.dump(), "application/json"); // T3_2b
        }
    });

    // M4: Tampilkan Antrean
    svr.Get("/antrean", [](const httplib::Request& req, httplib::Response& res) {
        json data = antrean.display();
        res.set_content(data.dump(), "application/json");
    });

    // M5: Tampilkan Riwayat
    svr.Get("/riwayat", [](const httplib::Request& req, httplib::Response& res) {
        json data = riwayat.display();
        res.set_content(data.dump(), "application/json");
    });

    // M6: Keluar (Matikan Server)
    svr.Get("/keluar", [&](const httplib::Request& req, httplib::Response& res) {
        res.set_content(R"({"status": "sukses", "pesan": "Sistem dimatikan. Silakan tutup browser."})", "application/json");
        svr.stop(); // Perintah untuk mematikan server C++
    });

    cout << "Server C++ berjalan di http://localhost:8080" << endl;
    cout << "Tekan Ctrl+C untuk mematikan secara manual jika diperlukan." << endl;
    svr.listen("localhost", 8080);
    return 0;
}