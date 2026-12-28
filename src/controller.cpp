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

static bool confirm(window* view, Decision question) {
    switch (question) {
    case Decision::UseCard: return window_show_isUseCardMessage(view);
    case Decision::BuyHouse: return window_show_isBuyHouseMessage(view);
    case Decision::UpgradeHouse: return window_show_isUpgradeHouseMessage(view);
    case Decision::BuyCard: return window_show_isBuyCardMessage(view);
    case Decision::BuyLottery: return window_show_isBuyLotteryMessage(view);
    case Decision::None: return false;
    }
    return false;
}

static void show_notice(window* view, const StepResult& result) {
    switch (result.notice) {
    case Notice::PrisonDay: window_show_prisonday(view, result.value); break;
    case Notice::HospitalDay: window_show_hospitalday(view, result.value); break;
    case Notice::News: window_show_news(view, result.value); break;
    case Notice::Park: window_show_park(view, result.value); break;
    case Notice::Hospital: window_show_hospital(view, result.value); break;
    case Notice::Prison: window_show_prison(view, result.value); break;
    case Notice::Bank: window_show_bank(view); break;
    case Notice::None: break;
    }
}

// The local UI answers synchronously. Other clients can leave decisions pending.
static void run_until_roll(controller* c) {
    GameSession& session = game_session(c->board);
    while (session.phase() == GamePhase::Playing) {
        const TurnPhase phase = session.turn().phase();
        if (phase == TurnPhase::AwaitRoll) return;

        StepResult result(false);
        if (phase == TurnPhase::AwaitDecision) {
            const bool yes = confirm(c->view, session.turn().decision());
            result = session.submit(game_get_nowplayer(c->board),
                                    yes ? Action::Accept : Action::Decline);
        } else {
            result = session.advance();
        }
        if (!result.accepted) return;
        show_notice(c->view, result);
        if (session.phase() == GamePhase::Finished) {
            window_show_over(c->view);
            return;
        }
        if (phase == TurnPhase::End || phase == TurnPhase::AwaitDecision)
            window_fresh(c->view);
    }
}

void controller_start(controller* c) {
    if (game_session(c->board).start()) run_until_roll(c);
}

void click_dice_event(controller* c) {
    GameSession& session = game_session(c->board);
    player* actor = game_get_nowplayer(c->board);
    if (session.phase() == GamePhase::Ready) controller_start(c);
    if (!session.submit(actor, Action::Roll).accepted) return;
    window_fresh(c->view);
    run_until_roll(c);
}
