#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <limits.h>

#define MAX_NODES 30
#define MAX_NAME_LEN 50
#define INF 999999
#define ADMIN_PASSWORD "admin123" // <-- Kamu bisa ganti password-nya di sini

// ==========================================
// 1. STRUKTUR DATA UTAMA
// ==========================================

char locationNames[MAX_NODES][MAX_NAME_LEN];
int totalLocations = 0;

// Graph Adjacency List
typedef struct EdgeNode {
    int target;
    int weight;
    struct EdgeNode* next;
} EdgeNode;

EdgeNode* graph[MAX_NODES];

// Binary Search Tree (BST)
typedef struct BSTNode {
    char name[MAX_NAME_LEN];
    int id;
    struct BSTNode* left;
    struct BSTNode* right;
} BSTNode;

BSTNode* bstRoot = NULL;

// Stack untuk Riwayat (Undo)
typedef struct StackNode {
    int locId;
    struct StackNode* next;
} StackNode;

StackNode* historyTop = NULL;

// ==========================================
// 2. FUNGSI BANTUAN (Graph, BST, Stack)
// ==========================================

void initGraph() {
    for (int i = 0; i < MAX_NODES; i++) graph[i] = NULL;
}

void addEdge(int src, int dest, int weight) {
    EdgeNode* newNode1 = (EdgeNode*)malloc(sizeof(EdgeNode));
    newNode1->target = dest;
    newNode1->weight = weight;
    newNode1->next = graph[src];
    graph[src] = newNode1;

    EdgeNode* newNode2 = (EdgeNode*)malloc(sizeof(EdgeNode));
    newNode2->target = src;
    newNode2->weight = weight;
    newNode2->next = graph[dest];
    graph[dest] = newNode2;
}

BSTNode* createBSTNode(char* name, int id) {
    BSTNode* newNode = (BSTNode*)malloc(sizeof(BSTNode));
    strcpy(newNode->name, name);
    newNode->id = id;
    newNode->left = newNode->right = NULL;
    return newNode;
}

BSTNode* insertBST(BSTNode* root, char* name, int id) {
    if (root == NULL) return createBSTNode(name, id);
    if (strcmp(name, root->name) < 0) root->left = insertBST(root->left, name, id);
    else if (strcmp(name, root->name) > 0) root->right = insertBST(root->right, name, id);
    return root;
}

int searchBST(BSTNode* root, char* name) {
    if (root == NULL) return -1;
    if (strcmp(name, root->name) == 0) return root->id;
    if (strcmp(name, root->name) < 0) return searchBST(root->left, name);
    return searchBST(root->right, name);
}

int getLocationId(char* name) {
    int id = searchBST(bstRoot, name);
    if (id == -1) {
        if (totalLocations >= MAX_NODES) return -1;
        id = totalLocations++;
        strcpy(locationNames[id], name);
        bstRoot = insertBST(bstRoot, name, id);
    }
    return id;
}

// ==========================================
// PERSISTENSI DATA (FILE REPOSITORY)
// ==========================================

void loadDataFromFile(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (!file) {
        printf("Peringatan: File '%s' belum ada. Membuat database baru...\n", filename);
        return;
    }
    char line[150];
    while (fgets(line, sizeof(line), file)) {
        char srcName[MAX_NAME_LEN], destName[MAX_NAME_LEN];
        int weight;
        if (sscanf(line, "%[^,],%[^,],%d", srcName, destName, &weight) == 3) {
            int srcId = getLocationId(srcName);
            int destId = getLocationId(destName);
            if (srcId != -1 && destId != -1) {
                addEdge(srcId, destId, weight);
            }
        }
    }
    fclose(file);
    printf("Data graf dari '%s' berhasil dimuat!\n", filename);
}

void saveDataToFile(const char* filename) {
    FILE* file = fopen(filename, "w");
    if (!file) {
        printf("Error: Gagal menyimpan data ke file!\n");
        return;
    }
    for (int i = 0; i < totalLocations; i++) {
        EdgeNode* curr = graph[i];
        while (curr != NULL) {
            if (i < curr->target) {
                fprintf(file, "%s,%s,%d\n", locationNames[i], locationNames[curr->target], curr->weight);
            }
            curr = curr->next;
        }
    }
    fclose(file);
}

// ==========================================
// ENGINE CRUD (KHUSUS ADMIN)
// ==========================================

void displayAllEdges() {
    printf("\n--- DAFTAR SELURUH JALUR HUBUNG KAMPUS ---\n");
    bool hasEdges = false;
    for (int i = 0; i < totalLocations; i++) {
        EdgeNode* curr = graph[i];
        while (curr != NULL) {
            if (i < curr->target) {
                printf("[ %s ] <=======( Jarak: %d )=======> [ %s ]\n", 
                        locationNames[i], curr->weight, locationNames[curr->target]);
                hasEdges = true;
            }
            curr = curr->next;
        }
    }
    if (!hasEdges) printf("Belum ada jalur hubung terdaftar.\n");
}

bool updateEdgeWeight(int src, int dest, int newWeight) {
    bool u1 = false, u2 = false;
    EdgeNode* curr = graph[src];
    while (curr != NULL) {
        if (curr->target == dest) { curr->weight = newWeight; u1 = true; break; }
        curr = curr->next;
    }
    curr = graph[dest];
    while (curr != NULL) {
        if (curr->target == src) { curr->weight = newWeight; u2 = true; break; }
        curr = curr->next;
    }
    return (u1 && u2);
}

bool removeSingleEdgeNode(int src, int dest) {
    EdgeNode* curr = graph[src];
    EdgeNode* prev = NULL;
    while (curr != NULL) {
        if (curr->target == dest) {
            if (prev == NULL) graph[src] = curr->next;
            else prev->next = curr->next;
            free(curr);
            return true;
        }
        prev = curr;
        curr = curr->next;
    }
    return false;
}

bool deleteEdge(int src, int dest) {
    bool d1 = removeSingleEdgeNode(src, dest);
    bool d2 = removeSingleEdgeNode(dest, src);
    return (d1 && d2);
}

// ==========================================
// STACK HISTORY
// ==========================================

void pushHistory(int id) {
    StackNode* newNode = (StackNode*)malloc(sizeof(StackNode));
    newNode->locId = id;
    newNode->next = historyTop;
    historyTop = newNode;
}

void popHistory() {
    if (historyTop == NULL) {
        printf("Riwayat kosong!\n");
        return;
    }
    StackNode* temp = historyTop;
    historyTop = historyTop->next;
    printf("Undo berhasil. Menghapus '%s' dari riwayat.\n", locationNames[temp->locId]);
    free(temp);
}

void printHistory() {
    if (historyTop == NULL) {
        printf("Belum ada riwayat penelusuran.\n");
        return;
    }
    printf("\n--- Riwayat Lokasi Terakhir (LIFO) ---\n");
    StackNode* curr = historyTop;
    while (curr != NULL) {
        printf("-> %s\n", locationNames[curr->locId]);
        curr = curr->next;
    }
}

// ==========================================
// DIJKSTRA ALGORITHM
// ==========================================

void findShortestPath(int start, int target) {
    int dist[MAX_NODES];
    int prev[MAX_NODES];
    bool visited[MAX_NODES];

    for (int i = 0; i < totalLocations; i++) {
        dist[i] = INF;
        prev[i] = -1;
        visited[i] = false;
    }

    dist[start] = 0;

    for (int i = 0; i < totalLocations - 1; i++) {
        int u = -1;
        for (int j = 0; j < totalLocations; j++) {
            if (!visited[j] && (u == -1 || dist[j] < dist[u])) u = j;
        }

        if (u == -1 || dist[u] == INF) break;
        visited[u] = true;
        if (u == target) break;

        EdgeNode* neighbor = graph[u];
        while (neighbor != NULL) {
            int v = neighbor->target;
            int weight = neighbor->weight;
            if (!visited[v] && dist[u] + weight < dist[v]) {
                dist[v] = dist[u] + weight;
                prev[v] = u;
            }
            neighbor = neighbor->next;
        }
    }

    if (dist[target] == INF) {
        printf("\nMaaf, rute dari '%s' ke '%s' tidak ditemukan.\n", locationNames[start], locationNames[target]);
        return;
    }

    int path[MAX_NODES];
    int count = 0;
    int curr = target;
    while (curr != -1) {
        path[count++] = curr;
        curr = prev[curr];
    }

    printf("\n============================================\n");
    printf("         PANDUAN RUTE KAMPUS CERDAS         \n");
    printf("============================================\n");
    printf(" Posisi Anda   : %s\n", locationNames[start]);
    printf(" Lokasi Tujuan : %s\n", locationNames[target]);
    printf(" Total Jarak   : %d unit\n", dist[target]);
    printf("--------------------------------------------\n");
    printf(" Petunjuk Jalan:\n");

    if (count == 2) {
        printf(" -> Jalur langsung tersedia!\n");
        printf(" -> Dari [ %s ], Anda bisa langsung jalan menuju ke [ %s ].\n", 
                locationNames[start], locationNames[target]);
    } else {
        printf(" Untuk menuju ke [ %s ], Anda harus melewati rute berikut:\n\n", locationNames[target]);
        int step = 1;
        for (int i = count - 1; i >= 0; i--) {
            if (i == count - 1) printf("  %d. Mulai jalan dari [ %s ]\n", step++, locationNames[path[i]]);
            else if (i == 0) printf("  %d. Selesai, Anda tiba di Tujuan: [ %s ]\n", step++, locationNames[path[i]]);
            else printf("  %d. Lewati [ %s ] terlebih dahulu\n", step++, locationNames[path[i]]);
        }
    }
    printf("============================================\n");
    pushHistory(target);
}

// ==========================================
// INTERFACE SUB-MENU CRUD (SETELAH LOGIN)
// ==========================================

void handleCRUDMenu() {
    int subPilihan;
    char locA[MAX_NAME_LEN], locB[MAX_NAME_LEN];
    int jarak, idA, idB;

    do {
        printf("\n============================================\n");
        printf(" >>> PANEL MANAJEMEN PETA (ADMIN) <<<\n");
        printf("============================================\n");
        printf("1. Tambah Jalur Hubung Baru [Create]\n");
        printf("2. Lihat Semua Jalur Hubung Peta [Read]\n");
        printf("3. Ubah Jarak Jalur Hubung [Update]\n");
        printf("4. Hapus Jalur Hubung Peta [Delete]\n");
        printf("0. Log Out / Kembali ke Menu Utama\n");
        printf("Pilih aksi CRUD: ");
        scanf("%d", &subPilihan);
        getchar();

        switch (subPilihan) {
            case 1:
                printf("Masukkan Nama Lokasi Asal  : ");
                fgets(locA, sizeof(locA), stdin); locA[strcspn(locA, "\n")] = 0;
                printf("Masukkan Nama Lokasi Tujuan : ");
                fgets(locB, sizeof(locB), stdin); locB[strcspn(locB, "\n")] = 0;
                printf("Masukkan Jarak Antar Titik  : ");
                scanf("%d", &jarak);

                idA = getLocationId(locA);
                idB = getLocationId(locB);

                if (idA == -1 || idB == -1) {
                    printf("Gagal! Kapasitas maksimum memori lokasi terlampaui.\n");
                } else {
                    addEdge(idA, idB, jarak);
                    saveDataToFile("mst.txt");
                    printf("Sukses! Jalur baru '%s' & '%s' berhasil disimpan.\n", locA, locB);
                }
                break;

            case 2:
                displayAllEdges();
                break;

            case 3:
                printf("Masukkan Nama Lokasi Asal  : ");
                fgets(locA, sizeof(locA), stdin); locA[strcspn(locA, "\n")] = 0;
                printf("Masukkan Nama Lokasi Tujuan : ");
                fgets(locB, sizeof(locB), stdin); locB[strcspn(locB, "\n")] = 0;
                printf("Masukkan Jarak Baru         : ");
                scanf("%d", &jarak);

                idA = searchBST(bstRoot, locA);
                idB = searchBST(bstRoot, locB);

                if (idA != -1 && idB != -1 && updateEdgeWeight(idA, idB, jarak)) {
                    saveDataToFile("mst.txt");
                    printf("Sukses! Jarak rute '%s' - '%s' diubah menjadi %d unit.\n", locA, locB, jarak);
                } else {
                    printf("Gagal! Jalur hubung tersebut tidak ditemukan.\n");
                }
                break;

            case 4:
                printf("Masukkan Nama Lokasi Asal  : ");
                fgets(locA, sizeof(locA), stdin); locA[strcspn(locA, "\n")] = 0;
                printf("Masukkan Nama Lokasi Tujuan : ");
                fgets(locB, sizeof(locB), stdin); locB[strcspn(locB, "\n")] = 0;

                idA = searchBST(bstRoot, locA);
                idB = searchBST(bstRoot, locB);

                if (idA != -1 && idB != -1 && deleteEdge(idA, idB)) {
                    saveDataToFile("mst.txt");
                    printf("Sukses! Jalur hubung '%s' dan '%s' telah dihapus.\n", locA, locB);
                } else {
                    printf("Gagal! Jalur hubung tidak ditemukan.\n");
                }
                break;
            case 0:
                printf("Keluar dari Panel Admin. Log Out berhasil.\n");
                break;
            default:
                printf("Pilihan tidak valid.\n");
        }
    } while (subPilihan != 0);
}

// ==========================================
// MENU UTAMA (SUDUT PANDANG USER UMUM)
// ==========================================

void printMenu() {
    printf("\n============================================\n");
    printf(" SISTEM NAVIGASI UPNVJ KAMPUS PONDOK LABU\n");
    printf("============================================\n");
    printf("1. Lihat Daftar Fasilitas & Lokasi\n");
    printf("2. Cari Lokasi Cepat\n");
    printf("3. Navigasi Rute Terdekat\n");
    printf("4. Lihat Riwayat Penelusuran\n");
    printf("5. Undo Riwayat Terakhir\n");
    printf("6. Admin\n"); // <-- Menu admin terkunci password
    printf("0. Keluar\n");
    printf("Pilih menu: ");
}

int main() {
    initGraph();
    loadDataFromFile("mst.txt");

    int pilihan;
    char input1[MAX_NAME_LEN], input2[MAX_NAME_LEN];
    char inputPass[20];

    do {
        printMenu();
        if (scanf("%d", &pilihan) != 1) {
            printf("Masukkan angka yang valid!\n");
            break;
        }
        getchar(); // Bersihkan buffer newline

        switch (pilihan) {
            case 1:
                printf("\n--- Daftar Titik Kampus ---\n");
                for (int i = 0; i < totalLocations; i++) {
                    printf("%d. %s\n", i + 1, locationNames[i]);
                }
                break;
            case 2:
                printf("Masukkan nama lokasi yang dicari: ");
                fgets(input1, sizeof(input1), stdin);
                input1[strcspn(input1, "\n")] = 0;

                int id = searchBST(bstRoot, input1);
                if (id != -1) {
                    printf("=> Lokasi '%s' TERSEDIA (ID: %d).\n", input1, id);
                    pushHistory(id);
                } else {
                    printf("=> Lokasi '%s' TIDAK DITEMUKAN.\n", input1);
                }
                break;
            case 3:
                printf("Masukkan lokasi ANDA SEKARANG: ");
                fgets(input1, sizeof(input1), stdin);
                input1[strcspn(input1, "\n")] = 0;

                printf("Masukkan lokasi TUJUAN: ");
                fgets(input2, sizeof(input2), stdin);
                input2[strcspn(input2, "\n")] = 0;

                int startId = searchBST(bstRoot, input1);
                int targetId = searchBST(bstRoot, input2);

                if (startId == -1 || targetId == -1) {
                    printf("\n[Error] Salah satu atau kedua lokasi tidak terdaftar!\n");
                } else {
                    findShortestPath(startId, targetId);
                }
                break;
            case 4:
                printHistory();
                break;
            case 5:
                popHistory();
                break;
            case 6: // PROSES AUTENTIKASI ADMIN
                printf("Masukkan Password Admin: ");
                fgets(inputPass, sizeof(inputPass), stdin);
                inputPass[strcspn(inputPass, "\n")] = 0; // Hapus enter

                if (strcmp(inputPass, ADMIN_PASSWORD) == 0) {
                    printf("\n[Sukses] Login Berhasil! Membuka Fitur Manajemen...\n");
                    handleCRUDMenu(); // Masuk ke panel CRUD jika password benar
                } else {
                    printf("\n[Gagal] Password Salah! Akses ditolak.\n");
                }
                break;
            case 0:
                printf("Terima kasih telah menggunakan sistem navigasi!\n");
                break;
            default:
                printf("Pilihan tidak valid!\n");
        }
    } while (pilihan != 0);

    return 0;
}