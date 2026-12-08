#include <ncurses.h>
#include <vector>
#include <deque>
#include <chrono>
#include <random>
#include <algorithm>
#include <string>
#include <cstdlib>
using namespace std;
using Clock = chrono::steady_clock;

struct Pt {
    int x, y;
    bool operator==(const Pt& o) const { return x == o.x && y == o.y; }
};

struct Snake {
    deque<Pt> body;   // body.front() = kepala
    Pt dir{1, 0};
};

enum { P_YEL = 1, P_ORG, P_WALL, P_FOOD, P_E1, P_E2, P_E3 };

// ---------- data level ----------
const int TARGET[6]     = {0, 10, 15, 20, 25, 30};   // jumlah makanan per level
const int BASE_DELAY[6] = {0, 160, 150, 120, 105, 90}; // ms per langkah (makin kecil = makin cepat)
const int ENEMIES[6]    = {0, 0, 0, 0, 2, 4};        // jumlah ular lain
const int SPEEDUP_MS    = 3;                         // tiap makan, delay berkurang 3 ms
const int MIN_DELAY     = 55;

// ---------- state peta ----------
int W, H;
vector<vector<char>> wallg, reach;
string deathReason;

static mt19937 rng((unsigned)chrono::steady_clock::now().time_since_epoch().count());
int rnd(int n) { return uniform_int_distribution<int>(0, n - 1)(rng); }

bool onSnake(const Snake& s, Pt p) {
    for (auto& q : s.body) if (q == p) return true;
    return false;
}

void setupLevel(int lv) {
    if (lv <= 2)      { W = 20; H = 14; }
    else if (lv == 3) { W = 28; H = 16; }
    else              { W = 36; H = 18; }

    wallg.assign(H, vector<char>(W, 0));
    for (int x = 0; x < W; x++) wallg[0][x] = wallg[H - 1][x] = 1;
    for (int y = 0; y < H; y++) wallg[y][0] = wallg[y][W - 1] = 1;

    auto hbar = [&](int y, int x1, int x2) { for (int x = x1; x <= x2; x++) wallg[y][x] = 1; };
    auto vbar = [&](int x, int y1, int y2) { for (int y = y1; y <= y2; y++) wallg[y][x] = 1; };

    switch (lv) {
    case 1:  // labirin mudah
        vbar(10, 5, 8);
        break;
    case 2:  // masih mudah
        hbar(4, 5, 10);
        hbar(9, 9, 14);
        break;
    case 3:  // labirin sedikit membesar
        vbar(9, 2, 9);
        vbar(18, 6, 13);
        hbar(12, 2, 6);
        hbar(3, 20, 25);
        break;
    case 4:  // besar & lumayan susah
        vbar(9, 1, 11);
        vbar(18, 6, 16);
        vbar(27, 1, 11);
        hbar(14, 2, 7);
        hbar(4, 20, 25);
        break;
    case 5:  // lebih susah lagi
        vbar(9, 1, 11);
        vbar(18, 6, 16);
        vbar(27, 1, 11);
        vbar(13, 4, 13);
        vbar(22, 10, 16);
        hbar(14, 2, 7);
        hbar(4, 20, 25);
        hbar(9, 20, 24);
        hbar(14, 29, 34);
        hbar(7, 2, 6);
        wallg[3][31] = wallg[3][32] = wallg[13][5] = wallg[12][31] = 1;
        break;
    }

    // jalur awal ular harus kosong
    int sy = H / 2;
    for (int x = 1; x <= 6; x++) wallg[sy][x] = 0;

    // cari sel yang bisa dijangkau (supaya makanan tidak muncul di area buntu)
    reach.assign(H, vector<char>(W, 0));
    deque<Pt> q;
    q.push_back({3, sy});
    reach[sy][3] = 1;
    int dx[4] = {1, -1, 0, 0}, dy[4] = {0, 0, 1, -1};
    while (!q.empty()) {
        Pt c = q.front(); q.pop_front();
        for (int d = 0; d < 4; d++) {
            int nx = c.x + dx[d], ny = c.y + dy[d];
            if (nx < 0 || ny < 0 || nx >= W || ny >= H) continue;
            if (wallg[ny][nx] || reach[ny][nx]) continue;
            reach[ny][nx] = 1;
            q.push_back({nx, ny});
        }
    }
}
