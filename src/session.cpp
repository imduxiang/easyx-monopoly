#include "game_internal.h"

GameSession& game_session(game* board) {
    return board->session;
}

unsigned GameSession::turn_number() const { return board_.state.turn_number; }

GamePhase GameSession::phase() const {
    return board_.state.turn.phase == TurnPhase::GameOver ? GamePhase::Finished : board_.state.phase;
}

bool GameSession::start() {
    if (phase() != GamePhase::Ready) return false;
    board_.state.phase = GamePhase::Playing;
    begin_turn(&board_);
    return true;
}

bool GameSession::pause() {
    if (phase() != GamePhase::Playing) return false;
    board_.state.phase = GamePhase::Paused;
    ++board_.state.turn.revision;
    return true;
}

bool GameSession::resume() {
    if (phase() != GamePhase::Paused) return false;
    board_.state.phase = GamePhase::Playing;
    ++board_.state.turn.revision;
    return true;
}
