#include "BoardSerializer.h"

#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <utility>

namespace xq {
namespace {

char lowercaseLetter(char value)
{
    return static_cast<char>(std::tolower(static_cast<unsigned char>(value)));
}

char uppercaseLetter(char value)
{
    return static_cast<char>(std::toupper(static_cast<unsigned char>(value)));
}

void trimCarriageReturn(std::string& line)
{
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
}

std::string statusCode(GameStatus status)
{
    switch (status) {
    case GameStatus::Playing: return "PLAYING";
    case GameStatus::RedWon: return "RED_WON";
    case GameStatus::BlackWon: return "BLACK_WON";
    case GameStatus::Draw: return "DRAW";
    default: return "READY";
    }
}

bool decodeStatus(const std::string& code, GameStatus& status)
{
    if (code == "READY") status = GameStatus::Ready;
    else if (code == "PLAYING") status = GameStatus::Playing;
    else if (code == "RED_WON") status = GameStatus::RedWon;
    else if (code == "BLACK_WON") status = GameStatus::BlackWon;
    else if (code == "DRAW") status = GameStatus::Draw;
    else return false;
    return true;
}

} // namespace

char BoardSerializer::encodePiece(const Piece& piece)
{
    if (piece.isEmpty()) {
        return '.';
    }

    char code = '.';
    switch (piece.type) {
    case PieceType::General:
        code = 'K';
        break;
    case PieceType::Advisor:
        code = 'A';
        break;
    case PieceType::Elephant:
        code = 'E';
        break;
    case PieceType::Horse:
        code = 'H';
        break;
    case PieceType::Rook:
        code = 'R';
        break;
    case PieceType::Cannon:
        code = 'C';
        break;
    case PieceType::Pawn:
        code = 'P';
        break;
    default:
        return '.';
    }

    return piece.side == Side::Red ? code : lowercaseLetter(code);
}

bool BoardSerializer::decodePiece(char code, Piece& piece)
{
    if (code == '.') {
        piece = Piece{};
        return true;
    }

    const char upper = uppercaseLetter(code);
    const Side side = std::isupper(static_cast<unsigned char>(code))
        ? Side::Red
        : Side::Black;

    PieceType type = PieceType::None;
    switch (upper) {
    case 'K':
        type = PieceType::General;
        break;
    case 'A':
        type = PieceType::Advisor;
        break;
    case 'E':
        type = PieceType::Elephant;
        break;
    case 'H':
        type = PieceType::Horse;
        break;
    case 'R':
        type = PieceType::Rook;
        break;
    case 'C':
        type = PieceType::Cannon;
        break;
    case 'P':
        type = PieceType::Pawn;
        break;
    default:
        return false;
    }

    piece = Piece{side, type};
    return true;
}

bool BoardSerializer::validatePosition(const Board& board, std::string* errorMessage)
{
    int redGenerals = 0;
    int blackGenerals = 0;

    for (int index = 0; index < kBoardSize; ++index) {
        const Piece piece = board.at(toPosition(index));
        if (piece.type == PieceType::General) {
            if (piece.side == Side::Red) {
                ++redGenerals;
            } else if (piece.side == Side::Black) {
                ++blackGenerals;
            }
        }
    }

    if (redGenerals != 1 || blackGenerals != 1) {
        return setError(errorMessage, "局面必须且只能包含一个红帅和一个黑将。");
    }
    return true;
}

bool BoardSerializer::saveToFile(const std::string& filePath,
                                 const Board& board,
                                 Side currentSide,
                                 const std::vector<MoveRecord>& history,
                                 GameStatus status,
                                 const Board& openingBoard,
                                 Side openingSide,
                                 std::string* errorMessage)
{
    if (!validatePosition(board, errorMessage)) {
        return false;
    }
    if (currentSide != Side::Red && currentSide != Side::Black) {
        return setError(errorMessage, "无法保存无效的行棋方。");
    }
    if (openingSide != Side::Red && openingSide != Side::Black) {
        return setError(errorMessage, "无法保存无效的起始行棋方。");
    }
    if (!validatePosition(openingBoard, errorMessage)) {
        return false;
    }

    std::ofstream output(std::filesystem::u8path(filePath), std::ios::trunc);
    if (!output.is_open()) {
        return setError(errorMessage, "无法创建文件，请检查路径和写入权限。");
    }

    output << "XQBOARD 3\n";
    output << "TURN " << (currentSide == Side::Red ? "RED" : "BLACK") << "\n";
    output << "STATUS " << statusCode(status) << "\n";
    output << "ORIGIN_TURN " << (openingSide == Side::Red ? "RED" : "BLACK") << "\n";
    for (int y = 0; y < kBoardRows; ++y) {
        output << "ORIGIN_ROW " << y << ' ';
        for (int x = 0; x < kBoardColumns; ++x) {
            output << encodePiece(openingBoard.at(Position{x, y}));
        }
        output << '\n';
    }

    for (int y = 0; y < kBoardRows; ++y) {
        output << "ROW " << y << ' ';
        for (int x = 0; x < kBoardColumns; ++x) {
            output << encodePiece(board.at(Position{x, y}));
        }
        output << '\n';
    }
    output << "HISTORY " << history.size() << '\n';
    for (const MoveRecord& record : history) {
        output << "MOVE " << record.move.from.x << ' ' << record.move.from.y
               << ' ' << record.move.to.x << ' ' << record.move.to.y << '\n';
    }
    output << "END\n";

    if (!output.good()) {
        return setError(errorMessage, "写入文件时发生错误。");
    }
    return true;
}

bool BoardSerializer::loadFromFile(const std::string& filePath,
                                   Board& board,
                                   Side& currentSide,
                                   std::vector<Move>& history,
                                   GameStatus& status,
                                   Board& openingBoard,
                                   Side& openingSide,
                                   std::string* errorMessage)
{
    std::ifstream input(std::filesystem::u8path(filePath));
    if (!input.is_open()) {
        return setError(errorMessage, "无法打开文件，请检查文件是否存在。");
    }

    std::string line;
    if (!std::getline(input, line)) {
        return setError(errorMessage, "文件为空。");
    }
    trimCarriageReturn(line);
    const bool isVersion1 = line == "XQBOARD 1";
    const bool isVersion2 = line == "XQBOARD 2";
    const bool isVersion3 = line == "XQBOARD 3";
    if (!isVersion1 && !isVersion2 && !isVersion3) {
        return setError(errorMessage, "文件头无效或版本不受支持，请选择本程序导出的 .xqboard 文件。");
    }

    if (!std::getline(input, line)) {
        return setError(errorMessage, "文件缺少行棋方信息。");
    }
    trimCarriageReturn(line);
    if (line == "TURN RED") {
        currentSide = Side::Red;
    } else if (line == "TURN BLACK") {
        currentSide = Side::Black;
    } else {
        return setError(errorMessage, "行棋方信息无效，应为 TURN RED 或 TURN BLACK。");
    }

    status = GameStatus::Ready; // v1/v2 未保存终局状态，载入后根据重放推导。
    if (isVersion3) {
        if (!std::getline(input, line)) {
            return setError(errorMessage, "文件缺少对局状态信息。");
        }
        trimCarriageReturn(line);
        std::istringstream statusStream(line);
        std::string label;
        std::string code;
        std::string extra;
        statusStream >> label >> code;
        if (label != "STATUS" || !decodeStatus(code, status) || (statusStream >> extra)) {
            return setError(errorMessage, "对局状态信息无效。");
        }
    }

    openingBoard.resetToInitialPosition();
    openingSide = Side::Red;
    if (isVersion3) {
        if (!std::getline(input, line)) {
            return setError(errorMessage, "文件缺少起始行棋方。");
        }
        trimCarriageReturn(line);
        if (line == "ORIGIN_TURN RED") openingSide = Side::Red;
        else if (line == "ORIGIN_TURN BLACK") openingSide = Side::Black;
        else return setError(errorMessage, "起始行棋方信息无效。");

        openingBoard.clear();
        for (int expectedRow = 0; expectedRow < kBoardRows; ++expectedRow) {
            if (!std::getline(input, line)) {
                return setError(errorMessage, "文件中的起始棋盘不完整。");
            }
            trimCarriageReturn(line);
            std::istringstream rowStream(line);
            std::string label;
            std::string codes;
            std::string extra;
            int actualRow = -1;
            rowStream >> label >> actualRow >> codes;
            if (label != "ORIGIN_ROW" || actualRow != expectedRow
                || codes.size() != kBoardColumns || (rowStream >> extra)) {
                return setError(errorMessage, "起始棋盘第 " + std::to_string(expectedRow)
                                    + " 行格式无效。");
            }
            for (int x = 0; x < kBoardColumns; ++x) {
                Piece piece;
                if (!decodePiece(codes[static_cast<std::size_t>(x)], piece)) {
                    return setError(errorMessage, "起始棋盘包含无法识别的棋子。");
                }
                openingBoard.setPiece(Position{x, expectedRow}, piece);
            }
        }
        if (!validatePosition(openingBoard, errorMessage)) {
            return false;
        }
    }

    Board loadedBoard;
    for (int expectedRow = 0; expectedRow < kBoardRows; ++expectedRow) {
        if (!std::getline(input, line)) {
            return setError(errorMessage, "文件不完整：棋盘应有十行。");
        }
        trimCarriageReturn(line);

        std::istringstream rowStream(line);
        std::string label;
        int actualRow = -1;
        std::string codes;
        std::string extra;
        rowStream >> label >> actualRow >> codes;

        if (label != "ROW" || actualRow != expectedRow
            || codes.size() != kBoardColumns || (rowStream >> extra)) {
            return setError(errorMessage, "第 " + std::to_string(expectedRow)
                                + " 行的格式或棋子数量不正确。");
        }

        for (int x = 0; x < kBoardColumns; ++x) {
            Piece piece;
            if (!decodePiece(codes[static_cast<std::size_t>(x)], piece)) {
                return setError(errorMessage, "第 " + std::to_string(expectedRow)
                                    + " 行包含无法识别的棋子代码。");
            }
            loadedBoard.setPiece(Position{x, expectedRow}, piece);
        }
    }

    if (!std::getline(input, line)) {
        return setError(errorMessage, "文件缺少历史记录或 END 结束标记。");
    }
    trimCarriageReturn(line);

    std::vector<Move> loadedHistory;
    if (isVersion2 || isVersion3) {
        std::istringstream historyHeader(line);
        std::string label;
        int moveCount = -1;
        std::string extra;
        historyHeader >> label >> moveCount;
        if (label != "HISTORY" || moveCount < 0 || moveCount > 100000
            || (historyHeader >> extra)) {
            return setError(errorMessage, "历史记录数量无效。");
        }

        loadedHistory.reserve(static_cast<std::size_t>(moveCount));
        for (int moveIndex = 0; moveIndex < moveCount; ++moveIndex) {
            if (!std::getline(input, line)) {
                return setError(errorMessage, "历史记录不完整。");
            }
            trimCarriageReturn(line);

            std::istringstream moveStream(line);
            std::string moveLabel;
            Move move;
            if (!(moveStream >> moveLabel >> move.from.x >> move.from.y
                  >> move.to.x >> move.to.y)
                || moveLabel != "MOVE" || (moveStream >> extra)
                || !isInsideBoard(move.from) || !isInsideBoard(move.to)
                || move.from == move.to) {
                return setError(errorMessage, "第 " + std::to_string(moveIndex + 1)
                                    + " 条历史着法格式无效。");
            }
            loadedHistory.push_back(move);
        }

        if (!std::getline(input, line)) {
            return setError(errorMessage, "文件缺少 END 结束标记。");
        }
        trimCarriageReturn(line);
    }

    if (line != "END") {
        return setError(errorMessage, "文件结束标记无效。");
    }

    if (!validatePosition(loadedBoard, errorMessage)) {
        return false;
    }

    board = loadedBoard;
    history = std::move(loadedHistory);
    return true;
}

bool BoardSerializer::setError(std::string* target, const std::string& text)
{
    if (target != nullptr) {
        *target = text;
    }
    return false;
}

} // namespace xq
