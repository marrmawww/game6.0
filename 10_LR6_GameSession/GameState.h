#pragma once
#include <memory>
#include <vector>
#include <string>
#include <stdexcept>
#include "GameController.h"
#include "GameMediator.h"
#include "GameFacade.h"

class GameState {
public:
    explicit GameState(int width = 20, int height = 12, int seed = 1)
        : controller(width, height, seed), currentPlayer(0), turnNumber(1), actionsLeft(0),
        finished(false), winner(-1) {
    }
    GameController controller;
    std::vector<Base*> players;
    std::vector<int> scores;                       // раздельный учёт результата по игрокам
    std::vector<std::pair<int, int> > controlPoints;
    std::vector<int> controlOwners;                // -1 нейтральная, иначе индекс игрока
    int currentPlayer;
    int turnNumber;
    int actionsLeft;
    bool finished;
    int winner;                                    // -1 — нет победителя (поражение в одиночном режиме / досрочно)
    std::string result;                            // текст итога для GameOverState
    // Фасад текущего игрока. Фасады создаются один раз на игрока и не удаляются при смене хода:
    // смена хода часто происходит ВНУТРИ вызова facade->processInput(...), и удаление фасада
    // в этот момент приводило к обращению к освобождённой памяти (bad allocation в MSVC Debug).
    GameFacade* facade = nullptr;

    void activatePlayer(int index) {
        if (players.size() < 2) throw std::runtime_error("Для фасада нужны две базы");
        if (index < 0 || index > 1) throw std::runtime_error("Неверный номер игрока");
        if (facadeBases_.size() != players.size() || facadeBases_ != players) rebuildFacades();
        currentPlayer = index;
        facade = facades_[index].get();
    }

private:
    std::vector<Base*> facadeBases_;                        // базы, для которых построены фасады
    std::vector<std::unique_ptr<GameMediator> > mediators_;
    std::vector<std::unique_ptr<GameFacade> > facades_;
    std::vector<std::unique_ptr<GameMediator> > retiredMediators_; // старые объекты живут до конца сессии
    std::vector<std::unique_ptr<GameFacade> > retiredFacades_;

    void rebuildFacades() {
        for (auto& f : facades_) retiredFacades_.push_back(std::move(f));
        for (auto& m : mediators_) retiredMediators_.push_back(std::move(m));
        facades_.clear(); mediators_.clear();
        for (int i = 0; i < 2; ++i) {
            mediators_.emplace_back(new GameMediator(controller, *players[i], *players[1 - i]));
            facades_.emplace_back(new GameFacade(*mediators_.back()));
        }
        facadeBases_ = players;
    }
public:
    void updateControlPoints() {
        for (size_t p = 0; p < controlPoints.size(); ++p) {
            int x = controlPoints[p].first, y = controlPoints[p].second;
            int owner = -1;
            for (size_t i = 0; i < players.size(); ++i) {
                const auto& units = players[i]->getUnits();
                for (const auto& u : units) if (u->isAlive() && u->getX() == x && u->getY() == y) owner = static_cast<int>(i);
            }
            if (owner >= 0) controlOwners[p] = owner;
        }
        if (scores.size() < players.size()) scores.resize(players.size(), 0);
        for (size_t i = 0; i < players.size(); ++i) {
            int count = 0; for (int owner : controlOwners) if (owner == static_cast<int>(i)) ++count;
            scores[i] = count;
        }
    }
};
