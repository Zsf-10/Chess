#include "ChessTypes.h"

#include <sstream>

namespace xq {

bool Position::operator==(const Position& other) const
{
    return x == other.x && y == other.y;
}

bool Position::operator!=(const Position& other) const
{
    return !(*this == other);
}

bool Piece::isEmpty() const
{
    return side == Side::None || type == PieceType::None;
}

bool Piece::operator==(const Piece& other) const
{
    return side == other.side && type == other.type;
}

bool Move::operator==(const Move& other) const
{
    return from == other.from && to == other.to;
}

bool isInsideBoard(const Position& position)
{
    return position.x >= 0 && position.x < kBoardColumns
        && position.y >= 0 && position.y < kBoardRows;
}

int toIndex(const Position& position)
{
    return position.y * kBoardColumns + position.x;
}

Position toPosition(int index)
{
    return Position{index % kBoardColumns, index / kBoardColumns};
}

Side oppositeSide(Side side)
{
    if (side == Side::Red) {
        return Side::Black;
    }
    if (side == Side::Black) {
        return Side::Red;
    }
    return Side::None;
}

std::string sideName(Side side)
{
    switch (side) {
    case Side::Red:
        return "红方";
    case Side::Black:
        return "黑方";
    default:
        return "无";
    }
}

std::string pieceName(PieceType type, Side side)
{
    switch (type) {
    case PieceType::General:
        return side == Side::Red ? "帅" : "将";
    case PieceType::Advisor:
        return side == Side::Red ? "仕" : "士";
    case PieceType::Elephant:
        return side == Side::Red ? "相" : "象";
    case PieceType::Horse:
        return "马";
    case PieceType::Rook:
        return "车";
    case PieceType::Cannon:
        return side == Side::Red ? "炮" : "砲";
    case PieceType::Pawn:
        return side == Side::Red ? "兵" : "卒";
    default:
        return "空";
    }
}

std::string positionText(const Position& position)
{
    if (!isInsideBoard(position)) {
        return "无效位置";
    }
    std::ostringstream output;
    output << "第" << (position.x + 1) << "列，第" << (position.y + 1) << "行";
    return output.str();
}

std::string moveText(const MoveRecord& record)
{
    std::ostringstream output;
    output << pieceName(record.movedPiece.type, record.movedPiece.side)
           << "  (" << (record.move.from.x + 1) << ',' << (record.move.from.y + 1)
           << ") → (" << (record.move.to.x + 1) << ',' << (record.move.to.y + 1) << ')';
    if (!record.capturedPiece.isEmpty()) {
        output << "  吃" << pieceName(record.capturedPiece.type,
                                      record.capturedPiece.side);
    }
    return output.str();
}

std::string statusText(GameStatus status)
{
    switch (status) {
    case GameStatus::Ready:
        return "尚未开始";
    case GameStatus::Playing:
        return "对局进行中";
    case GameStatus::RedWon:
        return "红方获胜";
    case GameStatus::BlackWon:
        return "黑方获胜";
    case GameStatus::Draw:
        return "和棋";
    default:
        return "未知状态";
    }
}

} // namespace xq
