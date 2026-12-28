#include "game_internal.h"

GameSession& game_session(game* board) {
    return board->session;
}

GamePhase GameSession::phase() const {
    return board_.turn.phase == TurnPhase::GameOver ? GamePhase::Finished : phase_;
}

bool GameSession::start() {
    if (phase() != GamePhase::Ready) return false;
    phase_ = GamePhase::Playing;
    begin_turn(&board_);
    return true;
}

bool GameSession::pause() {
    if (phase() != GamePhase::Playing) return false;
    phase_ = GamePhase::Paused;
    ++board_.turn.revision;
    return true;
}

bool GameSession::resume() {
    if (phase() != GamePhase::Paused) return false;
    phase_ = GamePhase::Playing;
    ++board_.turn.revision;
    return true;
}
