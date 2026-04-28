#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <windows.h>

/* 
   r = rook
   n = knight
   b = bishop
   q = queen
   k = king
   p = pawn
   . = empty square
   small letters = black pieces
   capital letters = white pieces
*/

int has_moved[6] = {0, 0, 0, 0, 0, 0};

int minimax(char board[8][8], int depth, int alpha, int beta, int maximizing);

int find_king(char board[8][8], int side) {
    char king = (side == 0) ? 'K' : 'k';
    for (int i = 0; i < 8; i++)
        for (int j = 0; j < 8; j++)
            if (board[i][j] == king)
                return i * 8 + j;
    return -1;
}

int is_white_piece(char piece) { return (piece >= 'A' && piece <= 'Z'); }
int is_black_piece(char piece) { return (piece >= 'a' && piece <= 'z'); }

int is_enemy(char piece, char target) {
    if (target == '.') return 0;
    return (is_white_piece(piece) && is_black_piece(target)) ||
           (is_black_piece(piece) && is_white_piece(target));
}

int piece_value(char piece) {
    switch(piece) {
        case 'P': case 'p': return 1;
        case 'N': case 'n': return 3;
        case 'B': case 'b': return 3;
        case 'R': case 'r': return 5;
        case 'Q': case 'q': return 9;
        case 'K': case 'k': return 1000;
        default: return 0;
    }
}

int is_square_attacked(char board[8][8], int trow, int tcol, int by_side) {
    int knight_moves[8][2] = {{2,1},{2,-1},{-2,1},{-2,-1},{1,2},{1,-2},{-1,2},{-1,-2}};
    char enemy_knight = (by_side == 0) ? 'N' : 'n';
    for (int i = 0; i < 8; i++) {
        int r = trow + knight_moves[i][0], c = tcol + knight_moves[i][1];
        if (r >= 0 && r < 8 && c >= 0 && c < 8 && board[r][c] == enemy_knight) return 1;
    }

    int straight[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};
    char enemy_rook  = (by_side == 0) ? 'R' : 'r';
    char enemy_queen = (by_side == 0) ? 'Q' : 'q';
    for (int d = 0; d < 4; d++) {
        int r = trow + straight[d][0], c = tcol + straight[d][1];
        while (r >= 0 && r < 8 && c >= 0 && c < 8) {
            if (board[r][c] != '.') {
                if (board[r][c] == enemy_rook || board[r][c] == enemy_queen) return 1;
                break;
            }
            r += straight[d][0]; c += straight[d][1];
        }
    }

    int diag[4][2] = {{1,1},{1,-1},{-1,1},{-1,-1}};
    char enemy_bishop = (by_side == 0) ? 'B' : 'b';
    for (int d = 0; d < 4; d++) {
        int r = trow + diag[d][0], c = tcol + diag[d][1];
        while (r >= 0 && r < 8 && c >= 0 && c < 8) {
            if (board[r][c] != '.') {
                if (board[r][c] == enemy_bishop || board[r][c] == enemy_queen) return 1;
                break;
            }
            r += diag[d][0]; c += diag[d][1];
        }
    }

    if (by_side == 0) {
        if (trow + 1 < 8) {
            if (tcol - 1 >= 0 && board[trow+1][tcol-1] == 'P') return 1;
            if (tcol + 1 <  8 && board[trow+1][tcol+1] == 'P') return 1;
        }
    } else {
        if (trow - 1 >= 0) {
            if (tcol - 1 >= 0 && board[trow-1][tcol-1] == 'p') return 1;
            if (tcol + 1 <  8 && board[trow-1][tcol+1] == 'p') return 1;
        }
    }

    int king_moves[8][2] = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
    char enemy_king = (by_side == 0) ? 'K' : 'k';
    for (int i = 0; i < 8; i++) {
        int r = trow + king_moves[i][0], c = tcol + king_moves[i][1];
        if (r >= 0 && r < 8 && c >= 0 && c < 8 && board[r][c] == enemy_king) return 1;
    }

    return 0;
}

int is_in_check(char board[8][8], int side) {
    int pos = find_king(board, side);
    if (pos == -1) return 0;
    return is_square_attacked(board, pos / 8, pos % 8, 1 - side);
}

int leaves_king_in_check(char board[8][8], int fromRow, int fromCol, int toRow, int toCol, int side) {
    char temp[8][8];
    for (int i = 0; i < 8; i++)
        for (int j = 0; j < 8; j++)
            temp[i][j] = board[i][j];
    temp[toRow][toCol] = temp[fromRow][fromCol];
    temp[fromRow][fromCol] = '.';
    return is_in_check(temp, side);
}

int generate_moves(char board[8][8], int row, int col, int moves[64][2]) {
    char piece = board[row][col];
    int count = 0;

    switch(piece) {
        case 'N': case 'n': {
            int offsets[8][2] = {{2,1},{2,-1},{-2,1},{-2,-1},{1,2},{1,-2},{-1,2},{-1,-2}};
            for (int i = 0; i < 8; i++) {
                int nr = row + offsets[i][0], nc = col + offsets[i][1];
                if (nr >= 0 && nr < 8 && nc >= 0 && nc < 8) {
                    char t = board[nr][nc];
                    if (t == '.' || is_enemy(piece, t)) { moves[count][0]=nr; moves[count][1]=nc; count++; }
                }
            }
            break;
        }
        case 'P': case 'p': {
            int dir = (piece == 'P') ? -1 : 1;
            int nr = row + dir;
            if (nr >= 0 && nr < 8) {
                if (board[nr][col] == '.') {
                    moves[count][0]=nr; moves[count][1]=col; count++;
                    if ((piece == 'P' && row == 6) || (piece == 'p' && row == 1)) {
                        int nr2 = row + 2 * dir;
                        if (board[nr2][col] == '.') { moves[count][0]=nr2; moves[count][1]=col; count++; }
                    }
                }
                for (int dc = -1; dc <= 1; dc += 2) {
                    int nc = col + dc;
                    if (nc >= 0 && nc < 8 && is_enemy(piece, board[nr][nc])) {
                        moves[count][0]=nr; moves[count][1]=nc; count++;
                    }
                }
            }
            break;
        }
        case 'B': case 'b': {
            int dirs[4][2] = {{1,1},{1,-1},{-1,1},{-1,-1}};
            for (int d = 0; d < 4; d++) {
                int nr = row+dirs[d][0], nc = col+dirs[d][1];
                while (nr>=0&&nr<8&&nc>=0&&nc<8) {
                    char t = board[nr][nc];
                    if (t=='.') { moves[count][0]=nr; moves[count][1]=nc; count++; }
                    else { if (is_enemy(piece,t)) { moves[count][0]=nr; moves[count][1]=nc; count++; } break; }
                    nr+=dirs[d][0]; nc+=dirs[d][1];
                }
            }
            break;
        }
        case 'R': case 'r': {
            int dirs[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};
            for (int d = 0; d < 4; d++) {
                int nr = row+dirs[d][0], nc = col+dirs[d][1];
                while (nr>=0&&nr<8&&nc>=0&&nc<8) {
                    char t = board[nr][nc];
                    if (t=='.') { moves[count][0]=nr; moves[count][1]=nc; count++; }
                    else { if (is_enemy(piece,t)) { moves[count][0]=nr; moves[count][1]=nc; count++; } break; }
                    nr+=dirs[d][0]; nc+=dirs[d][1];
                }
            }
            break;
        }
        case 'Q': case 'q': {
            int dirs[8][2] = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
            for (int d = 0; d < 8; d++) {
                int nr = row+dirs[d][0], nc = col+dirs[d][1];
                while (nr>=0&&nr<8&&nc>=0&&nc<8) {
                    char t = board[nr][nc];
                    if (t=='.') { moves[count][0]=nr; moves[count][1]=nc; count++; }
                    else { if (is_enemy(piece,t)) { moves[count][0]=nr; moves[count][1]=nc; count++; } break; }
                    nr+=dirs[d][0]; nc+=dirs[d][1];
                }
            }
            break;
        }
        case 'K': case 'k': {
            int dirs[8][2] = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
            for (int i = 0; i < 8; i++) {
                int nr = row+dirs[i][0], nc = col+dirs[i][1];
                if (nr>=0&&nr<8&&nc>=0&&nc<8) {
                    char t = board[nr][nc];
                    if (t=='.'||is_enemy(piece,t)) { moves[count][0]=nr; moves[count][1]=nc; count++; }
                }
            }
            // Castling
            if (piece=='K' && row==7 && col==4 && !has_moved[0] && !is_in_check(board,0)) {
                if (!has_moved[3] && board[7][5]=='.' && board[7][6]=='.' &&
                    !is_square_attacked(board,7,5,1) && !is_square_attacked(board,7,6,1))
                    { moves[count][0]=7; moves[count][1]=6; count++; }
                if (!has_moved[2] && board[7][1]=='.' && board[7][2]=='.' && board[7][3]=='.' &&
                    !is_square_attacked(board,7,2,1) && !is_square_attacked(board,7,3,1))
                    { moves[count][0]=7; moves[count][1]=2; count++; }
            }
            if (piece=='k' && row==0 && col==4 && !has_moved[1] && !is_in_check(board,1)) {
                if (!has_moved[5] && board[0][5]=='.' && board[0][6]=='.' &&
                    !is_square_attacked(board,0,5,0) && !is_square_attacked(board,0,6,0))
                    { moves[count][0]=0; moves[count][1]=6; count++; }
                if (!has_moved[4] && board[0][1]=='.' && board[0][2]=='.' && board[0][3]=='.' &&
                    !is_square_attacked(board,0,2,0) && !is_square_attacked(board,0,3,0))
                    { moves[count][0]=0; moves[count][1]=2; count++; }
            }
            break;
        }
    }
    return count;
}

void suggest_moves(char board[8][8], int side) {
    int moves_list[200][5]; // fromRow, fromCol, toRow, toCol, score
    int move_count = 0;

    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            char piece = board[row][col];

            if (side == 0 && !is_white_piece(piece)) continue;
            if (side == 1 && !is_black_piece(piece)) continue;

            int moves[64][2];
            int count = generate_moves(board, row, col, moves);

            for (int i = 0; i < count; i++) {
                int tr = moves[i][0];
                int tc = moves[i][1];

                if (leaves_king_in_check(board, row, col, tr, tc, side)) continue;

                char temp[8][8];
                for (int a = 0; a < 8; a++)
                    for (int b = 0; b < 8; b++)
                        temp[a][b] = board[a][b];

                temp[tr][tc] = piece;
                temp[row][col] = '.';

                int score = minimax(temp, 2, -99999, 99999, side == 0 ? 0 : 1);

                moves_list[move_count][0] = row;
                moves_list[move_count][1] = col;
                moves_list[move_count][2] = tr;
                moves_list[move_count][3] = tc;
                moves_list[move_count][4] = score;
                move_count++;
            }
        }
    }

    if (move_count == 0) {
        printf("No moves available.\n");
        return;
    }

    // sort moves (simple bubble sort)
    for (int i = 0; i < move_count - 1; i++) {
        for (int j = i + 1; j < move_count; j++) {
            int better = (side == 0)
                ? (moves_list[j][4] > moves_list[i][4])
                : (moves_list[j][4] < moves_list[i][4]);

            if (better) {
                for (int k = 0; k < 5; k++) {
                    int temp = moves_list[i][k];
                    moves_list[i][k] = moves_list[j][k];
                    moves_list[j][k] = temp;
                }
            }
        }
    }

    printf("\nSuggested moves:\n");

    int limit = move_count < 3 ? move_count : 3;

    for (int i = 0; i < limit; i++) {
        char from_file = 'a' + moves_list[i][1];
        char to_file   = 'a' + moves_list[i][3];
        char from_rank = '8' - moves_list[i][0];
        char to_rank   = '8' - moves_list[i][2];

        printf("%d. %c%c --> %c%c (score: %d)\n",
               i + 1, from_file, from_rank, to_file, to_rank, moves_list[i][4]);
    }

    printf("\n");
}

int is_checkmate(char board[8][8], int side) {
    if (!is_in_check(board, side)) return 0;
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            char piece = board[row][col];
            if (piece == '.') continue;
            if (side == 0 && !is_white_piece(piece)) continue;
            if (side == 1 && !is_black_piece(piece)) continue;
            int moves[64][2];
            int count = generate_moves(board, row, col, moves);
            for (int i = 0; i < count; i++)
                if (!leaves_king_in_check(board, row, col, moves[i][0], moves[i][1], side))
                    return 0;
        }
    }
    return 1;
}

// Piece-Square Tables (from White's perspective)
// Black uses mirrored row: mirror_row = 7 - row

static const int pawn_table[8][8] = {
    { 0,  0,  0,  0,  0,  0,  0,  0},
    {50, 50, 50, 50, 50, 50, 50, 50},
    {10, 10, 20, 30, 30, 20, 10, 10},
    { 5,  5, 10, 25, 25, 10,  5,  5},
    { 0,  0,  0, 20, 20,  0,  0,  0},
    { 5, -5,-10,  0,  0,-10, -5,  5},
    { 5, 10, 10,-20,-20, 10, 10,  5},
    { 0,  0,  0,  0,  0,  0,  0,  0}
};

static const int knight_table[8][8] = {
    {-50,-40,-30,-30,-30,-30,-40,-50},
    {-40,-20,  0,  0,  0,  0,-20,-40},
    {-30,  0, 10, 15, 15, 10,  0,-30},
    {-30,  5, 15, 20, 20, 15,  5,-30},
    {-30,  0, 15, 20, 20, 15,  0,-30},
    {-30,  5, 10, 15, 15, 10,  5,-30},
    {-40,-20,  0,  5,  5,  0,-20,-40},
    {-50,-40,-30,-30,-30,-30,-40,-50}
};

static const int bishop_table[8][8] = {
    {-20,-10,-10,-10,-10,-10,-10,-20},
    {-10,  0,  0,  0,  0,  0,  0,-10},
    {-10,  0,  5, 10, 10,  5,  0,-10},
    {-10,  5,  5, 10, 10,  5,  5,-10},
    {-10,  0, 10, 10, 10, 10,  0,-10},
    {-10, 10, 10, 10, 10, 10, 10,-10},
    {-10,  5,  0,  0,  0,  0,  5,-10},
    {-20,-10,-10,-10,-10,-10,-10,-20}
};

static const int rook_table[8][8] = {
    { 0,  0,  0,  0,  0,  0,  0,  0},
    { 5, 10, 10, 10, 10, 10, 10,  5},
    {-5,  0,  0,  0,  0,  0,  0, -5},
    {-5,  0,  0,  0,  0,  0,  0, -5},
    {-5,  0,  0,  0,  0,  0,  0, -5},
    {-5,  0,  0,  0,  0,  0,  0, -5},
    {-5,  0,  0,  0,  0,  0,  0, -5},
    { 0,  0,  0,  5,  5,  0,  0,  0}
};

static const int queen_table[8][8] = {
    {-20,-10,-10, -5, -5,-10,-10,-20},
    {-10,  0,  0,  0,  0,  0,  0,-10},
    {-10,  0,  5,  5,  5,  5,  0,-10},
    { -5,  0,  5,  5,  5,  5,  0, -5},
    {  0,  0,  5,  5,  5,  5,  0, -5},
    {-10,  5,  5,  5,  5,  5,  0,-10},
    {-10,  0,  5,  0,  0,  0,  0,-10},
    {-20,-10,-10, -5, -5,-10,-10,-20}
};

static const int king_table[8][8] = {
    {-30,-40,-40,-50,-50,-40,-40,-30},
    {-30,-40,-40,-50,-50,-40,-40,-30},
    {-30,-40,-40,-50,-50,-40,-40,-30},
    {-30,-40,-40,-50,-50,-40,-40,-30},
    {-20,-30,-30,-40,-40,-30,-30,-20},
    {-10,-20,-20,-20,-20,-20,-20,-10},
    { 20, 20,  0,  0,  0,  0, 20, 20},
    { 20, 30, 10,  0,  0, 10, 30, 20}
};

// positional score for a piece at (row, col)
int positional_score(char piece, int row, int col) {
    int r = is_white_piece(piece) ? row : (7 - row); // mirror for black
    switch(piece) {
        case 'P': case 'p': return pawn_table[r][col];
        case 'N': case 'n': return knight_table[r][col];
        case 'B': case 'b': return bishop_table[r][col];
        case 'R': case 'r': return rook_table[r][col];
        case 'Q': case 'q': return queen_table[r][col];
        case 'K': case 'k': return king_table[r][col];
        default: return 0;
    }
}

// Count total legal moves for a side (mobility)
int count_mobility(char board[8][8], int side) {
    int total = 0;
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            char piece = board[row][col];
            if (side == 0 && !is_white_piece(piece)) continue;
            if (side == 1 && !is_black_piece(piece)) continue;
            int moves[64][2];
            int count = generate_moves(board, row, col, moves);
            for (int i = 0; i < count; i++)
                if (!leaves_king_in_check(board, row, col, moves[i][0], moves[i][1], side))
                    total++;
        }
    }
    return total;
}

// Center squares: d4(4,3) e4(4,4) d5(3,3) e5(3,4)
int center_bonus(char board[8][8]) {
    int center[4][2] = {{4,3},{4,4},{3,3},{3,4}};
    int score = 0;
    for (int i = 0; i < 4; i++) {
        char p = board[center[i][0]][center[i][1]];
        if (p == '.') continue;
        if (is_white_piece(p)) score += 10;
        else                   score -= 10;
    }
    return score;
}

// evaluation
int evaluate(char board[8][8]) {
    int score = 0;

    // 1. Material + piece-square tables
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            char p = board[i][j];
            if (p == '.') continue;
            int val = piece_value(p) * 100; // scale to centipawns
            int pos = positional_score(p, i, j);
            if (is_white_piece(p)) score += val + pos;
            else                   score -= val + pos;
        }
    }

    // 2. Mobility bonus (small weight)
    int white_moves = count_mobility(board, 0);
    int black_moves = count_mobility(board, 1);
    score += (white_moves - black_moves) * 2;

    // 3. King safety — penalty if in check
    if (is_in_check(board, 0)) score -= 50;
    if (is_in_check(board, 1)) score += 50;

    // 4. Center control
    score += center_bonus(board);

    return score;
}

// Minimax with alpha-beta pruning
// maximizing: 1 = white's turn, 0 = black's turn
int minimax(char board[8][8], int depth, int alpha, int beta, int maximizing) {
    if (depth == 0) return evaluate(board);

    int has_legal = 0;
    int side = maximizing ? 0 : 1;
    int best = maximizing ? -99999 : 99999;
    int pruned = 0;

    for (int row = 0; row < 8 && !pruned; row++) {
        for (int col = 0; col < 8 && !pruned; col++) {
            char piece = board[row][col];
            if (maximizing && !is_white_piece(piece)) continue;
            if (!maximizing && !is_black_piece(piece)) continue;

            int moves[64][2];
            int count = generate_moves(board, row, col, moves);

            for (int i = 0; i < count && !pruned; i++) {
                if (leaves_king_in_check(board, row, col, moves[i][0], moves[i][1], side)) continue;
                has_legal = 1;

                char temp[8][8];
                for (int a = 0; a < 8; a++)
                    for (int b = 0; b < 8; b++)
                        temp[a][b] = board[a][b];
                temp[moves[i][0]][moves[i][1]] = piece;
                temp[row][col] = '.';

                int score = minimax(temp, depth - 1, alpha, beta, !maximizing);

                if (maximizing) {
                    if (score > best) best = score;
                    if (best > alpha) alpha = best;
                } else {
                    if (score < best) best = score;
                    if (best < beta) beta = best;
                }
                if (beta <= alpha) pruned = 1;
            }
        }
    }

    if (!has_legal) return is_in_check(board, side) ? (maximizing ? -99999 : 99999) : 0;
    return best;
}

void ai_best_move(char board[8][8], int side,
                  int *best_from_row, int *best_from_col,
                  int *best_to_row,   int *best_to_col) {

    int best_score = (side == 0) ? -99999 : 99999;
    *best_from_row = -1;

    // collect all moves with the best score, pick randomly
    int candidates[200][4]; // [fromRow, fromCol, toRow, toCol]
    int cand_count = 0;

    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            char piece = board[row][col];
            if (side == 0 && !is_white_piece(piece)) continue;
            if (side == 1 && !is_black_piece(piece)) continue;

            int moves[64][2];
            int count = generate_moves(board, row, col, moves);

            for (int i = 0; i < count; i++) {
                if (leaves_king_in_check(board, row, col, moves[i][0], moves[i][1], side)) continue;

                char temp[8][8];
                for (int a = 0; a < 8; a++)
                    for (int b = 0; b < 8; b++)
                        temp[a][b] = board[a][b];
                temp[moves[i][0]][moves[i][1]] = piece;
                temp[row][col] = '.';

                int score = minimax(temp, 3, -99999, 99999, side == 0 ? 0 : 1);

                if ((side == 0 && score > best_score) ||
                    (side == 1 && score < best_score)) {
                    best_score = score;
                    cand_count = 0; // reset candidates
                }
                if (score == best_score) {
                    if (cand_count < 200) {
                        candidates[cand_count][0] = row;
                        candidates[cand_count][1] = col;
                        candidates[cand_count][2] = moves[i][0];
                        candidates[cand_count][3] = moves[i][1];
                        cand_count++;
                    }
                }
            }
        }
    }

    if (cand_count > 0) {
        // pick randomly among equally good moves
        int pick = rand() % cand_count;
        *best_from_row = candidates[pick][0];
        *best_from_col = candidates[pick][1];
        *best_to_row   = candidates[pick][2];
        *best_to_col   = candidates[pick][3];
    }
}

void printBoard(char board[8][8]) {
    printf("\n");
    printf("\n [ a b c d e f g h ]\n\n");
    for (int i = 0; i < 8; i++) {
        printf("%d  ", 8 - i);
        for (int j = 0; j < 8; j++) printf("%c ", board[i][j]);
        printf("\n");
    }
    printf("\n [ a b c d e f g h ]\n");
    printf("____________________\n");
    printf("\nType 0 to exit\n");
}

void setupCustomPosition(char board[8][8]) {
    for (int i = 0; i < 8; i++)
        for (int j = 0; j < 8; j++)
            board[i][j] = '.';

    printf("\nEnter pieces as a slash-separated string.\n");
    printf("Format: <piece><file><rank>/...  e.g.  Ke1/ke8/Qd1/pa2/pb2\n");
    printf("Capital = white, lowercase = black\n\n");

    char input[200];
    printf("Enter position: ");
    scanf("%s", input);

    char *token = strtok(input, "/");
    while (token != NULL) {
        if (strlen(token) != 3) { printf("Skipping: %s\n", token); token = strtok(NULL, "/"); continue; }
        char piece = token[0];
        int col = token[1] - 'a';
        int row = '8' - token[2];
        if (!strchr("RNBQKPrnbqkp", piece)) { printf("Invalid piece '%c'\n", piece); token = strtok(NULL, "/"); continue; }
        if (row < 0 || row > 7 || col < 0 || col > 7) { printf("Invalid square '%s'\n", token); token = strtok(NULL, "/"); continue; }
        board[row][col] = piece;
        token = strtok(NULL, "/");
    }

    for (int i = 0; i < 6; i++) has_moved[i] = 1;
    printBoard(board);
}

void update_castling_flags(char piece, int fromRow, int fromCol) {
    if (piece == 'K') has_moved[0] = 1;
    if (piece == 'k') has_moved[1] = 1;
    if (piece == 'R' && fromRow == 7 && fromCol == 0) has_moved[2] = 1;
    if (piece == 'R' && fromRow == 7 && fromCol == 7) has_moved[3] = 1;
    if (piece == 'r' && fromRow == 0 && fromCol == 0) has_moved[4] = 1;
    if (piece == 'r' && fromRow == 0 && fromCol == 7) has_moved[5] = 1;
}

void execute_move(char board[8][8], char piece, int row, int col, int newRow, int newCol) {
    if ((piece == 'K' || piece == 'k') && abs(newCol - col) == 2) {
        if (newCol == 6) { board[row][5] = board[row][7]; board[row][7] = '.'; printf("Castled kingside!\n"); }
        else             { board[row][3] = board[row][0]; board[row][0] = '.'; printf("Castled queenside!\n"); }
    }
    update_castling_flags(piece, row, col);
    board[newRow][newCol] = piece;
    board[row][col] = '.';
}

int main() {
    char board[8][8] = {
        {'r','n','b','q','k','b','n','r'},
        {'p','p','p','p','p','p','p','p'},
        {'.','.','.','.','.','.','.','.'},
        {'.','.','.','.','.','.','.','.'},
        {'.','.','.','.','.','.','.','.'},
        {'.','.','.','.','.','.','.','.'},
        {'P','P','P','P','P','P','P','P'},
        {'R','N','B','Q','K','B','N','R'}
    };

    int turn = 0;
    int check = 0;
    int ai_side = -1; // -1 = 2 player, 0 = AI plays white, 1 = AI plays black

    printf("======================\n");
    printf("   Welcome to Chess!  \n");
    printf("======================\n");
    printf("1. New game (2 player)\n");
    printf("2. Play vs Computer\n");
    printf("3. Continue a game (custom position)\n");
    printf("Choose: ");
    int mode;
    scanf("%d", &mode);

    if (mode == 2) {
        printf("You play as (0 = white, 1 = black): ");
        int player_side;
        scanf("%d", &player_side);
        ai_side = 1 - player_side; // AI is the other side
        printf("Computer is thinking at depth 3...\n");
    } else if (mode == 3) {
        setupCustomPosition(board);
        printf("\nWhich side goes first? (0 = white, 1 = black): ");
        scanf("%d", &turn);
        if (turn != 0 && turn != 1) { printf("Invalid, defaulting to white.\n"); turn = 0; }
    }

    while (1) {
        printBoard(board);

        if (check) {
            Beep(650, 500); Beep(900, 500); Beep(400, 500);
            printf("*** CHECK! ***\n");
        }

        if (turn == 0) printf("It's WHITE's turn!\n");
        else           printf("It's BLACK's turn!\n");

        // ── AI turn ──
        if (turn == ai_side) {
            printf("Computer is thinking...\n");
            int fr, fc, tr, tc;
            ai_best_move(board, ai_side, &fr, &fc, &tr, &tc);
            if (fr == -1) { printf("Computer has no moves!\n"); break; }

            char piece = board[fr][fc];
            char from_file = 'a' + fc, to_file = 'a' + tc;
            char from_rank = '8' - fr, to_rank = '8' - tr;
            printf("Computer plays: %c%c -> %c%c\n", from_file, from_rank, to_file, to_rank);

            execute_move(board, piece, fr, fc, tr, tc);
            turn = 1 - turn;

            if (is_in_check(board, turn)) {
                if (is_checkmate(board, turn)) {
                    printBoard(board);
                    printf("\n*** CHECKMATE! %s wins! ***\n", turn == 0 ? "BLACK" : "WHITE");
                    Beep(500,300); Beep(400,300); Beep(300,600);
                    break;
                }
                check = 1;
            } else { check = 0; }
            continue;
        }

        // Player turn
        char input[3];
        printf("Enter hp for help\n");
        printf("Select piece (e.g. g1): ");
        scanf("%s", input);

        // Help
        if (strcmp(input, "hp") == 0) {
            suggest_moves(board, turn);
            continue;
        }

        if (input[0] == '0') { printf("Exitting the game...."); break; }

        int col = input[0] - 'a';
        int row = '8' - input[1];
        char piece = board[row][col];

        if (turn == 0) {
            if (!is_white_piece(piece)) { printf("You can only select WHITE pieces!\n"); continue; }
        } else {
            if (!is_black_piece(piece)) { printf("You can only select BLACK pieces!\n"); continue; }
        }

        if (piece == '.') { printf("No piece at this position!\n"); continue; }

        int validMoves[64][2];
        int count = generate_moves(board, row, col, validMoves);

        int legalMoves[64][2];
        int legalCount = 0;
        for (int i = 0; i < count; i++) {
            if (!leaves_king_in_check(board, row, col, validMoves[i][0], validMoves[i][1], turn)) {
                legalMoves[legalCount][0] = validMoves[i][0];
                legalMoves[legalCount][1] = validMoves[i][1];
                legalCount++;
            }
        }

        if (legalCount == 0) { printf("No legal moves for this piece!\n"); continue; }

        printf("Possible moves:\n");
        for (int i = 0; i < legalCount; i++) {
            char file = 'a' + legalMoves[i][1];
            char rank = '8' - legalMoves[i][0];
            printf("%d. %c%c\n", i + 1, file, rank);
        }

        int choice;
        printf("Choose move (1-%d): ", legalCount);
        scanf("%d", &choice);

        if (choice < 1 || choice > legalCount) { printf("Invalid choice!\n"); continue; }

        int newRow = legalMoves[choice - 1][0];
        int newCol = legalMoves[choice - 1][1];

        execute_move(board, piece, row, col, newRow, newCol);
        turn = 1 - turn;

        if (is_in_check(board, turn)) {
            if (is_checkmate(board, turn)) {
                printBoard(board);
                printf("\n*** CHECKMATE! %s wins! ***\n", turn == 0 ? "BLACK" : "WHITE");
                Beep(500,300); Beep(400,300); Beep(300,600);
                break;
            }
            check = 1;
        } else { check = 0; }
    }

    printf("\nThanks for playin mate!\n");
    return 0;
}