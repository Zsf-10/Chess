#ifndef BOARDSERIALIZER_H
#define BOARDSERIALIZER_H

#include "Board.h"

#include <string>
#include <vector>

namespace xq {

// 导入导出使用可读文本，而非依赖数据库或第三方棋谱组件。
// 版本2保存布局、行棋方和历史着法，版本1文件仍可继续导入。
class BoardSerializer {
public:
    static bool saveToFile(const std::string& filePath,
                           const Board& board,
                           Side currentSide,
                           const std::vector<MoveRecord>& history,
                           std::string* errorMessage = nullptr);
    static bool loadFromFile(const std::string& filePath,
                             Board& board,
                             Side& currentSide,
                             std::vector<Move>& history,
                             std::string* errorMessage = nullptr);

private:
    static char encodePiece(const Piece& piece);
    static bool decodePiece(char code, Piece& piece);
    static bool validatePosition(const Board& board, std::string* errorMessage);
    static bool setError(std::string* target, const std::string& text);
};

} // namespace xq

#endif // BOARDSERIALIZER_H
