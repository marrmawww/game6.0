#pragma once
#include <string>
#include <memory>

class GameState;
class State;

// Интерфейс игровой сессии, через который состояния управляют игрой (паттерн «Состояние»).
class IGameSession {
public:
    virtual ~IGameSession() {}
    virtual void beginTurn() = 0;          // сброс счётчика действий в начале хода
    virtual void nextTurn() = 0;           // смена текущего игрока + переход в TurnStartState
    virtual void requestEndTurn() = 0;     // досрочное завершение хода -> TurnEndState
    virtual bool resolveTurnEnd() = 0;     // эффекты конца хода; true — игра окончена
    virtual void consumeAction() = 0;      // успешное действие уменьшает счётчик
    virtual int getCurrentPlayer() const = 0;
    virtual int getPlayerCount() const = 0;
    virtual GameState& data() = 0;
    virtual bool save(const std::string& file) const = 0;
    virtual bool load(const std::string& file) = 0;
    virtual void changeState(std::unique_ptr<State> next) = 0;
};

class State {
public:
    explicit State(IGameSession* game) : game_(game) {}
    virtual ~State() {}
    virtual void enter() = 0;
    virtual void exit() = 0;
    virtual void handleInput(const std::string& input) = 0;
    virtual const char* name() const = 0;
protected:
    IGameSession* game_;
};

class TurnStartState : public State {
public:
    using State::State;
    void enter() override; void exit() override; void handleInput(const std::string&) override;
    const char* name() const override { return "TurnStartState"; }
};

class WaitingForActionState : public State {
public:
    using State::State;
    void enter() override; void exit() override; void handleInput(const std::string& input) override;
    const char* name() const override { return "WaitingForActionState"; }
};

class TurnEndState : public State {
public:
    using State::State;
    void enter() override; void exit() override; void handleInput(const std::string&) override;
    const char* name() const override { return "TurnEndState"; }
};

class GameOverState : public State {
public:
    using State::State;
    void enter() override; void exit() override; void handleInput(const std::string&) override;
    const char* name() const override { return "GameOverState"; }
};
