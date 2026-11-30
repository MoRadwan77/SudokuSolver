#include "Engine.h"
#include "Solver.h"

#include <crow.h>

namespace {

using crow::json::rvalue;
using crow::json::type;
using crow::json::wvalue;

std::optional<Difficulty> readDifficulty(const rvalue& request) {
    if (!request.has("difficulty")) return Difficulty::Easy;
    const auto& field = request["difficulty"];
    if (field.t() != type::String) return std::nullopt;

    const std::string name = field.s();
    if (name == "easy") return Difficulty::Easy;
    if (name == "medium") return Difficulty::Medium;
    if (name == "hard") return Difficulty::Hard;
    if (name == "expert") return Difficulty::Expert;
    return std::nullopt;
}

std::optional<Board> readBoard(const rvalue& input) {
    Board board{};
    if (input.t() != type::List || input.size() != board.size()) return std::nullopt;
    for (usize row = 0; row < board.size(); ++row) {
        const auto& values = input[row];
        if (values.t() != type::List || values.size() != board[row].size()) return std::nullopt;
        for (usize col = 0; col < board[row].size(); ++col) {
            const auto& value = values[col];
            if (value.t() != type::Number ||
                value.nt() != crow::json::num_type::Unsigned_integer ||
                value.u() > 9) return std::nullopt;
            board[row][col] = value.u();
        }
    }
    return board;
}

wvalue writeBoard(const Board& board) {
    wvalue result;
    for (usize row = 0; row < board.size(); ++row) {
        for (usize col = 0; col < board[row].size(); ++col) {
            result[row][col] = board[row][col];
        }
    }
    return result;
}

wvalue writeSearchNode(const Sudoku::Solver::SearchNode& node) {
    wvalue result{{"solved", node.solved}};
    if (node.guess) {
        result["guess"] = wvalue{{"cell", node.guess->cell}, {"digit", node.guess->digit}};
    }

    wvalue::list reductions;
    reductions.reserve(node.reductions.size());
    for (const auto& step : node.reductions) {
        reductions.emplace_back(wvalue{{"source", step.source}, {"target", step.target},
                                       {"removedDigit", step.removedDigit},
                                       {"remainingMask", step.remainingMask}});
    }
    result["reductions"] = std::move(reductions);

    wvalue::list children;
    children.reserve(node.children.size());
    for (const auto& child : node.children) children.push_back(writeSearchNode(child));
    result["children"] = std::move(children);
    return result;
}

wvalue error(const char* message) {
    return wvalue{{"ok", false}, {"error", message}};
}

wvalue handleMessage(const std::string& message) {
    const auto request = crow::json::load(message);
    if (!request || request.t() != type::Object || !request.has("action") ||
        request["action"].t() != type::String) {
        return error("Expected a JSON object with an action string.");
    }

    const std::string action = request["action"].s();
    if (action == "generate") {
        const auto difficulty = readDifficulty(request);
        if (!difficulty) return error("Difficulty must be easy, medium, hard, or expert.");

        wvalue response{{"ok", true}, {"action", action}};
        response["board"] = writeBoard(Sudoku::Engine::generateGame(*difficulty));
        return response;
    }

    if (action == "verify") {
        if (!request.has("board")) return error("Expected a board.");
        const auto board = readBoard(request["board"]);
        if (!board) return error("Expected a 9 by 9 board of integers from 0 to 9.");
        if (!Sudoku::Engine::validateGame(*board)) {
            return error("The board must obey Sudoku rules and have exactly one solution.");
        }
        const auto solution = Sudoku::Solver::solve(*board);
        if (!solution) return error("Could not solve the board.");

        wvalue response{{"ok", true}, {"action", action}};
        response["solution"] = writeBoard(solution->solution);
        response["record"]["elapsedMilliseconds"] = solution->record.elapsedMilliseconds;
        response["record"]["tree"] = writeSearchNode(solution->record.tree);
        return response;
    }

    return error("Action must be generate or verify.");
}

} // namespace

int main() {
    crow::SimpleApp app;
    CROW_WEBSOCKET_ROUTE(app, "/ws")
        .max_payload(4096)
        .onmessage([](crow::websocket::connection& connection,
                      const std::string& message, bool binary) {
            try {
                connection.send_text((binary ? error("Expected a JSON text message.")
                                             : handleMessage(message)).dump());
            } catch (const std::exception&) {
                connection.send_text(error("Could not process the request.").dump());
            }
        });

    app.bindaddr("127.0.0.1").port(8080).run();
}
