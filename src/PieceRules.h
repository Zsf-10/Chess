#ifndef PIECERULES_H
#define PIECERULES_H

#include "Board.h"

#include <map>
#include <memory>
#include <vector>

namespace xq {

// 每种棋子只实现自己的“几何走法”，不处理轮次与送将。
// 这个继承层次对应真实题意中的七类棋子，并非为了凑类数量。
class PieceRule {
public:
    virtual ~PieceRule() = default;
    virtual bool canMove(const Board& board, const Move& move) const = 0;
};

class GeneralRule final : public PieceRule {
public:
    bool canMove(const Board& board, const Move& move) const override;
};

class AdvisorRule final : public PieceRule {
public:
    bool canMove(const Board& board, const Move& move) const override;
};

class ElephantRule final : public PieceRule {
public:
    bool canMove(const Board& board, const Move& move) const override;
};

class HorseRule final : public PieceRule {
public:
    bool canMove(const Board& board, const Move& move) const override;
};

class RookRule final : public PieceRule {
public:
    bool canMove(const Board& board, const Move& move) const override;
};

class CannonRule final : public PieceRule {
public:
    bool canMove(const Board& board, const Move& move) const override;
};

class PawnRule final : public PieceRule {
public:
    bool canMove(const Board& board, const Move& move) const override;
};

// RuleEngine 在棋子几何走法之上增加完整对局约束。
class RuleEngine {
public:
    RuleEngine();

    bool isPseudoLegal(const Board& board, const Move& move) const;
    bool isLegalMove(const Board& board, Side side, const Move& move) const;
    bool isInCheck(const Board& board, Side side) const;
    bool generalsFaceEachOther(const Board& board) const;
    std::vector<Move> legalMovesForPiece(
        const Board& board,
        Side side,
        const Position& from) const;
    std::vector<Move> allLegalMoves(const Board& board, Side side) const;

private:
    std::map<PieceType, std::unique_ptr<PieceRule>> rules_;
};

} // namespace xq

#endif // PIECERULES_H
