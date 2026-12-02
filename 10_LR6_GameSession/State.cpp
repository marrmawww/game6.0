#include "State.h"
#include "GameState.h"
#include "Logger.h"
#include <iostream>

namespace {
    // Информационные команды не являются игровым действием и не тратят лимит хода.
    bool isInfoCommand(const std::string& s) {
        return s == "map" || s == "history" || s == "help" ||
            s.rfind("stats", 0) == 0 || s.rfind("log ", 0) == 0;
    }
    // Команды управления сессией обрабатываются отдельно и тоже не тратят действие.
    bool isSessionCommand(const std::string& s) {
        return s == "start_game" || s == "next_turn" || s == "end_game";
    }
    bool isLegacyEndTurn(const std::string& s) {
        return s == "end turn" || s == "end_turn";
    }
}

// ---------- TurnStartState: инициализация хода и сброс действий ----------
void TurnStartState::enter() {
    logEvent(LogLevel::Info, LogCategory::SystemEvent, "TurnStartState",
        "Начало хода игрока " + std::to_string(game_->getCurrentPlayer() + 1));
    game_->beginTurn();
    std::cout << "\n--- Ход игрока " << game_->getCurrentPlayer() + 1
        << " (ход " << game_->data().turnNumber << ", действий: "
        << game_->data().actionsLeft << ") ---\n";
    // Автоматический переход: Game выполнит его после выхода из enter().
    game_->changeState(std::unique_ptr<State>(new WaitingForActionState(game_)));
}
void TurnStartState::exit() {}
void TurnStartState::handleInput(const std::string&) {
    game_->changeState(std::unique_ptr<State>(new WaitingForActionState(game_)));
}

// ---------- WaitingForActionState: передача команд в GameFacade ----------
void WaitingForActionState::enter() {
    logEvent(LogLevel::Info, LogCategory::SystemEvent, "WaitingForActionState", "Ожидание команды игрока");
}
void WaitingForActionState::exit() {}
void WaitingForActionState::handleInput(const std::string& input) {
    GameState& d = game_->data();
    if (input.rfind("save ", 0) == 0) {
        try { game_->save(input.substr(5)); std::cout << "Сохранение создано.\n"; }
        catch (const std::exception& e) { std::cout << "Ошибка сохранения: " << e.what() << "\n"; }
        return;
    }
    if (input.rfind("load ", 0) == 0) {
        try { game_->load(input.substr(5)); std::cout << "Состояние загружено.\n"; }
        catch (const std::exception& e) { std::cout << "Ошибка загрузки: " << e.what() << "\n"; }
        return;
    }
    if (input == "status") {
        std::cout << "Игрок: " << game_->getCurrentPlayer() + 1 << ", ход: " << d.turnNumber
            << ", действий осталось: " << d.actionsLeft << "\n";
        if (!d.controlPoints.empty()) {
            for (size_t i = 0; i < d.scores.size() && i < 2; ++i) {
                const bool rival = game_->getPlayerCount() == 1 && i == 1;
                std::cout << "  " << (rival ? std::string("Соперник") : "Игрок " + std::to_string(i + 1))
                    << ": контрольных точек " << d.scores[i] << " из " << d.controlPoints.size() << "\n";
            }
        }
        else {
            std::cout << "  Волна: " << (d.turnNumber > 15 ? 15 : d.turnNumber) << " из 15\n";
        }
        return;
    }
    if (!d.facade) return;
    if (isLegacyEndTurn(input)) { game_->requestEndTurn(); return; }       // через сессию, а не напрямую в контроллер
    if (isSessionCommand(input)) { d.facade->processInput(input); return; } // цепочка ЛР4 -> SessionHandler
    if (isInfoCommand(input)) { d.facade->processInput(input); return; }
    if (d.facade->processInput(input)) game_->consumeAction();               // только успешное игровое действие
}

// ---------- TurnEndState: эффекты конца хода и проверка победы/поражения ----------
void TurnEndState::enter() {
    logEvent(LogLevel::Info, LogCategory::SystemEvent, "TurnEndState", "Завершение хода");
    if (game_->resolveTurnEnd())
        game_->changeState(std::unique_ptr<State>(new GameOverState(game_)));
    else
        game_->nextTurn();
}
void TurnEndState::exit() {}
void TurnEndState::handleInput(const std::string&) {}

// ---------- GameOverState: вывод результата, ввод игнорируется ----------
void GameOverState::enter() {
    const GameState& d = game_->data();
    logEvent(LogLevel::Info, LogCategory::SystemEvent, "GameOverState", "Игра завершена: " + d.result);
    std::cout << "\n=== Игра завершена ===\n" << d.result << "\nХод: " << d.turnNumber << "\n";
    if (!d.controlPoints.empty()) {
        for (size_t i = 0; i < d.scores.size() && i < 2; ++i) {
            const bool rival = game_->getPlayerCount() == 1 && i == 1;
            std::cout << (rival ? std::string("Соперник") : "Игрок " + std::to_string(i + 1))
                << ": контрольных точек " << d.scores[i] << " из " << d.controlPoints.size() << "\n";
        }
    }
    else {
        const int waves = d.turnNumber > 15 ? 15 : d.turnNumber;
        std::cout << "Отражено волн: " << waves << " из 15\n";
    }
}
void GameOverState::exit() {}
void GameOverState::handleInput(const std::string&) {
    std::cout << "Игра уже завершена. Ввод игнорируется.\n";
}
