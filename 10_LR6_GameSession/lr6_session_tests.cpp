#include "Game.h"
#include <cstdlib>
#include <cstdio>
#include <type_traits>
#include <iostream>
#include <map>

// Проверка выполняется и в Release: у CHECK() при NDEBUG выражение не вычисляется,
// а здесь в проверках есть вызовы с побочным эффектом (processInput, load, save).
#define CHECK(cond) do { if (!(cond)) { std::cerr << "ПРОВАЛ: " #cond " (строка " << __LINE__ << ")\n"; std::exit(1); } } while (0)

int main() {
  
    static_assert(!std::is_copy_constructible<Game<CaptureTerritoryRules, 1>>::value, "Singleton нельзя копировать");
    static_assert(!std::is_copy_assignable<Game<CaptureTerritoryRules, 1>>::value, "Singleton нельзя присваивать");
    static_assert(!std::is_move_constructible<Game<CaptureTerritoryRules, 1>>::value, "Singleton нельзя перемещать");
    CaptureTerritoryRules rules;
    Game<CaptureTerritoryRules, 1>& game = Game<CaptureTerritoryRules, 1>::getInstance(rules);
    CHECK((&game == &Game<CaptureTerritoryRules, 1>::getInstance(CaptureTerritoryRules())));

   
    game.prepare();
    CHECK(game.data().facade->processInput("start_game"));          // через цепочку ЛР4
    CHECK(game.getCurrentPlayer() == 0);
    CHECK(game.data().controlPoints.size() == 3);
    CHECK(game.data().controlOwners.size() == 3);
    CHECK(dynamic_cast<WaitingForActionState*>(game.getState()) != nullptr); // TurnStart -> WaitingForAction
    const int maxActions = game.rules().getMaxActionsPerTurn();
    CHECK(game.data().actionsLeft == maxActions);

    // Информационные и ошибочные команды не тратят действие.
    game.getState()->handleInput("map");
    game.getState()->handleInput("stats");
    game.getState()->handleInput("status");
    game.getState()->handleInput("абракадабра");                     // неизвестная команда (Handler::handle -> false)
    CHECK(game.data().actionsLeft == maxActions);

    // Досрочное завершение хода проходит через TurnEndState; соперник делает ход.
    std::map<int, std::pair<int, int>> opponentBefore;
    for (const auto& u : game.data().players[1]->getUnits()) if (u) opponentBefore[u->getId()] = { u->getX(),u->getY() };
    CHECK(!opponentBefore.empty());
    const int turnBefore = game.data().turnNumber;
    game.getState()->handleInput("next_turn");
    CHECK(game.data().turnNumber == turnBefore + 1);
    CHECK(game.data().actionsLeft == maxActions);                      // next_turn не «съедает» действие нового хода
    CHECK(game.getCurrentPlayer() == 0);                               // один игрок: ход возвращается ему
    bool opponentChanged = false;
    for (const auto& u : game.data().players[1]->getUnits())
        if (u && opponentBefore.count(u->getId()) &&
            (u->getX() != opponentBefore[u->getId()].first || u->getY() != opponentBefore[u->getId()].second)) opponentChanged = true;
    CHECK(opponentChanged && "соперник должен переместить хотя бы одного юнита");

    // Исчерпание действий -> TurnEndState -> TurnStartState -> WaitingForActionState.
    const int t2 = game.data().turnNumber;
    for (int i = 0; i < maxActions; ++i) game.consumeAction();
    CHECK(game.data().turnNumber == t2 + 1);
    CHECK(game.data().actionsLeft == maxActions);
    CHECK(dynamic_cast<WaitingForActionState*>(game.getState()) != nullptr);

    const char* file = "lr6_session_test.sav";
    CHECK(game.save(file));
    GameLoader loader; GameMemento snapshot = loader.load(file);
    CHECK(snapshot.sessionData.present);
    CHECK(snapshot.sessionData.playerCount == 1);
    CHECK(snapshot.sessionData.rulesName == "Захват территории");
    CHECK(snapshot.sessionData.controlOwners.size() == 3);
    game.data().actionsLeft = 0;
    game.data().controlOwners.assign(3, -1);
    CHECK(game.load(file));
    CHECK(game.data().controlOwners == snapshot.sessionData.controlOwners);
    CHECK(game.data().actionsLeft == snapshot.sessionData.actionsLeft);

    // Команды жизненного цикла проходят через SessionHandler в цепочке ЛР4.
    CHECK(game.data().facade->processInput("start_game"));
    CHECK(game.data().facade->processInput("next_turn"));
    CHECK(game.data().facade->processInput("end_game"));
    CHECK(game.data().finished);
    CHECK(dynamic_cast<GameOverState*>(game.getState()) != nullptr);
    const int turnAtEnd = game.data().turnNumber;
    game.getState()->handleInput("move unit 1 to 3,3");               // ввод после окончания игнорируется
    CHECK(game.data().turnNumber == turnAtEnd);

    GameState captureState(20, 12);
    rules.setup(captureState);
    captureState.currentPlayer = 0;
    captureState.controlOwners.assign(captureState.controlPoints.size(), 0);
    CHECK(rules.isVictory(captureState));
    CHECK(!rules.isDefeat(captureState));
    captureState.controlOwners.assign(captureState.controlPoints.size(), 1);
    CHECK(rules.isDefeat(captureState));                             // все точки у соперника
    captureState.controlOwners.assign(captureState.controlPoints.size(), -1);
    captureState.turnNumber = CaptureTerritoryRules::kTurnLimit + 1;
    CHECK(rules.isDefeat(captureState));                             // превышен лимит ходов
    captureState.turnNumber = 1;
    captureState.players[0]->takeDamage(100000);
    CHECK(rules.isDefeat(captureState));                             // база уничтожена

    SurvivalRules survival;
    GameState survivalState(20, 12);
    survival.setup(survivalState);
    size_t prevEnemies = survivalState.players[1]->getUnits().size();
    for (int wave = 1; wave <= 15; ++wave) {
        survivalState.turnNumber = wave;
        survival.onTurnEnd(survivalState);
        const size_t now = survivalState.players[1]->getUnits().size();
        CHECK(now > prevEnemies && "каждая волна добавляет врага");
        prevEnemies = now;
    }
    bool bossFound = false;
    for (const auto& unit : survivalState.players[1]->getUnits())
        if (unit && unit->getKind() == UnitKind::GryphonRider) bossFound = true;
    CHECK(bossFound && "На 15-й волне должен появиться босс-грифон");
    survivalState.turnNumber = 16;
    CHECK(survival.isVictory(survivalState));
    survivalState.players[0]->takeDamage(100000);
    CHECK(survival.isDefeat(survivalState));

    Game<CaptureTerritoryRules, 2>& twoPlayer = Game<CaptureTerritoryRules, 2>::getInstance();
    twoPlayer.start();
    CHECK(twoPlayer.getCurrentPlayer() == 0);
    for (int i = 0; i < maxActions; ++i) twoPlayer.consumeAction();         // ход 1 исчерпан
    CHECK(twoPlayer.getCurrentPlayer() == 1);
    CHECK(twoPlayer.data().actionsLeft == maxActions);
    twoPlayer.getState()->handleInput("next_turn");
    CHECK(twoPlayer.getCurrentPlayer() == 0);                          // поочерёдно
    CHECK(twoPlayer.data().scores.size() == 2);                        // раздельный учёт очков

    twoPlayer.data().players[0]->takeDamage(100000);                  // база игрока 1 уничтожена
    twoPlayer.requestEndTurn();
    CHECK(twoPlayer.data().finished);
    CHECK(twoPlayer.data().winner == 1);                               // побеждает игрок 2
    CHECK(dynamic_cast<GameOverState*>(twoPlayer.getState()) != nullptr);

    std::remove(file);
    std::cout << "LR6: Singleton, State transitions, 1/2 players, Memento, command chain and GameOver tests passed.\n";
    return 0;
}
