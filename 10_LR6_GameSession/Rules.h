#pragma once
#include "IGameRules.h"
#include "Resources.h"
#include "TreasureChest.h"
#include "Trap.h"
#include "Altar.h"
#include "EnergySource.h"
#include <vector>
#include <memory>

namespace LR6Maps {
    inline std::vector<std::string> capture() {
        return {
            "....................",
            "..***.......***.....",
            "..***.......***.....",
            ".....**...**........",
            ".......*.*..........",
            "....*.......*.......",
            "....*.......*.......",
            ".......*.*..........",
            ".....**...**........",
            "..***.......***.....",
            "..***.......***.....",
            "...................."
        };
    }
    inline std::vector<std::string> survival() {
        return {
            "....................",
            "....***.......***...",
            "...*****.....*****..",
            "....***.......***...",
            "....................",
            "......**...**.......",
            ".....***...***......",
            "......**...**.......",
            "....................",
            "...***.........***..",
            "..*****.......*****.",
            "...***.........***.."
        };
    }
}

class CaptureTerritoryRules : public IGameRules {
public:
    static const int kTurnLimit = 40;   // лимит ходов: превышение без захвата всех точек — поражение

    void setup(GameState& s) const override {
        s.controller.map().loadFromText(LR6Maps::capture());
        Base& a = s.controller.addBase("База игрока 1", 'B', 1, 1, 120, 12, 2);
        Base& b = s.controller.addBase("База игрока 2", 'R', 18, 10, 120, 12, 2);
        a.addResources(Resources(300, 150, 100, 0)); b.addResources(Resources(300, 150, 100, 0));
        s.players = { &a,&b }; s.scores = { 0,0 };
        s.controller.spawnUnit(a, UnitKind::Swordsman, 2, 1);
        s.controller.spawnUnit(a, UnitKind::LightArcher, 2, 2);
        s.controller.spawnUnit(b, UnitKind::Swordsman, 17, 10);
        s.controller.spawnUnit(b, UnitKind::LightArcher, 17, 9);
        s.controlPoints = { {6,3},{10,6},{14,8} }; s.controlOwners.assign(3, -1);
        for (const auto& p : s.controlPoints)
            s.controller.map().placeNeutralObject(p.first, p.second, std::unique_ptr<NeutralObject>(new TreasureChest(Resources(25, 10, 5, 0))));
        s.controller.map().placeNeutralObject(4, 8, std::unique_ptr<NeutralObject>(new Trap(20)));
        s.controller.map().placeNeutralObject(15, 3, std::unique_ptr<NeutralObject>(new EnergySource()));
    }
    bool isVictory(const GameState& s) const override {
        if (s.players.size() < 2) return false;
        for (int owner : s.controlOwners) if (owner != s.currentPlayer) return false;
        return !s.controlOwners.empty();
    }
    bool isDefeat(const GameState& s) const override {
        if (s.players.size() < 2 || s.currentPlayer < 0 || s.currentPlayer >= static_cast<int>(s.players.size())) return true;
        if (s.players[s.currentPlayer]->isDestroyed()) return true;           // база уничтожена
        if (s.turnNumber > kTurnLimit) return true;                             // превышен лимит ходов
        const int rival = 1 - s.currentPlayer;                                    // все точки у соперника
        if (s.controlOwners.empty()) return false;
        for (int owner : s.controlOwners) if (owner != rival) return false;
        return true;
    }
    int getMaxActionsPerTurn() const override { return 3; }
    const char* name() const override { return "Захват территории"; }
};

class SurvivalRules : public IGameRules {
public:
    void setup(GameState& s) const override {
        s.controller.map().loadFromText(LR6Maps::survival());
        Base& player = s.controller.addBase("Защищаемая база", 'B', 2, 6, 600, 20, 3);
        Base& enemy = s.controller.addBase("Лагерь врагов", 'R', 17, 6, 500, 40, 0);
        player.addResources(Resources(180, 80, 40, 0));
        s.players = { &player,&enemy }; s.scores = { 0 };
        s.controller.spawnUnit(player, UnitKind::Swordsman, 3, 6);
        s.controller.spawnUnit(player, UnitKind::LightArcher, 3, 7);
        s.controller.map().placeNeutralObject(5, 3, std::unique_ptr<NeutralObject>(new TreasureChest(Resources(40, 20, 10, 0))));
        s.controller.map().placeNeutralObject(6, 9, std::unique_ptr<NeutralObject>(new Trap(15)));
        s.controller.map().placeNeutralObject(14, 2, std::unique_ptr<NeutralObject>(new Altar()));
    }
    bool isVictory(const GameState& s) const override {
        return s.turnNumber > 15 && !s.players.empty() && !s.players[0]->isDestroyed();
    }
    bool isDefeat(const GameState& s) const override {
        return s.players.empty() || s.players[0]->isDestroyed();
    }
    int getMaxActionsPerTurn() const override { return 3; }
    void onTurnEnd(GameState& s) const override {
        if (s.turnNumber > 15 || s.players.size() < 2) return;
        Base& enemy = *s.players[1];
        const UnitKind kind = (s.turnNumber % 5 == 0) ? UnitKind::Cataphract : UnitKind::Swordsman;
        // Враги появляются в выделенной зоне, поиск проходит по всей зоне и не пытается
        // многократно создать юнита в заведомо занятой клетке.
        std::shared_ptr<Unit> attacker;
        const int xs[] = { 8,9,10,11,12,13,14,15,16 };
        const int ys[] = { 1,2,3,4,5,6,7,8,9,10 };
        for (int y : ys) {
            for (int x : xs) {
                if (!s.controller.map().getTerrain(x, y).isPassable(kind)) continue;
                attacker = s.controller.spawnUnit(enemy, kind, x, y);
                if (attacker) break;
            }
            if (attacker) break;
        }
        if (attacker) {
            attacker->addAttackBuff(2 + s.turnNumber, 100);   // каждая волна сильнее предыдущей
            attacker->addSpeedBuff(1 + s.turnNumber / 5, 100);
            attacker->addRangeBuff(20, 100);
            s.controller.attackBase(*attacker, *s.players[0]);
        }
        if (s.turnNumber == 15) {                            // босс в конце
            std::shared_ptr<Unit> boss;
            for (int y : ys) {
                for (int x : xs) {
                    if (!s.controller.map().getTerrain(x, y).isPassable(UnitKind::GryphonRider)) continue;
                    boss = s.controller.spawnUnit(enemy, UnitKind::GryphonRider, x, y);
                    if (boss) break;
                }
                if (boss) break;
            }
            if (boss) {
                boss->addAttackBuff(30, 100); boss->addSpeedBuff(5, 100); boss->addRangeBuff(20, 100);
                s.controller.attackBase(*boss, *s.players[0]);
            }
        }
    }
    const char* name() const override { return "Выживание"; }
};
