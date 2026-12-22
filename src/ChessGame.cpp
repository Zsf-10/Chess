#include "ChessGame.h"

#include <algorithm>

namespace xq {

ChessGame::ChessGame()
    : openingSide_(Side::Red)
    , currentSide_(Side::Red)
    , status_(GameStatus::Ready)
{
    board_.resetToInitialPosition();
    openingBoard_ = board_;
    resetTracking();
}

void ChessGame::resetTracking()
{
    history_.clear();
    capturedPieces_.clear();
    resultDetail_.clear();
    drawOfferingSide_ = Side::None;
    lastMove_.reset();
    positionKeys_.clear();
    positionKeys_.push_back(board_.positionKey(currentSide_));
}

void ChessGame::startNewGame()
{
    board_.resetToInitialPosition();
    openingBoard_ = board_;
    openingSide_ = Side::Red;
    currentSide_ = Side::Red;
    status_ = GameStatus::Playing;
    resetTracking();
}

void ChessGame::clearToReady()
{
    board_.resetToInitialPosition();
    openingBoard_ = board_;
    openingSide_ = Side::Red;
    currentSide_ = Side::Red;
    status_ = GameStatus::Ready;
    resetTracking();
}

bool ChessGame::makeMove(const Position& from,
                         const Position& to,
                         std::string* errorMessage)
{
    if (status_ != GameStatus::Playing) {
        return setError(errorMessage, "当前对局不能行棋，请开始新对局或悔棋。");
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
    record.statusBefore = status_;

    board_.applyMove(move);
    const Side movingSide = currentSide_;
    const Side defendingSide = oppositeSide(movingSide);
    record.gaveCheck = rules_.isInCheck(board_, defendingSide);
    if (!record.capturedPiece.isEmpty()) {
        capturedPieces_.push_back(record.capturedPiece);
    }

    history_.push_back(record);
    drawOfferingSide_ = Side::None; // 一方走子后，旧的求和提议失效。
    lastMove_ = move;
    currentSide_ = defendingSide;
    positionKeys_.push_back(board_.positionKey(currentSide_));
    updateResultAfterMove(movingSide);
    return true;
}

bool ChessGame::undoMove(std::string* errorMessage)
{
    if (history_.empty()) {
        return setError(errorMessage, "当前没有可以撤销的着法。");
    }

    const MoveRecord record = history_.back();
    board_.setPiece(record.move.from, record.movedPiece);
    board_.setPiece(record.move.to, record.capturedPiece);
    currentSide_ = record.side;
    status_ = record.statusBefore;
    resultDetail_.clear();
    drawOfferingSide_ = Side::None;

    history_.pop_back();
    if (!record.capturedPiece.isEmpty() && !capturedPieces_.empty()) {
        capturedPieces_.pop_back();
    }
    if (positionKeys_.size() > 1) {
        positionKeys_.pop_back();
    }

    if (history_.empty()) {
        lastMove_.reset();
    } else {
        lastMove_ = history_.back().move;
    }
    return true;
}

bool ChessGame::resign(Side losingSide, std::string* errorMessage)
{
    if (status_ != GameStatus::Playing) {
        return setError(errorMessage, "只有进行中的对局可以认输。");
    }
    if (losingSide != Side::Red && losingSide != Side::Black) {
        return setError(errorMessage, "认输方无效。");
    }

    status_ = losingSide == Side::Red ? GameStatus::BlackWon : GameStatus::RedWon;
    drawOfferingSide_ = Side::None;
    resultDetail_ = sideName(losingSide) + "认输，" + sideName(oppositeSide(losingSide)) + "获胜。";
    return true;
}

bool ChessGame::offerDraw(Side offeringSide, std::string* errorMessage)
{
    if (status_ != GameStatus::Playing) {
        return setError(errorMessage, "只有进行中的对局可以求和。");
    }
    if (offeringSide != currentSide_) {
        return setError(errorMessage, "只能由当前行棋方发起求和。");
    }
    if (drawOfferingSide_ != Side::None) {
        return setError(errorMessage, "当前已有求和提议等待回应。");
    }
    drawOfferingSide_ = offeringSide;
    return true;
}

bool ChessGame::respondDrawOffer(bool accepted, std::string* errorMessage)
{
    if (status_ != GameStatus::Playing || drawOfferingSide_ == Side::None) {
        return setError(errorMessage, "当前没有需要回应的求和提议。");
    }
    const Side offeringSide = drawOfferingSide_;
    drawOfferingSide_ = Side::None;
    if (accepted) {
        status_ = GameStatus::Draw;
        resultDetail_ = sideName(oppositeSide(offeringSide)) + "接受求和，双方和棋。";
    }
    return true;
}

void ChessGame::updateResultAfterMove(Side movingSide)
{
    const Side defendingSide = oppositeSide(movingSide);
    const bool generalMissing = !board_.findGeneral(defendingSide).has_value();
    if (generalMissing || rules_.allLegalMoves(board_, defendingSide).empty()) {
        status_ = movingSide == Side::Red ? GameStatus::RedWon : GameStatus::BlackWon;
        if (generalMissing) {
            resultDetail_ = sideName(defendingSide) + "将帅被吃，" + sideName(movingSide) + "获胜。";
        } else if (rules_.isInCheck(board_, defendingSide)) {
            resultDetail_ = sideName(defendingSide) + "被将死，" + sideName(movingSide) + "获胜。";
        } else {
            resultDetail_ = sideName(defendingSide) + "困毙，" + sideName(movingSide) + "获胜。";
        }
        return;
    }

    resolveRepetition();
}

void ChessGame::resolveRepetition()
{
    if (positionKeys_.empty()) {
        return;
    }

    const std::string& currentKey = positionKeys_.back();
    std::vector<std::size_t> occurrences;
    for (std::size_t index = 0; index < positionKeys_.size(); ++index) {
        if (positionKeys_[index] == currentKey) {
            occurrences.push_back(index);
        }
    }
    if (occurrences.size() < 3) {
        return;
    }

    // P 是上一次出现同一局面的位置，N 是本次出现的位置。
    // 历史第 i 步对应 positionKeys_[i + 1]，所以循环段为 [P, N)。
    const std::size_t previous = occurrences[occurrences.size() - 2];
    const std::size_t current = occurrences.back();
    bool redAlwaysChecks = true;
    bool blackAlwaysChecks = true;
    bool redMoved = false;
    bool blackMoved = false;

    for (std::size_t index = previous;
         index < current && index < history_.size(); ++index) {
        const MoveRecord& record = history_[index];
        if (record.side == Side::Red) {
            redMoved = true;
            redAlwaysChecks = redAlwaysChecks && record.gaveCheck;
        } else if (record.side == Side::Black) {
            blackMoved = true;
            blackAlwaysChecks = blackAlwaysChecks && record.gaveCheck;
        }
    }

    const bool redPerpetualCheck = redMoved && redAlwaysChecks
        && !(blackMoved && blackAlwaysChecks);
    const bool blackPerpetualCheck = blackMoved && blackAlwaysChecks
        && !(redMoved && redAlwaysChecks);

    // 按本版本约定，单方长将、双方循环将军及其他三次重复局面均判和棋。
    status_ = GameStatus::Draw;
    if (redPerpetualCheck) {
        resultDetail_ = "红方连续长将，同一局面三次重复，判和棋。";
    } else if (blackPerpetualCheck) {
        resultDetail_ = "黑方连续长将，同一局面三次重复，判和棋。";
    } else if (redMoved && blackMoved && redAlwaysChecks && blackAlwaysChecks) {
        resultDetail_ = "双方循环将军，同一局面三次重复，判和棋。";
    } else {
        resultDetail_ = "同一局面且同一行棋方三次重复，判和棋。";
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
    openingBoard_ = board;
    openingSide_ = currentSide;
    currentSide_ = currentSide;
    status_ = GameStatus::Playing;
    resetTracking();
    if (rules_.allLegalMoves(board_, currentSide_).empty()) {
        const Side winningSide = oppositeSide(currentSide_);
        status_ = currentSide_ == Side::Red ? GameStatus::BlackWon : GameStatus::RedWon;
        resultDetail_ = "导入局面中，" + sideName(currentSide_)
            + (rules_.isInCheck(board_, currentSide_) ? "被将死，" : "困毙，")
            + sideName(winningSide) + "获胜。";
    }
    return true;
}

bool ChessGame::loadGame(const Board& board,
                         Side currentSide,
                         const std::vector<Move>& history,
                         GameStatus savedStatus,
                         const Board& openingBoard,
                         Side openingSide,
                         std::string* errorMessage)
{
    if (history.empty()) {
        // 先在临时对象中完成全部校验，失败时不破坏窗口中正在显示的对局。
        ChessGame loaded;
        if (!loaded.loadPosition(board, currentSide, errorMessage)) {
            return false;
        }
        if (savedStatus != GameStatus::Ready && savedStatus != loaded.status_) {
            if (loaded.status_ != GameStatus::Playing) {
                return setError(errorMessage, "保存的终局状态与棋盘局面不一致。");
            }
            // 认输和对方接受求和都可能在仍可继续的规则局面下终局。
            loaded.status_ = savedStatus;
        }
        if (loaded.resultDetail_.empty() && loaded.isGameOver()) {
            loaded.resultDetail_ = statusText(loaded.status_) + "。";
        }

        board_ = loaded.board_;
        openingBoard_ = loaded.openingBoard_;
        openingSide_ = loaded.openingSide_;
        currentSide_ = loaded.currentSide_;
        status_ = loaded.status_;
        resultDetail_ = loaded.resultDetail_;
        drawOfferingSide_ = Side::None;
        history_.clear();
        capturedPieces_.clear();
        positionKeys_ = loaded.positionKeys_;
        lastMove_.reset();
        return true;
    }
    if (currentSide != Side::Red && currentSide != Side::Black) {
        return setError(errorMessage, "文件中的行棋方无效。");
    }
    if (!board.findGeneral(Side::Red) || !board.findGeneral(Side::Black)) {
        return setError(errorMessage, "保存的局面必须同时包含红帅和黑将。");
    }

    ChessGame replayed;
    if (!replayed.loadPosition(openingBoard, openingSide, errorMessage)) {
        return setError(errorMessage, "文件中的起始局面无效。");
    }
    for (std::size_t index = 0; index < history.size(); ++index) {
        std::string moveError;
        if (!replayed.makeMove(history[index].from, history[index].to, &moveError)) {
            return setError(errorMessage, "第 " + std::to_string(index + 1)
                                + " 条历史着法无法重放：" + moveError);
        }
    }

    for (int square = 0; square < kBoardSize; ++square) {
        const Position position = toPosition(square);
        if (!(replayed.board_.at(position) == board.at(position))) {
            return setError(errorMessage, "历史着法与保存的棋盘布局不一致，文件可能已损坏。");
        }
    }
    if (replayed.currentSide_ != currentSide) {
        return setError(errorMessage, "历史着法与保存的当前行棋方不一致。");
    }

    // v3 保存终局状态。认输和对方接受求和可以在规则局面仍可继续时终局；
    // 将死、困毙、重复局面与长将则必须与重放后的自然结果一致。
    if (savedStatus != GameStatus::Ready) {
        if (replayed.status_ == GameStatus::Playing) {
            replayed.status_ = savedStatus;
        } else if (savedStatus != replayed.status_) {
            return setError(errorMessage, "保存的终局状态与历史着法不一致。");
        }
    }

    board_ = replayed.board_;
    openingBoard_ = replayed.openingBoard_;
    openingSide_ = replayed.openingSide_;
    currentSide_ = replayed.currentSide_;
    status_ = replayed.status_;
    drawOfferingSide_ = Side::None;
    resultDetail_ = replayed.resultDetail_;
    if (resultDetail_.empty() && isGameOver()) {
        resultDetail_ = statusText(status_) + "。";
    }
    history_ = replayed.history_;
    capturedPieces_ = replayed.capturedPieces_;
    positionKeys_ = replayed.positionKeys_;
    lastMove_ = replayed.lastMove_;
    return true;
}

const Board& ChessGame::board() const { return board_; }
const Board& ChessGame::openingBoard() const { return openingBoard_; }
Side ChessGame::openingSide() const { return openingSide_; }
Side ChessGame::currentSide() const { return currentSide_; }
GameStatus ChessGame::status() const { return status_; }
const std::string& ChessGame::resultDetail() const { return resultDetail_; }
const std::vector<MoveRecord>& ChessGame::history() const { return history_; }
const std::vector<Piece>& ChessGame::capturedPieces() const { return capturedPieces_; }
const std::optional<Move>& ChessGame::lastMove() const { return lastMove_; }
const RuleEngine& ChessGame::rules() const { return rules_; }
bool ChessGame::isInCheck(Side side) const { return rules_.isInCheck(board_, side); }
bool ChessGame::isPlaying() const { return status_ == GameStatus::Playing; }
bool ChessGame::isGameOver() const
{
    return status_ == GameStatus::RedWon || status_ == GameStatus::BlackWon
        || status_ == GameStatus::Draw;
}
int ChessGame::moveCount() const { return static_cast<int>(history_.size()); }
bool ChessGame::canUndo() const { return !history_.empty(); }
bool ChessGame::hasDrawOffer() const { return drawOfferingSide_ != Side::None; }
Side ChessGame::drawOfferingSide() const { return drawOfferingSide_; }

bool ChessGame::setError(std::string* target, const std::string& text)
{
    if (target != nullptr) {
        *target = text;
    }
    return false;
}

} // namespace xq
