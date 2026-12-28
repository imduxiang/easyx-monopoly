#include "game.h"
#include "session.h"
#include <iostream>
#include <memory>
#include <string>

static const char* prompt(TurnPhase question) {
    switch (question) {
    case TurnPhase::UseCard: return "Use card";
    case TurnPhase::BuyHouse: return "Buy house for 500";
    case TurnPhase::UpgradeHouse: return "Upgrade house for 300";
    case TurnPhase::BuyCard: return "Draw card for 50 points";
    case TurnPhase::BuyLottery: return "Buy lottery ticket for 200";
    default: return "";
    }
}

static const char* event_name(TurnNotice notice) {
    switch (notice) {
    case TurnNotice::SkipPrison: return "Skip turn in prison, days left";
    case TurnNotice::SkipHospital: return "Skip turn in hospital, days left";
    case TurnNotice::News: return "News";
    case TurnNotice::Hospital: return "Hospital";
    case TurnNotice::Park: return "Park";
    case TurnNotice::Bank: return "Bank";
    case TurnNotice::Prison: return "Prison";
    case TurnNotice::None: return "";
    }
    return "";
}

static void show_player(player* p) {
    std::cout << player_get_name(p) << " | cash " << player_get_cash(p)
              << " | points " << player_get_coin(p) << " | houses " << player_get_count(p)
              << " | position (" << player_get_x(p) / 60 << ", " << player_get_y(p) / 60 << ")";
    if (player_get_card(p)) std::cout << " | " << card_get_name(player_get_card(p));
    std::cout << '\n';
}

int main() {
    std::unique_ptr<game, decltype(&game_destroy)> board(game_create(), game_destroy);
    if (!board) return 1;
    GameSession& session = game_session(board.get());
    session.start();
    std::cout << "Commands: roll, yes, no, pause, resume, quit\n";
    while (session.phase() != GamePhase::Finished) {
        player* actor = game_get_nowplayer(board.get());
        const bool paused = session.phase() == GamePhase::Paused;
        const TurnState state = turn_state(board.get());
        if (!paused && (state.phase == TurnPhase::ResolveLanding ||
                        state.phase == TurnPhase::EndTurn ||
                        state.phase == TurnPhase::SkipTurn)) {
            if (!turn_advance(board.get(), state.revision)) return 1;
            const TurnState result = turn_state(board.get());
            if (result.notice != TurnNotice::None) {
                std::cout << player_get_name(actor) << " - " << event_name(result.notice);
                if (result.variant) std::cout << " " << result.variant;
                std::cout << '\n';
            }
            continue;
        }
        if (paused) std::cout << "Paused [resume/quit] > ";
        else {
            show_player(game_get_player1(board.get()));
            show_player(game_get_player2(board.get()));
            std::cout << "Turn " << session.turn_number() << " - " << player_get_name(actor);
            if (state.phase == TurnPhase::AwaitRoll) std::cout << " [roll] > ";
            else std::cout << " - " << prompt(state.phase) << "? [yes/no] > ";
        }
        std::string input;
        if (!(std::cin >> input) || input == "quit") return 0;
        bool accepted = false;
        if (input == "pause") accepted = session.pause();
        else if (input == "resume") accepted = session.resume();
        else if (input == "yes") accepted = turn_submit(board.get(), actor, state.revision, TurnAction::Accept);
        else if (input == "no") accepted = turn_submit(board.get(), actor, state.revision, TurnAction::Decline);
        else if (input == "roll") {
            accepted = turn_submit(board.get(), actor, state.revision, TurnAction::Roll);
            if (accepted) std::cout << "Rolled " << dice_get_point(game_get_dice(board.get())) << '\n';
        }
        if (!accepted) std::cout << "Action unavailable.\n";
    }
    show_player(game_get_player1(board.get()));
    show_player(game_get_player2(board.get()));
    std::cout << "Game over. " << player_get_name(game_get_nowplayer(board.get())) << " lost.\n";
}
