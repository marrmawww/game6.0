#pragma once
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <vector>
#include "State.h"
#include "Rules.h"
#include "GameSnapshotAdapter.h"
#include "GameSaver.h"
#include "GameLoader.h"
#include "Logger.h"

// Политика очерёдности ходов, специализированная по числу участников (полная специализация шаблона).
template<int Players> struct TurnOrder;              // общий шаблон не определён: другие значения не компилируются

template<> struct TurnOrder<1> {
    static int next(int) { return 0; }               // ход всегда возвращается единственному игроку
    static constexpr bool scriptedOpponent = true;   // вторую сторону ведут заранее заданные команды
    static const char* describe() { return "один игрок"; }
};

template<> struct TurnOrder<2> {
    static int next(int current) { return 1 - current; } // поочерёдная передача хода
    static constexpr bool scriptedOpponent = false;
    static const char* describe() { return "два игрока, ходы по очереди"; }
};

template<class Rules, int Players>
class Game : public IGameSession {
    static_assert(Players == 1 || Players == 2, "Поддерживаются один или два игрока");
    static_assert(std::is_base_of<IGameRules, Rules>::value, "Rules должен реализовывать IGameRules");
    static_assert(!(std::is_same<Rules, SurvivalRules>::value&& Players == 2),
        "Режим «Выживание» рассчитан на одного игрока");
    using Order = TurnOrder<Players>;
public:
    // Единая контролируемая точка создания. Область единственности — комбинация <Rules, Players>
    // в пределах процесса. Повторный вызов с другими правилами — явный отказ (исключение).
    static Game& getInstance(const Rules& rules = Rules()) {
        static Game instance(rules);
        if (instance.rulesKey_ != rules.name())
            throw std::logic_error("Сессия уже создана с другими правилами. Для новой конфигурации нужен новый процесс/тип сессии.");
        return instance;
    }
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    void prepare() {
        if (prepared_) return;
        rules_.setup(state_);
        if (state_.players.size() < 2) throw std::runtime_error("Для игрового фасада нужны база игрока и база противника");
        state_.activatePlayer(rules_.getStartingPlayer());
        state_.turnNumber = 1; state_.finished = false; state_.winner = -1; state_.result.clear();
        prepared_ = true;
        bindFacadeCommands();
    }

    void start() {
        if (started_) throw std::logic_error("Сессия уже запущена");
        if (!prepared_) prepare();
        started_ = true;
        logEvent(LogLevel::Info, LogCategory::SystemEvent, "Game",
            "Старт режима: " + std::string(rules_.name()) + " (" + Order::describe() + ")");
        changeState(std::unique_ptr<State>(new TurnStartState(this)));
    }

    // Переходы выполняются циклом: состояние может запросить следующий переход из enter()/handleInput(),
    // а старые объекты состояний живут до следующего внешнего перехода (нет удаления «this» во время вызова).
    void changeState(std::unique_ptr<State> next) override {
        pending_ = std::move(next);
        if (switching_) return;
        switching_ = true;
        retired_.clear();
        while (pending_) {
            const std::string from = stateObject_ ? stateObject_->name() : "нет";
            if (stateObject_) { stateObject_->exit(); retired_.push_back(std::move(stateObject_)); }
            stateObject_ = std::move(pending_);
            logEvent(LogLevel::Info, LogCategory::SystemEvent, "Game",
                "Переход состояния: " + from + " -> " + stateObject_->name());
            stateObject_->enter();
        }
        switching_ = false;
    }

    // Смена текущего игрока и переход в TurnStartState.
    void nextTurn() override {
        if (!started_ || state_.finished) return;
        state_.activatePlayer(Order::next(state_.currentPlayer));
        bindFacadeCommands();
        state_.turnNumber = state_.controller.getTurn();
        changeState(std::unique_ptr<State>(new TurnStartState(this)));
    }

    // Досрочное завершение хода (next_turn / end turn).
    void requestEndTurn() override {
        if (!started_ || state_.finished) return;
        if (dynamic_cast<TurnEndState*>(stateObject_.get())) return;
        changeState(std::unique_ptr<State>(new TurnEndState(this)));
    }

    void endGame() {
        if (!started_ || state_.finished) return;
        finish(-1, "Игра завершена досрочно командой end_game");
        changeState(std::unique_ptr<State>(new GameOverState(this)));
    }

    bool handleSessionCommand(const std::string& command) {
        if (command == "start_game") {
            if (!started_) start();
            else std::cout << "Сессия уже запущена.\n";
            return true;
        }
        if (command == "next_turn") { requestEndTurn(); return true; }
        if (command == "end_game") { endGame(); return true; }
        return false;
    }

    int getCurrentPlayer() const override { return state_.currentPlayer; }
    int getPlayerCount() const override { return Players; }
    State* getState() { return stateObject_.get(); }
    const State* getState() const { return stateObject_.get(); }
    GameState& data() override { return state_; }
    const GameState& data() const { return state_; }

    void beginTurn() override {
        state_.actionsLeft = rules_.getMaxActionsPerTurn();
        state_.turnNumber = state_.controller.getTurn();
    }

    void consumeAction() override {
        if (state_.finished) return;
        if (state_.actionsLeft > 0) --state_.actionsLeft;
        if (state_.actionsLeft == 0) changeState(std::unique_ptr<State>(new TurnEndState(this)));
    }

    // Вызывается из TurnEndState: эффекты конца хода, ход соперника, проверка итогов.
    bool resolveTurnEnd() override {
        if (state_.finished) return true;
        rules_.onTurnEnd(state_);
        state_.updateControlPoints();
        if (checkResult()) return true;
        state_.controller.endTurn();
        if constexpr (Order::scriptedOpponent && std::is_same<Rules, CaptureTerritoryRules>::value)
            runOpponentCommands();
        state_.updateControlPoints();
        return checkResult();
    }

    bool save(const std::string& file) const override {
        GameMemento m = GameSnapshotAdapter::createMemento(state_.controller);
        m.sessionData.present = true; m.sessionData.started = started_; m.sessionData.finished = state_.finished;
        m.sessionData.playerCount = Players; m.sessionData.currentPlayer = state_.currentPlayer;
        m.sessionData.actionsLeft = state_.actionsLeft; m.sessionData.rulesName = rulesKey_;
        m.sessionData.scores = state_.scores; m.sessionData.controlOwners = state_.controlOwners;
        for (const auto& p : state_.controlPoints) { m.sessionData.controlPointX.push_back(p.first); m.sessionData.controlPointY.push_back(p.second); }
        GameSaver().save(m, file); return true;
    }

    bool load(const std::string& file) override {
        GameMemento m = GameLoader().load(file);
        if (!m.sessionData.present) throw std::runtime_error("Файл не содержит данные сессии ЛР6; загрузка отклонена");
        if (m.sessionData.playerCount != Players || m.sessionData.rulesName != rulesKey_)
            throw std::runtime_error("Сохранение создано для другого режима или числа игроков");
        if (m.sessionData.controlOwners.size() != m.sessionData.controlPointX.size())
            throw std::runtime_error("Неполные данные контрольных точек");
        GameSnapshotAdapter::restore(state_.controller, m);
        const auto& bases = state_.controller.getBases();
        if (bases.size() < 2) throw std::runtime_error("В сохранении отсутствуют обе стороны");
        state_.players.clear(); for (const auto& b : bases) state_.players.push_back(b.get());
        state_.controlPoints.clear();
        for (size_t i = 0; i < m.sessionData.controlPointX.size(); ++i)
            state_.controlPoints.push_back({ m.sessionData.controlPointX[i],m.sessionData.controlPointY[i] });
        state_.controlOwners = m.sessionData.controlOwners; state_.scores = m.sessionData.scores;
        state_.currentPlayer = m.sessionData.currentPlayer; state_.actionsLeft = m.sessionData.actionsLeft;
        state_.finished = m.sessionData.finished; started_ = m.sessionData.started; prepared_ = true;
        state_.winner = -1; state_.result = state_.finished ? "Загружена завершённая партия" : "";
        state_.turnNumber = state_.controller.getTurn();
        state_.activatePlayer(state_.currentPlayer); bindFacadeCommands();
        if (state_.finished) changeState(std::unique_ptr<State>(new GameOverState(this)));
        else if (started_) changeState(std::unique_ptr<State>(new WaitingForActionState(this)));
        return true;
    }

    const Rules& rules() const { return rules_; }

private:
    explicit Game(const Rules& rules)
        : rules_(rules), state_(20, 12), rulesKey_(rules.name()), started_(false), prepared_(false), switching_(false) {
    }

    void finish(int winner, const std::string& text) {
        state_.finished = true; state_.winner = winner; state_.result = text;
    }

    // Итог формулируется с точки зрения текущего игрока; для двух игроков поражение одного — победа другого.
    bool checkResult() {
        const int me = state_.currentPlayer;
        if (rules_.isVictory(state_)) {
            finish(me, "Победа игрока " + std::to_string(me + 1) + " — режим «" + rules_.name() + "»");
            return true;
        }
        if (rules_.isDefeat(state_)) {
            if (Players == 2) {
                const int other = Order::next(me);
                finish(other, "Поражение игрока " + std::to_string(me + 1) + ", побеждает игрок " + std::to_string(other + 1));
            }
            else {
                finish(-1, "Поражение — режим «" + std::string(rules_.name()) + "»");
            }
            return true;
        }
        return false;
    }

    // Обработчик назначается каждому фасаду один раз: повторное присваивание std::function
    // во время его же вызова (next_turn приходит именно через него) уничтожило бы исполняемый объект.
    void bindFacadeCommands() {
        GameFacade* f = state_.facade;
        if (!f || std::find(boundFacades_.begin(), boundFacades_.end(), f) != boundFacades_.end()) return;
        f->setSessionCommandHandler([this](const std::string& c) { return handleSessionCommand(c); });
        boundFacades_.push_back(f);
    }

    void runOpponentCommands() {
        if (state_.players.size() < 2 || state_.controlPoints.empty()) return;
        Base& opponent = *state_.players[1]; Base& player = *state_.players[0];
        const auto opponentUnits = opponent.getUnits(); const auto playerUnits = player.getUnits();
        for (const auto& attacker : opponentUnits) {
            if (!attacker || !attacker->isAlive()) continue;
            bool attacked = false;
            for (const auto& target : playerUnits) {
                if (target && target->isAlive() && state_.controller.attackUnit(*attacker, *target)) { attacked = true; break; }
            }
            if (attacked) continue;
            int tx = state_.controlPoints.front().first, ty = state_.controlPoints.front().second;
            int best = 100000;
            for (size_t i = 0; i < state_.controlPoints.size(); ++i) {
                if (i < state_.controlOwners.size() && state_.controlOwners[i] == 1) continue;
                int d = std::max(std::abs(attacker->getX() - state_.controlPoints[i].first), std::abs(attacker->getY() - state_.controlPoints[i].second));
                if (d < best) { best = d; tx = state_.controlPoints[i].first; ty = state_.controlPoints[i].second; }
            }
            const int sx = (tx > attacker->getX()) ? 1 : (tx < attacker->getX() ? -1 : 0);
            const int sy = (ty > attacker->getY()) ? 1 : (ty < attacker->getY() ? -1 : 0);
            const int moves[8][2] = { {sx,sy},{sx,0},{0,sy},{-sy,sx},{sy,-sx},{-sx,0},{0,-sy},{-sx,-sy} };
            for (const auto& move : moves) if ((move[0] || move[1]) && state_.controller.moveUnit(*attacker, move[0], move[1])) break;
        }
    }

    Rules rules_;
    GameState state_;
    std::string rulesKey_;
    bool started_;
    bool prepared_;
    bool switching_;
    std::unique_ptr<State> stateObject_;
    std::unique_ptr<State> pending_;
    std::vector<std::unique_ptr<State>> retired_;
    std::vector<GameFacade*> boundFacades_;
};
