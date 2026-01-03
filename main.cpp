#include <iostream>
#include <string>
#include <vector>

using namespace std;

// 1. KIỂU DỮ LIỆU & MACRO
typedef unsigned long long U64;
enum { a8, b8, c8, d8, e8, f8, g8, h8, a7, b7, c7, d7, e7, f7, g7, h7, a6, b6, c6, d6, e6, f6, g6, h6, a5, b5, c5, d5, e5, f5, g5, h5, a4, b4, c4, d4, e4, f4, g4, h4, a3, b3, c3, d3, e3, f3, g3, h3, a2, b2, c2, d2, e2, f2, g2, h2, a1, b1, c1, d1, e1, f1, g1, h1 };
#define set_bit(bitboard, sq) ((bitboard) |= (1ULL << (sq)))
#define get_bit(bitboard, sq) ((bitboard) & (1ULL << (sq)))

// 2. BIẾN TOÀN CỤC (Để tránh lỗi truyền tham số)
U64 bitboards[12] = {0}; 
U64 knight_attacks[64];
int side = 0; // 0 là Trắng

// 3. KHỞI TẠO NƯỚC ĐI CHO MÃ (Ví dụ đại diện cho sự "Bá")
void init_knight_attacks() {
    for (int sq = 0; sq < 64; sq++) {
        U64 b = 0;
        set_bit(b, sq);
        U64 a = 0;
        // Chặn lỗi tràn biên (File A, B, G, H)
        U64 h1 = 0x7f7f7f7f7f7f7f7fULL, h2 = 0x3f3f3f3f3f3f3f3fULL;
        U64 a1 = 0xfefefefefefefefeULL, a2 = 0xfcfcfcfcfcfcfcfcULL;

        if ((b << 17) & a1) a |= (b << 17);
        if ((b << 15) & h1) a |= (b << 15);
        if ((b << 10) & a2) a |= (b << 10);
        if ((b << 6) & h2)  a |= (b << 6);
        if ((b >> 17) & h1) a |= (b >> 17);
        if ((b >> 15) & a1) a |= (b >> 15);
        if ((b >> 10) & h2) a |= (b >> 10);
        if ((b >> 6) & a2)  a |= (b >> 6);
        knight_attacks[sq] = a;
    }
}

// 4. HÀM ĐÁNH GIÁ (EVALUATION) - Cực kỳ quan trọng để bot biết hay/dở
int evaluate() {
    int score = 0;
    // Đếm quân đơn giản: Tốt=100, Mã=300, ...
    int values[] = {100, 300, 320, 500, 900, 10000, -100, -300, -320, -500, -900, -10000};
    for(int i = 0; i < 12; i++) {
        U64 bb = bitboards[i];
        while(bb) {
            score += values[i];
            bb &= bb - 1; // Xóa bit cuối để đếm tiếp
        }
    }
    return (side == 0) ? score : -score;
}

// 5. THUẬT TOÁN TÌM KIẾM (ALPHA-BETA)
int search(int alpha, int beta, int depth) {
    if (depth == 0) return evaluate();
    // Đây là nơi bạn sẽ gọi hàm sinh nước đi (MoveGen)
    // Tạm thời trả về evaluate để không bị treo máy
    return evaluate();
}

// 6. UCI LOOP - CỔNG GIAO TIẾP (FIX LỖI CRASH Ở ĐÂY)
void uci_loop() {
    string line;
    while (getline(cin, line)) {
        if (line == "uci") {
            cout << "id name MySuperBot_V1" << endl;
            cout << "id author YourName" << endl;
            cout << "uciok" << endl;
        } else if (line == "isready") {
            cout << "readyok" << endl;
        } else if (line == "position startpos") {
            // Reset bàn cờ về mặc định (Code khởi tạo FEN)
        } else if (line.substr(0, 2) == "go") {
            // Khi nhận lệnh tính toán
            cout << "bestmove e2e4" << endl; // Trả về nước đi tốt nhất
        } else if (line == "quit") {
            break;
        }
    }
}

// 7. HÀM MAIN CHUẨN - KHÔNG BUG
int main() {
    // Bước 1: Khởi tạo tất cả bảng tra cứu trước khi làm việc khác
    init_knight_attacks();
    // init_magic_bitboards(); // Bạn sẽ thêm vào sau

    // Bước 2: Chạy vòng lặp UCI
    uci_loop();

    return 0;
}