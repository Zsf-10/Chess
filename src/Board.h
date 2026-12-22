#ifndef BOARD_H
#define BOARD_H

#include "ChessTypes.h"

#include <array>
#include <optional>

namespace xq {

// Board 只负责保存九十个交叉点，不判断任何走法。
// 数据通过 at/setPiece 访问，避免界面直接修改内部数组。
class Board {
public:
    Board();

    void clear();
    void resetToInitialPosition();
    Piece at(const Position& position) const;
    void setPiece(const Position& position, const Piece& piece);
    void applyMove(const Move& move);
    std::optional<Position> findGeneral(Side side) const;
    int pieceCount(Side side) const;
    std::string positionKey(Side currentSide) const;

private:
    std::array<Piece, kBoardSize> squares_;
};

} // namespace xq

#endif // BOARD_H
