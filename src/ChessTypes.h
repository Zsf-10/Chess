#ifndef CHESSTYPES_H
#define CHESSTYPES_H

#include <string>

namespace xq {

// 棋盘固定为九列十行。x 表示列，y 表示行。
// (0, 0) 位于黑方底线左侧，(8, 9) 位于红方底线右侧。
constexpr int kBoardColumns = 9;
constexpr int kBoardRows = 10;
constexpr int kBoardSize = kBoardColumns * kBoardRows;

enum class Side {
    None,
    Red,
    Black
};

enum class PieceType {
    None,
    General,
    Advisor,
    Elephant,
    Horse,
    Rook,
    Cannon,
    Pawn
};

struct Position {
    int x = -1;
    int y = -1;

    bool operator==(const Position& other) const;
    bool operator!=(const Position& other) const;
};

struct Piece {
    Side side = Side::None;
    PieceType type = PieceType::None;

    bool isEmpty() const;
    bool operator==(const Piece& other) const;
};

struct Move {
    Position from;
    Position to;

    bool operator==(const Move& other) const;
};

enum class GameStatus {
    Ready,
    Playing,
    RedWon,
    BlackWon,
    Draw
};

// MoveRecord 保存一步棋及撤销所需的状态。
// capturedPiece 用于恢复被吃棋子，statusBefore 用于终局后悔棋。
struct MoveRecord {
    Move move;
    Piece movedPiece;
    Piece capturedPiece;
    Side side = Side::None;
    int fullMoveNumber = 1;
    bool gaveCheck = false;
    GameStatus statusBefore = GameStatus::Playing;
};

bool isInsideBoard(const Position& position);
int toIndex(const Position& position);
Position toPosition(int index);
Side oppositeSide(Side side);
std::string sideName(Side side);
std::string pieceName(PieceType type, Side side);
std::string positionText(const Position& position);
std::string moveText(const MoveRecord& record);
std::string statusText(GameStatus status);

} // namespace xq

#endif // CHESSTYPES_H
