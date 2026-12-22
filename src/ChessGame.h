#ifndef CHESSGAME_H
#define CHESSGAME_H

#include "Board.h"
#include "PieceRules.h"

#include <optional>
#include <string>
#include <vector>

namespace xq {

// ChessGame 是对局业务类：管理轮次、行棋、历史和终局。
// 它不依赖任何图形界面库，因此规则可以脱离窗口单独测试。
class ChessGame {
public:
    ChessGame();

    void startNewGame();
    bool makeMove(const Position& from,
                  const Position& to,
                  std::string* errorMessage = nullptr);
    bool loadPosition(const Board& board,
                      Side currentSide,
                      std::string* errorMessage = nullptr);
    bool loadGame(const Board& board,
                  Side currentSide,
                  const std::vector<Move>& history,
                  std::string* errorMessage = nullptr);

    const Board& board() const;
    Side currentSide() const;
    GameStatus status() const;
    const std::vector<MoveRecord>& history() const;
    const std::optional<Move>& lastMove() const;
    const RuleEngine& rules() const;

    bool isInCheck(Side side) const;
    bool isPlaying() const;
    int moveCount() const;
    void clearToReady();

private:
    void updateResultAfterMove(Side movingSide);
    static bool setError(std::string* target, const std::string& text);

    Board board_;
    RuleEngine rules_;
    Side currentSide_;
    GameStatus status_;
    std::vector<MoveRecord> history_;
    std::optional<Move> lastMove_;
};

} // namespace xq

#endif // CHESSGAME_H
