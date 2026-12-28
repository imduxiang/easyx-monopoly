#include "controller.h"
#include "game.h"
#include "session.h"
#include "window.h"
#include <new>

struct controller {
    game* board = nullptr;
    window* view = nullptr;
};

controller* controller_create() { return new (std::nothrow) controller; }
void controller_destroy(controller* c) { delete c; }
game* controller_get_game(controller* c) { return c->board; }
window* controller_get_window(controller* c) { return c->view; }
void controller_set_game(controller* c, game* board) { c->board = board; }
void controller_set_window(controller* c, window* view) { c->view = view; }

static void show_notice(window* view, const TurnState& state) {
    switch (state.notice) {
    case TurnNotice::SkipPrison: window_show_prisonday(view, state.variant); break;
    case TurnNotice::SkipHospital: window_show_hospitalday(view, state.variant); break;
    case TurnNotice::News: window_show_news(view, state.variant); break;
    case TurnNotice::Park: window_show_park(view, state.variant); break;
    case TurnNotice::Hospital: window_show_hospital(view, state.variant); break;
    case TurnNotice::Prison: window_show_prison(view, state.variant); break;
    case TurnNotice::Bank: window_show_bank(view); break;
    case TurnNotice::None: break;
    }
}

// Capture both the actor and revision before a modal dialog can block.
static void run_until_roll(controller* c) {
    game* g = c->board;
    window* w = c->view;
    for (;;) {
        const TurnState state = turn_state(g);
        player* actor = game_get_nowplayer(g);
        bool accept = false;
        switch (state.phase) {
        case TurnPhase::AwaitRoll:
            window_fresh(w);
            return;
        case TurnPhase::GameOver:
            show_notice(w, state);
            window_show_over(w);
            return;
        case TurnPhase::ResolveLanding:
        case TurnPhase::SkipTurn:
            window_fresh(w);
            if (!turn_advance(g, state.revision)) return;
            continue;
        case TurnPhase::EndTurn:
            show_notice(w, state);
            if (!turn_advance(g, state.revision)) return;
            continue;
        case TurnPhase::BuyHouse: accept = window_show_isBuyHouseMessage(w); break;
        case TurnPhase::UpgradeHouse: accept = window_show_isUpgradeHouseMessage(w); break;
        case TurnPhase::BuyCard: accept = window_show_isBuyCardMessage(w); break;
        case TurnPhase::BuyLottery: accept = window_show_isBuyLotteryMessage(w); break;
        case TurnPhase::UseCard:
            window_fresh(w);
            accept = window_show_isUseCardMessage(w);
            break;
        }
        if (!turn_submit(g, actor, state.revision,
                         accept ? TurnAction::Accept : TurnAction::Decline)) return;
    }
}

void controller_start(controller* c) {
    if (game_session(c->board).start()) run_until_roll(c);
}

void click_dice_event(controller* c) {
    GameSession& session = game_session(c->board);
    if (session.phase() == GamePhase::Ready) {
        controller_start(c);
        if (session.turn_number() != 1) return;
    }
    const TurnState state = turn_state(c->board);
    if (state.phase != TurnPhase::AwaitRoll) return;
    if (turn_submit(c->board, game_get_nowplayer(c->board), state.revision, TurnAction::Roll))
        run_until_roll(c);
}
