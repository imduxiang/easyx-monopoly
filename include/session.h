#ifndef MONOPOLY_SESSION_H
#define MONOPOLY_SESSION_H

#include "turn.h"

enum class GamePhase { Ready, Playing, Paused, Finished };

// The session owns the lifecycle. Both clients use the same revisioned turn API.
class GameSession {
public:
    GameSession(const GameSession&) = delete;
    GameSession& operator=(const GameSession&) = delete;
    GamePhase phase() const;
    bool start();
    bool pause();
    bool resume();
    unsigned turn_number() const;

private:
    friend struct game;
    explicit GameSession(game& board) : board_(board) {}
    game& board_;
};

GameSession& game_session(game* board);

#endif
