#include <iostream>
#include <vector>
#include <string>
#include <algorithm>

// --- ĐỊNH NGHĨA TYPE ---
typedef unsigned long long U64; // Biến 64 bit đại diện cho 64 ô cờ

// --- CÁC HẰNG SỐ CƠ BẢN ---
// Tên các ô cờ (Square) để dễ gọi
enum {
    a8, b8, c8, d8, e8, f8, g8, h8,
    a7, b7, c7, d7, e7, f7, g7, h7,
    a6, b6, c6, d6, e6, f6, g6, h6,
    a5, b5, c5, d5, e5, f5, g5, h5,
    a4, b4, c4, d4, e4, f4, g4, h4,
    a3, b3, c3, d3, e3, f3, g3, h3,
    a2, b2, c2, d2, e2, f2, g2, h2,
    a1, b1, c1, d1, e1, f1, g1, h1, no_sq
};

// Mã hóa quân cờ (P=Pawn, N=Knight, v.v...)
enum { P, N, B, R, Q, K, p, n, b, r, q, k };

// Bên nào đi (Colors)
enum { white, black, both };

// --- MACRO XỬ LÝ BIT (CỰC NHANH) ---
// Những hàm này chạy trực tiếp trên CPU registers, nhanh hơn cả ngàn lần so với mảng

// Lấy bit tại ô vuông (kiểm tra có quân không)
#define get_bit(bitboard, square) ((bitboard) & (1ULL << (square)))

// Đặt quân vào ô (Bật bit lên 1)
#define set_bit(bitboard, square) ((bitboard) |= (1ULL << (square)))

// Xóa quân khỏi ô (Tắt bit về 0)
#define pop_bit(bitboard, square) ((bitboard) &= ~(1ULL << (square)))

// Đếm số lượng bit 1 (số quân cờ)
static inline int count_bits(U64 bitboard) {
    int count = 0;
    while (bitboard) {
        count++;
        bitboard &= bitboard - 1; // Reset LS1B (Least Significant 1st Bit)
    }
    return count;
}

// Lấy vị trí bit 1 đầu tiên (quét từ dưới lên)
static inline int get_ls1b_index(U64 bitboard) {
    if (bitboard) {
        // Hàm __builtin_ctzll là hàm nội tại của GCC/Clang đếm số bit 0 ở đuôi, cực nhanh
        return __builtin_ctzll(bitboard); 
    }
    return -1;
}

// --- CẤU TRÚC DỮ LIỆU CHÍNH ---
// Mảng chứa 12 loại bitboards cho 12 loại quân (Trắng/Đen x 6 loại)
U64 bitboards[12]; 

// Bitboard đại diện cho tất cả quân trắng, tất cả quân đen, và cả bàn cờ
U64 occupancies[3]; 

// Bên đi hiện tại
int side = white;

// Quân nhập thành (Castling rights) - Dùng bit để lưu trữ:
// 1: K (Vua trắng), 2: Q (Hậu trắng), 4: k (Vua đen), 8: q (Hậu đen)
int castle; 

// --- HÀM HỖ TRỢ HIỂN THỊ (VISUALIZATION) ---
// Để bạn debug xem bitboard trông như thế nào
void print_bitboard(U64 bitboard) {
    std::cout << "\n";
    for (int rank = 0; rank < 8; rank++) {
        for (int file = 0; file < 8; file++) {
            int square = rank * 8 + file;
            if (!file) std::cout << "  " << 8 - rank << " ";
            std::cout << " " << (get_bit(bitboard, square) ? 1 : 0);
        }
        std::cout << "\n";
    }
    std::cout << "\n     a b c d e f g h\n\n";
    std::cout << "     Bitboard: " << bitboard << "\n\n";
}

// Hàm in bàn cờ tổng thể
void print_board() {
    std::cout << "\n";
    for (int rank = 0; rank < 8; rank++) {
        for (int file = 0; file < 8; file++) {
            int square = rank * 8 + file;
            if (!file) std::cout << "  " << 8 - rank << " ";
            
            int piece = -1;
            
            // Quét qua 12 bitboard để xem ô này chứa quân gì
            for (int p = P; p <= k; p++) {
                if (get_bit(bitboards[p], square)) {
                    piece = p;
                    break;
                }
            }
            
            // In ký tự quân cờ (dùng bộ ký tự ASCII)
            char ascii_pieces[] = "PNBRQKpnbrqk";
            std::cout << " " << (piece == -1 ? '.' : ascii_pieces[piece]);
        }
        std::cout << "\n";
    }
    std::cout << "\n     a b c d e f g h\n\n";
    std::cout << "     Side:     " << (side == white ? "white" : "black") << "\n";
    std::cout << "     Castling: " << ((castle & 1) ? 'K' : '-') << ((castle & 2) ? 'Q' : '-') 
                                     << ((castle & 4) ? 'k' : '-') << ((castle & 8) ? 'q' : '-') << "\n\n";
}

// --- FEN PARSER (Đọc thế cờ từ chuỗi chuẩn) ---
// Ví dụ: "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"
void parse_fen(char *fen) {
    // Reset bàn cờ
    for(int i=0; i<12; i++) bitboards[i] = 0ULL;
    for(int i=0; i<3; i++) occupancies[i] = 0ULL;
    side = 0; castle = 0;

    int rank = 0, file = 0;
    
    // Đọc vị trí quân
    for (int rank = 0; rank < 8; rank++) {
        for (int file = 0; file < 8; file++) {
            int square = rank * 8 + file;
            
            if ((*fen >= 'a' && *fen <= 'z') || (*fen >= 'A' && *fen <= 'Z')) {
                int piece = -1;
                // Ánh xạ ký tự sang index quân cờ
                // Code này viết đơn giản để dễ hiểu, thực tế dùng map hoặc switch case
                switch (*fen) {
                    case 'P': piece = P; break; case 'N': piece = N; break;
                    case 'B': piece = B; break; case 'R': piece = R; break;
                    case 'Q': piece = Q; break; case 'K': piece = K; break;
                    case 'p': piece = p; break; case 'n': piece = n; break;
                    case 'b': piece = b; break; case 'r': piece = r; break;
                    case 'q': piece = q; break; case 'k': piece = k; break;
                }
                
                if (piece != -1) set_bit(bitboards[piece], square);
                fen++;
            }
            
            if (*fen >= '0' && *fen <= '9') {
                int offset = *fen - '0';
                int piece = -1;
                for (int p = P; p <= k; p++) {
                    if (get_bit(bitboards[p], square)) piece = p;
                }
                if (piece == -1) file--; // Điều chỉnh file nếu là số (ô trống)
                
                file += offset;
                fen++;
            }
            
            if (*fen == '/') fen++;
        }
    }
    
    // Cập nhật Occupancies (Bàn cờ tổng)
    // Code logic gộp bitboard trắng/đen vào occupancies...
    // (Để ngắn gọn tôi tạm lược bỏ phần logic gộp occupancies chi tiết ở đây)
}

// --- MAIN TEST ---
int main() {
    // Khởi tạo bàn cờ với vị trí bắt đầu
    char start_position[] = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
    parse_fen(start_position);
    
    print_board();
    
    // Thử in Bitboard của quân Tốt trắng
    std::cout << "White Pawns Bitboard:\n";
    print_bitboard(bitboards[P]);
    
    return 0;
}
// --- CONSTANTS CHO FILE MASKS ---
// 0x... là biểu diễn Hex của Bitboard
const U64 not_a_file = 18374403900871474942ULL;
const U64 not_h_file = 9187201950435737471ULL;
const U64 not_hg_file = 4557430888798830399ULL;
const U64 not_ab_file = 18229723555195321596ULL;

// --- MẢNG LƯU TRỮ NƯỚC ĐI ĐÃ TÍNH TRƯỚC ---
// attack_table[ô_đứng] = bitboard các ô tấn công được
U64 pawn_attacks[2][64]; // [phe][ô] (0: trắng, 1: đen)
U64 knight_attacks[64];
U64 king_attacks[64];
// Sinh các ô Tốt có thể TẤN CÔNG (ăn quân)
U64 mask_pawn_attacks(int side, int square) {
    U64 attacks = 0ULL;
    U64 bitboard = 0ULL;
    
    set_bit(bitboard, square);

    // Phe Trắng (Giả sử đi từ index lớn về nhỏ hoặc ngược lại tùy mapping)
    // Ở đây ta dùng mapping chuẩn: A1=56 ... H8=7 (hoặc tùy bạn define enum square)
    // ĐỂ ĐỒNG BỘ VỚI CODE TRƯỚC (a8=0, h1=63):
    // Trắng ở dưới đi lên (index giảm dần), Đen ở trên đi xuống (index tăng dần)
    
    if (side == white) {
        // Ăn chéo phải (giảm 7), Ăn chéo trái (giảm 9) - Tùy thuộc vào Endian
        // Logic chuẩn cho a8=0:
        if ((bitboard >> 7) & not_a_file) attacks |= (bitboard >> 7);
        if ((bitboard >> 9) & not_h_file) attacks |= (bitboard >> 9);
    } 
    else { // Phe Đen
        if ((bitboard << 7) & not_h_file) attacks |= (bitboard << 7);
        if ((bitboard << 9) & not_a_file) attacks |= (bitboard << 9);
    }
    
    return attacks;
}
U64 mask_knight_attacks(int square) {
    U64 attacks = 0ULL;
    U64 bitboard = 0ULL;
    
    set_bit(bitboard, square);
    
    // 8 hướng nhảy của Mã
    // Dùng mask để chặn việc nhảy từ cột H sang cột A sai luật
    if ((bitboard >> 17) & not_h_file) attacks |= (bitboard >> 17);
    if ((bitboard >> 15) & not_a_file) attacks |= (bitboard >> 15);
    if ((bitboard >> 10) & not_hg_file) attacks |= (bitboard >> 10);
    if ((bitboard >> 6) & not_ab_file) attacks |= (bitboard >> 6);
    
    if ((bitboard << 17) & not_a_file) attacks |= (bitboard << 17);
    if ((bitboard << 15) & not_h_file) attacks |= (bitboard << 15);
    if ((bitboard << 10) & not_ab_file) attacks |= (bitboard << 10);
    if ((bitboard << 6) & not_hg_file) attacks |= (bitboard << 6);
    
    return attacks;
}
U64 mask_king_attacks(int square) {
    U64 attacks = 0ULL;
    U64 bitboard = 0ULL;
    
    set_bit(bitboard, square);
    
    // 8 hướng xung quanh vua
    if (bitboard >> 8) attacks |= (bitboard >> 8); // Lên
    if (bitboard << 8) attacks |= (bitboard << 8); // Xuống
    
    if ((bitboard >> 1) & not_h_file) attacks |= (bitboard >> 1); // Phải
    if ((bitboard << 1) & not_a_file) attacks |= (bitboard << 1); // Trái
    
    if ((bitboard >> 9) & not_h_file) attacks |= (bitboard >> 9); // Lên phải
    if ((bitboard >> 7) & not_a_file) attacks |= (bitboard >> 7); // Lên trái
    
    if ((bitboard << 9) & not_a_file) attacks |= (bitboard << 9); // Xuống trái
    if ((bitboard << 7) & not_h_file) attacks |= (bitboard << 7); // Xuống phải
    
    return attacks;
}
void init_leapers_attacks() {
    // Duyệt qua 64 ô cờ
    for (int square = 0; square < 64; square++) {
        // Tính trước nước đi cho Tốt
        pawn_attacks[white][square] = mask_pawn_attacks(white, square);
        pawn_attacks[black][square] = mask_pawn_attacks(black, square);
        
        // Tính trước nước đi cho Mã
        knight_attacks[square] = mask_knight_attacks(square);
        
        // Tính trước nước đi cho Vua
        king_attacks[square] = mask_king_attacks(square);
    }
}