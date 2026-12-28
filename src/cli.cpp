#include "game.h"
#include "session.h"
#include <iostream>
#include <memory>
#include <string>

static const char* prompt(Decision question) {
    switch (question) {
    case Decision::UseCard: return "Use card";
    case Decision::BuyHouse: return "Buy house for 500";
    case Decision::UpgradeHouse: return "Upgrade house for 300";
    case Decision::BuyCard: return "Draw card for 50 points";
    case Decision::BuyLottery: return "Buy lottery ticket for 200";
    case Decision::None: return "";
    }
    return "";
}

static const char* event_name(Notice notice) {
    switch (notice) {
    case Notice::PrisonDay: return "Skip turn in prison, days left";
    case Notice::HospitalDay: return "Skip turn in hospital, days left";
    case Notice::News: return "News";
    case Notice::Hospital: return "Hospital";
    case Notice::Park: return "Park";
    case Notice::Bank: return "Bank";
    case Notice::Prison: return "Prison";
    case Notice::None: return "";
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
    const TurnMachine& turn = session.turn();
    session.start();
    std::cout << "Commands: roll, yes, no, pause, resume, quit\n";
    while (session.phase() != GamePhase::Finished) {
        player* actor = game_get_nowplayer(board.get());
        const bool paused = session.phase() == GamePhase::Paused;
        if (!paused && turn.phase() != TurnPhase::AwaitRoll &&
            turn.phase() != TurnPhase::AwaitDecision) {
            StepResult result = session.advance();
            if (!result.accepted) return 1;
            if (result.notice != Notice::None) {
                std::cout << player_get_name(actor) << " - " << event_name(result.notice);
                if (result.value) std::cout << " " << result.value;
                std::cout << '\n';
            }
            continue;
        }
        if (paused) std::cout << "Paused [resume/quit] > ";
        else {
            show_player(game_get_player1(board.get()));
            show_player(game_get_player2(board.get()));
            std::cout << "Turn " << turn.number() << " - " << player_get_name(actor);
            if (turn.phase() == TurnPhase::AwaitRoll) std::cout << " [roll] > ";
            else std::cout << " - " << prompt(turn.decision()) << "? [yes/no] > ";
        }
        std::string input;
        if (!(std::cin >> input) || input == "quit") return 0;
        bool accepted = false;
        if (input == "pause") accepted = session.pause();
        else if (input == "resume") accepted = session.resume();
        else if (input == "yes") accepted = session.submit(actor, Action::Accept).accepted;
        else if (input == "no") accepted = session.submit(actor, Action::Decline).accepted;
        else if (input == "roll") {
            accepted = session.submit(actor, Action::Roll).accepted;
            if (accepted) std::cout << "Rolled " << dice_get_point(game_get_dice(board.get())) << '\n';
        }
        if (!accepted) std::cout << "Action unavailable.\n";
    }
    show_player(game_get_player1(board.get()));
    show_player(game_get_player2(board.get()));
    std::cout << "Game over. " << player_get_name(game_get_nowplayer(board.get())) << " lost.\n";
}
