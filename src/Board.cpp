#include "Board.h"

namespace xq {

Board::Board()
{
    clear();
}

void Board::clear()
{
    squares_.fill(Piece{});
}

Piece Board::at(const Position& position) const
{
    if (!isInsideBoard(position)) {
        return Piece{};
    }
    return squares_.at(static_cast<std::size_t>(toIndex(position)));
}

void Board::setPiece(const Position& position, const Piece& piece)
{
    if (isInsideBoard(position)) {
        squares_.at(static_cast<std::size_t>(toIndex(position))) = piece;
    }
}

void Board::applyMove(const Move& move)
{
    if (!isInsideBoard(move.from) || !isInsideBoard(move.to)) {
        return;
    }
    const Piece movingPiece = at(move.from);
    setPiece(move.to, movingPiece);
    setPiece(move.from, Piece{});
}

std::optional<Position> Board::findGeneral(Side side) const
{
    for (int index = 0; index < kBoardSize; ++index) {
        const Position position = toPosition(index);
        const Piece piece = at(position);
        if (piece.side == side && piece.type == PieceType::General) {
            return position;
        }
    }
    return std::nullopt;
}

int Board::pieceCount(Side side) const
{
    int count = 0;
    for (const Piece& piece : squares_) {
        if (piece.side == side) {
            ++count;
        }
    }
    return count;
}

void Board::resetToInitialPosition()
{
    clear();

    const PieceType backRank[kBoardColumns] = {
        PieceType::Rook,
        PieceType::Horse,
        PieceType::Elephant,
        PieceType::Advisor,
        PieceType::General,
        PieceType::Advisor,
        PieceType::Elephant,
        PieceType::Horse,
        PieceType::Rook
    };

    // 黑方位于棋盘上端，红方位于棋盘下端。
    for (int x = 0; x < kBoardColumns; ++x) {
        setPiece(Position{x, 0}, Piece{Side::Black, backRank[x]});
        setPiece(Position{x, 9}, Piece{Side::Red, backRank[x]});
    }

    for (int x : {1, 7}) {
        setPiece(Position{x, 2}, Piece{Side::Black, PieceType::Cannon});
        setPiece(Position{x, 7}, Piece{Side::Red, PieceType::Cannon});
    }

    for (int x = 0; x < kBoardColumns; x += 2) {
        setPiece(Position{x, 3}, Piece{Side::Black, PieceType::Pawn});
        setPiece(Position{x, 6}, Piece{Side::Red, PieceType::Pawn});
    }
}

} // namespace xq
