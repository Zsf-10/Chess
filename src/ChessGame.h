#ifndef CHESSGAME_H
#define CHESSGAME_H

#include "Board.h"
#include "PieceRules.h"

#include <optional>
#include <string>
#include <vector>

namespace xq {

// ChessGame 管理对局状态、历史、被吃棋子、悔棋和重复局面。
// 该类不依赖 MFC，可以脱离窗口单独编译与验证。
class ChessGame {
public:
    ChessGame();

    void startNewGame();
    void clearToReady();
    bool makeMove(const Position& from,
                  const Position& to,
                  std::string* errorMessage = nullptr);
    bool undoMove(std::string* errorMessage = nullptr);
    bool resign(Side losingSide, std::string* errorMessage = nullptr);
    bool offerDraw(Side offeringSide, std::string* errorMessage = nullptr);
    bool respondDrawOffer(bool accepted, std::string* errorMessage = nullptr);
    bool hasDrawOffer() const;
    Side drawOfferingSide() const;

    bool loadPosition(const Board& board,
                      Side currentSide,
                      std::string* errorMessage = nullptr);
    bool loadGame(const Board& board,
                  Side currentSide,
                  const std::vector<Move>& history,
                  GameStatus savedStatus,
                  const Board& openingBoard,
                  Side openingSide,
                  std::string* errorMessage = nullptr);

    const Board& board() const;
    const Board& openingBoard() const;
    Side openingSide() const;
    Side currentSide() const;
    GameStatus status() const;
    const std::string& resultDetail() const;
    const std::vector<MoveRecord>& history() const;
    const std::vector<Piece>& capturedPieces() const;
    const std::optional<Move>& lastMove() const;
    const RuleEngine& rules() const;

    bool isInCheck(Side side) const;
    bool isPlaying() const;
    bool isGameOver() const;
    int moveCount() const;
    bool canUndo() const;

private:
    void updateResultAfterMove(Side movingSide);
    void resolveRepetition();
    void resetTracking();
    static bool setError(std::string* target, const std::string& text);

    Board board_;
    Board openingBoard_;
    RuleEngine rules_;
    Side openingSide_;
    Side currentSide_;
    GameStatus status_;
    std::string resultDetail_;
    Side drawOfferingSide_ = Side::None;
    std::vector<MoveRecord> history_;
    std::vector<Piece> capturedPieces_;
    std::vector<std::string> positionKeys_;
    std::optional<Move> lastMove_;
};

} // namespace xq

#endif // CHESSGAME_H
