#define NOMINMAX
#ifdef _WIN32
#include <windows.h>
#endif
#include <clocale>
#include <iostream>
#include <limits>
#include <string>
#include <vector>
#include "GameController.h"
#include "GameMediator.h"
#include "GameFacade.h"
#include "NeutralOperators.h"
#include "Logger.h"
#include "Game.h"

static std::vector<std::string> makeMap() {
    std::vector<std::string> rows;
    rows.push_back("....................");
    rows.push_back("....***.............");
    rows.push_back("....***......^^.....");
    rows.push_back(".............^^.....");
    rows.push_back("..~~~...............");
    rows.push_back("..~~~....***........");
    rows.push_back("..........***.......");
    rows.push_back("....................");
    rows.push_back("..............~~~...");
    rows.push_back("..............~~~...");
    rows.push_back("....................");
    rows.push_back("....................");
    return rows;
}

static void runDemo(GameFacade& game) {
    const char* scenario1[] = { "stats", "create unit swordsman at 2,1", "create unit lightarcher at 2,2", "stats units", "map" };
    std::cout << "\n=== Сценарий 1: создание юнитов и просмотр состояния ===\n";
    for (size_t i = 0; i < sizeof(scenario1) / sizeof(scenario1[0]); ++i) { std::cout << "> " << scenario1[i] << "\n"; game.processInput(scenario1[i]); }

    const char* scenario2[] = { "move unit 2 to 4,1", "end turn", "move unit 2 to 4,1", "end turn", "collect unit 2", "stats resources" };
    std::cout << "\n=== Сценарий 2: перемещение и сбор ресурсов ===\n";
    for (size_t i = 0; i < sizeof(scenario2) / sizeof(scenario2[0]); ++i) { std::cout << "> " << scenario2[i] << "\n"; game.processInput(scenario2[i]); }

    const char* scenario3[] = { "build hospital", "stats buildings", "end turn", "end turn", "end turn", "end turn", "end turn", "end turn", "end turn", "upgrade hospital", "stats", "history" };
    std::cout << "\n=== Сценарий 3: строительство и модернизация лечебницы ===\n";
    for (size_t i = 0; i < sizeof(scenario3) / sizeof(scenario3[0]); ++i) { std::cout << "> " << scenario3[i] << "\n"; game.processInput(scenario3[i]); }

    const char* scenario4[] = { "log format json", "stats units", "log format csv", "map", "log format text", "log console", "stats" };
    std::cout << "\n=== Сценарий 4: переключение формата и получателя журнала во время работы ===\n";
    for (size_t i = 0; i < sizeof(scenario4) / sizeof(scenario4[0]); ++i) { std::cout << "> " << scenario4[i] << "\n"; game.processInput(scenario4[i]); }
}

static int runLegacyMode(bool demo) {
#ifdef _WIN32
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
#endif
    openLog("game.log");
    GameController controller(20, 12);
    controller.map().loadFromText(makeMap());
    controller.map().placeNeutralObject(4, 1, std::unique_ptr<NeutralObject>(new TreasureChest(Resources(50, 20, 10, 0))));
    controller.map().placeNeutralObject(7, 3, std::unique_ptr<NeutralObject>(new Altar()));
    controller.map().placeNeutralObject(6, 3, std::unique_ptr<NeutralObject>(new Trap(20)));
    Base& player = controller.addBase("Главная база", 'B', 1, 1, 100, 12, 2);
    Base& enemy = controller.addBase("Вражеская база", 'R', 17, 9, 100, 12, 2);
    player.addResources(Resources(300, 150, 100, 0));
    enemy.addResources(Resources(100, 50, 30, 0));
    controller.spawnUnit(enemy, UnitKind::Swordsman, 5, 4);

    GameMediator mediator(controller, player, enemy);
    GameFacade facade(mediator);

    std::cout << "\n=== Карта местности в начале игры ===\n";
    controller.printMap(std::cout);
    if (demo) runDemo(facade);
    else {
        std::cout << "=== Управление игровой базой ===\nВведите help для списка команд, exit для выхода.\n";
        std::string line;
        while (std::cout << "\n> " && std::getline(std::cin, line)) {
            if (line == "exit" || line == "quit") break;
            if (!line.empty()) facade.processInput(line);
        }
    }
    closeLog();
    std::cout << "\nПрограмма завершена. Журнал событий сохранён в game.log.\n";
    return 0;
}

static void help() {
    std::cout << "\nКоманды:\n"
        << "help, status, map, stats, stats units, stats resources, stats buildings\n"
        << "create unit <type> at <x>,<y>\nmove unit <id> to <x>,<y>\n"
        << "attack unit <id> target <enemyId> | attack unit <id> base\n"
        << "collect unit <id>, heal unit <id>, use unit <id>\n"
        << "next_turn (или end_turn), save <file>, load <file>, history, end_game, exit\n\n";
}

template<class RulesType, int Players>
static void runSession() {
    Game<RulesType, Players>& game = Game<RulesType, Players>::getInstance();
    game.prepare();
    game.data().facade->processInput("start_game");
    help();
    std::string line;
    while (std::cout << "> " && std::getline(std::cin, line)) {
        if (line == "exit") break;
        if (line == "help") { help(); continue; }
        try {
            if (game.getState()) game.getState()->handleInput(line);
        }
        catch (const std::exception& e) {
            // Ошибка одной команды не завершает сессию.
            std::cout << "Ошибка команды: " << e.what() << "\n";
        }
    }
}


int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
    std::setlocale(LC_ALL, ".UTF8");
    std::cout << "====================================\n"
        << "          STRATEGY GAME             \n"
        << "====================================\n\n"
        << "1 - Основная игра (предыдущие лабораторные работы)\n"
        << "2 - Демонстрационные сценарии предыдущих лабораторных\n"
        << "3 - ЛР6: игровая сессия\n"
        << "0 - Выход\nВыбор: ";
    int choice = 0;
    if (!(std::cin >> choice)) return 1;
    std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
    try {
        if (choice == 1) return runLegacyMode(false);
        if (choice == 2) return runLegacyMode(true);
        if (choice == 3) {
            std::cout << "\nРежимы ЛР6:\n"
                << "1 - Захват территории\n"
                << "2 - Выживание\n"
                << "0 - Назад\nВыбор: ";
            int mode = 0;
            if (!(std::cin >> mode)) return 1;
            std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
            if (mode == 1) {
                std::cout << "\nКоличество игроков:\n"
                    << "1 - Один игрок против соперника с заранее заданными командами\n"
                    << "2 - Два игрока\nВыбор: ";
                int players = 0;
                if (!(std::cin >> players)) return 1;
                std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
                if (players == 1) runSession<CaptureTerritoryRules, 1>();
                else if (players == 2) runSession<CaptureTerritoryRules, 2>();
                else { std::cout << "Неизвестное количество игроков.\n"; return 1; }
            }
            else if (mode == 2) runSession<SurvivalRules, 1>();
            else if (mode == 0) return 0;
            else { std::cout << "Неизвестный режим.\n"; return 1; }
            return 0;
        }
        if (choice == 0) return 0;
        std::cout << "Неизвестный пункт меню.\n";
        return 1;
    }
    catch (const std::exception& e) {
        std::cerr << "Ошибка: " << e.what() << "\n";
        return 1;
    }
}
