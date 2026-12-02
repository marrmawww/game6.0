#pragma once
#include "GameState.h"
class IGameRules {
public:
    virtual ~IGameRules() {}
    virtual void setup(GameState& state) const = 0;
    virtual bool isVictory(const GameState& state) const = 0;
    virtual bool isDefeat(const GameState& state) const = 0;
    virtual int getMaxActionsPerTurn() const = 0;
    virtual int getStartingPlayer() const { return 0; }
    virtual void onTurnEnd(GameState&) const {}
    virtual const char* name() const = 0;
};
