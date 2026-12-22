#include "PieceRules.h"

#include <cstdlib>

namespace xq {
namespace {

int sign(int value)
{
    return (value > 0) - (value < 0);
}

bool isInPalace(Side side, const Position& position)
{
    if (position.x < 3 || position.x > 5) {
        return false;
    }
    if (side == Side::Red) {
        return position.y >= 7 && position.y <= 9;
    }
    if (side == Side::Black) {
        return position.y >= 0 && position.y <= 2;
    }
    return false;
}

bool isStraightMove(const Move& move)
{
    return move.from.x == move.to.x || move.from.y == move.to.y;
}

// 统计同一直线上起点与终点之间的棋子，不包含两个端点。
int countPiecesBetween(const Board& board, const Move& move)
{
    if (!isStraightMove(move)) {
        return -1;
    }

    const int stepX = sign(move.to.x - move.from.x);
    const int stepY = sign(move.to.y - move.from.y);
    int x = move.from.x + stepX;
    int y = move.from.y + stepY;
    int count = 0;

    while (x != move.to.x || y != move.to.y) {
        if (!board.at(Position{x, y}).isEmpty()) {
            ++count;
        }
        x += stepX;
        y += stepY;
    }
    return count;
}

} // namespace

bool GeneralRule::canMove(const Board& board, const Move& move) const
{
    const Piece general = board.at(move.from);
    const Piece target = board.at(move.to);
    const int dx = std::abs(move.to.x - move.from.x);
    const int dy = std::abs(move.to.y - move.from.y);

    // 将帅可以在同一直线上且无阻隔时“飞将”吃对方将帅。
    if (target.type == PieceType::General
        && target.side != general.side
        && move.from.x == move.to.x
        && countPiecesBetween(board, move) == 0) {
        return true;
    }

    return dx + dy == 1 && isInPalace(general.side, move.to);
}

bool AdvisorRule::canMove(const Board& board, const Move& move) const
{
    const Piece advisor = board.at(move.from);
    const int dx = std::abs(move.to.x - move.from.x);
    const int dy = std::abs(move.to.y - move.from.y);
    return dx == 1 && dy == 1 && isInPalace(advisor.side, move.to);
}

bool ElephantRule::canMove(const Board& board, const Move& move) const
{
    const Piece elephant = board.at(move.from);
    const int dx = move.to.x - move.from.x;
    const int dy = move.to.y - move.from.y;

    if (std::abs(dx) != 2 || std::abs(dy) != 2) {
        return false;
    }

    // 相不能过河到 y <= 4，象不能过河到 y >= 5。
    if (elephant.side == Side::Red && move.to.y < 5) {
        return false;
    }
    if (elephant.side == Side::Black && move.to.y > 4) {
        return false;
    }

    const Position eye{move.from.x + dx / 2, move.from.y + dy / 2};
    return board.at(eye).isEmpty();
}

bool HorseRule::canMove(const Board& board, const Move& move) const
{
    const int dx = move.to.x - move.from.x;
    const int dy = move.to.y - move.from.y;
    Position leg = move.from;

    if (std::abs(dx) == 2 && std::abs(dy) == 1) {
        leg.x += sign(dx); // 横向先移动一格的位置是马腿。
    } else if (std::abs(dx) == 1 && std::abs(dy) == 2) {
        leg.y += sign(dy); // 纵向先移动一格的位置是马腿。
    } else {
        return false;
    }

    return board.at(leg).isEmpty();
}

bool RookRule::canMove(const Board& board, const Move& move) const
{
    return isStraightMove(move) && countPiecesBetween(board, move) == 0;
}

bool CannonRule::canMove(const Board& board, const Move& move) const
{
    if (!isStraightMove(move)) {
        return false;
    }

    const int screens = countPiecesBetween(board, move);
    const Piece target = board.at(move.to);
    if (target.isEmpty()) {
        return screens == 0; // 不吃子时不能隔子移动。
    }
    return screens == 1; // 吃子时必须恰好有一个炮架。
}

bool PawnRule::canMove(const Board& board, const Move& move) const
{
    const Piece pawn = board.at(move.from);
    const int dx = move.to.x - move.from.x;
    const int dy = move.to.y - move.from.y;
    const int forward = pawn.side == Side::Red ? -1 : 1;

    if (dx == 0 && dy == forward) {
        return true;
    }

    // 兵卒过河后可以平移，但任何情况下都不能后退。
    const bool crossedRiver = pawn.side == Side::Red
        ? move.from.y <= 4
        : move.from.y >= 5;
    return crossedRiver && std::abs(dx) == 1 && dy == 0;
}

RuleEngine::RuleEngine()
{
    rules_.emplace(PieceType::General, std::make_unique<GeneralRule>());
    rules_.emplace(PieceType::Advisor, std::make_unique<AdvisorRule>());
    rules_.emplace(PieceType::Elephant, std::make_unique<ElephantRule>());
    rules_.emplace(PieceType::Horse, std::make_unique<HorseRule>());
    rules_.emplace(PieceType::Rook, std::make_unique<RookRule>());
    rules_.emplace(PieceType::Cannon, std::make_unique<CannonRule>());
    rules_.emplace(PieceType::Pawn, std::make_unique<PawnRule>());
}

bool RuleEngine::isPseudoLegal(const Board& board, const Move& move) const
{
    if (!isInsideBoard(move.from) || !isInsideBoard(move.to)
        || move.from == move.to) {
        return false;
    }

    const Piece source = board.at(move.from);
    const Piece target = board.at(move.to);
    if (source.isEmpty() || source.side == Side::None) {
        return false;
    }
    if (target.side == source.side) {
        return false;
    }

    const auto iterator = rules_.find(source.type);
    return iterator != rules_.end() && iterator->second->canMove(board, move);
}

bool RuleEngine::isLegalMove(const Board& board, Side side, const Move& move) const
{
    const Piece source = board.at(move.from);
    if (source.side != side || !isPseudoLegal(board, move)) {
        return false;
    }

    // 在副本上试走，不污染真实棋盘，也不切换真实对局轮次。
    Board trial = board;
    trial.applyMove(move);
    return !isInCheck(trial, side);
}

bool RuleEngine::generalsFaceEachOther(const Board& board) const
{
    const auto redGeneral = board.findGeneral(Side::Red);
    const auto blackGeneral = board.findGeneral(Side::Black);
    if (!redGeneral || !blackGeneral || redGeneral->x != blackGeneral->x) {
        return false;
    }

    const Move sightLine{*redGeneral, *blackGeneral};
    return countPiecesBetween(board, sightLine) == 0;
}

bool RuleEngine::isInCheck(const Board& board, Side side) const
{
    const auto general = board.findGeneral(side);
    if (!general) {
        return true;
    }

    // 将帅照面也视为将帅受到攻击，禁止任何一方主动形成这种局面。
    if (generalsFaceEachOther(board)) {
        return true;
    }

    const Side enemy = oppositeSide(side);
    for (int index = 0; index < kBoardSize; ++index) {
        const Position from = toPosition(index);
        if (board.at(from).side != enemy) {
            continue;
        }

        const Move attack{from, *general};
        if (isPseudoLegal(board, attack)) {
            return true;
        }
    }
    return false;
}

std::vector<Move> RuleEngine::legalMovesForPiece(const Board& board,
                                                  Side side,
                                                  const Position& from) const
{
    std::vector<Move> result;
    if (board.at(from).side != side) {
        return result;
    }

    for (int y = 0; y < kBoardRows; ++y) {
        for (int x = 0; x < kBoardColumns; ++x) {
            const Move candidate{from, Position{x, y}};
            if (isLegalMove(board, side, candidate)) {
                result.push_back(candidate);
            }
        }
    }
    return result;
}

std::vector<Move> RuleEngine::allLegalMoves(const Board& board, Side side) const
{
    std::vector<Move> result;
    for (int index = 0; index < kBoardSize; ++index) {
        const Position from = toPosition(index);
        if (board.at(from).side != side) {
            continue;
        }
        std::vector<Move> moves = legalMovesForPiece(board, side, from);
        result.insert(result.end(), moves.begin(), moves.end());
    }
    return result;
}

} // namespace xq
