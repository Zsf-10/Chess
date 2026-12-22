#include "ChessGame.h"

namespace xq {

ChessGame::ChessGame()
    : currentSide_(Side::Red)
    , status_(GameStatus::Ready)
{
    board_.resetToInitialPosition();
}

void ChessGame::startNewGame()
{
    board_.resetToInitialPosition();
    currentSide_ = Side::Red;
    status_ = GameStatus::Playing;
    history_.clear();
    lastMove_.reset();
}

void ChessGame::clearToReady()
{
    board_.resetToInitialPosition();
    currentSide_ = Side::Red;
    status_ = GameStatus::Ready;
    history_.clear();
    lastMove_.reset();
}

bool ChessGame::makeMove(const Position& from,
                         const Position& to,
                         std::string* errorMessage)
{
    if (status_ != GameStatus::Playing) {
        return setError(errorMessage, "请先开始新对局。");
    }

    const Move move{from, to};
    const Piece movingPiece = board_.at(from);
    if (movingPiece.isEmpty()) {
        return setError(errorMessage, "起点没有棋子。");
    }
    if (movingPiece.side != currentSide_) {
        return setError(errorMessage, "当前应由" + sideName(currentSide_) + "行棋。");
    }
    if (!rules_.isLegalMove(board_, currentSide_, move)) {
        return setError(errorMessage, "该走法不符合规则，或会使己方将帅被将军。");
    }

    MoveRecord record;
    record.move = move;
    record.movedPiece = movingPiece;
    record.capturedPiece = board_.at(to);
    record.side = currentSide_;
    record.fullMoveNumber = static_cast<int>(history_.size() / 2) + 1;

    board_.applyMove(move);
    history_.push_back(record);
    lastMove_ = move;

    const Side movingSide = currentSide_;
    currentSide_ = oppositeSide(currentSide_);
    updateResultAfterMove(movingSide);
    return true;
}

void ChessGame::updateResultAfterMove(Side movingSide)
{
    const Side defendingSide = oppositeSide(movingSide);

    // 中国象棋中无合法着法的一方判负，包括被将死与困毙。
    const bool generalMissing = !board_.findGeneral(defendingSide).has_value();
    if (generalMissing || rules_.allLegalMoves(board_, defendingSide).empty()) {
        status_ = movingSide == Side::Red ? GameStatus::RedWon : GameStatus::BlackWon;
    }
}

bool ChessGame::loadPosition(const Board& board,
                             Side currentSide,
                             std::string* errorMessage)
{
    if (currentSide != Side::Red && currentSide != Side::Black) {
        return setError(errorMessage, "行棋方必须是红方或黑方。");
    }
    if (!board.findGeneral(Side::Red) || !board.findGeneral(Side::Black)) {
        return setError(errorMessage, "局面必须同时包含红帅和黑将。");
    }
    if (rules_.generalsFaceEachOther(board)) {
        return setError(errorMessage, "导入局面中将帅直接照面，无法开始。");
    }

    board_ = board;
    currentSide_ = currentSide;
    status_ = GameStatus::Playing;
    history_.clear();
    lastMove_.reset();

    // 允许导入残局；若行棋方已经无棋可走，立即给出结果。
    if (rules_.allLegalMoves(board_, currentSide_).empty()) {
        status_ = currentSide_ == Side::Red ? GameStatus::BlackWon : GameStatus::RedWon;
    }
    return true;
}

bool ChessGame::loadGame(const Board& board,
                         Side currentSide,
                         const std::vector<Move>& history,
                         std::string* errorMessage)
{
    if (history.empty()) {
        return loadPosition(board, currentSide, errorMessage);
    }

    if (currentSide != Side::Red && currentSide != Side::Black) {
        return setError(errorMessage, "文件中的行棋方无效。");
    }
    if (!board.findGeneral(Side::Red) || !board.findGeneral(Side::Black)) {
        return setError(errorMessage, "保存的局面必须同时包含红帅和黑将。");
    }

    // 从标准开局逐步重放，借助 makeMove 重新检查每一步的合法性。
    ChessGame replayed;
    replayed.startNewGame();
    for (std::size_t index = 0; index < history.size(); ++index) {
        std::string moveError;
        if (!replayed.makeMove(history[index].from, history[index].to, &moveError)) {
            return setError(errorMessage, "第 " + std::to_string(index + 1)
                                + " 条历史着法无法重放：" + moveError);
        }
    }

    // 文件中的布局必须与重放结果完全相同，不能只凭历史记录信任文件。
    for (int square = 0; square < kBoardSize; ++square) {
        const Position position = toPosition(square);
        if (!(replayed.board_.at(position) == board.at(position))) {
            return setError(errorMessage, "历史着法与保存的棋盘布局不一致，文件可能已损坏。");
        }
    }
    if (replayed.currentSide_ != currentSide) {
        return setError(errorMessage, "历史着法与保存的当前行棋方不一致。");
    }

    // 只接管对局数据。rules_ 中的 unique_ptr 不复制，也不重新构造。
    board_ = replayed.board_;
    currentSide_ = replayed.currentSide_;
    status_ = replayed.status_;
    history_ = replayed.history_;
    lastMove_ = replayed.lastMove_;
    return true;
}

const Board& ChessGame::board() const
{
    return board_;
}

Side ChessGame::currentSide() const
{
    return currentSide_;
}

GameStatus ChessGame::status() const
{
    return status_;
}

const std::vector<MoveRecord>& ChessGame::history() const
{
    return history_;
}

const std::optional<Move>& ChessGame::lastMove() const
{
    return lastMove_;
}

const RuleEngine& ChessGame::rules() const
{
    return rules_;
}

bool ChessGame::isInCheck(Side side) const
{
    return rules_.isInCheck(board_, side);
}

bool ChessGame::isPlaying() const
{
    return status_ == GameStatus::Playing;
}

int ChessGame::moveCount() const
{
    return static_cast<int>(history_.size());
}

bool ChessGame::setError(std::string* target, const std::string& text)
{
    if (target != nullptr) {
        *target = text;
    }
    return false;
}

} // namespace xq
