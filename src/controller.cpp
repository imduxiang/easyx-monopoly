#include <stdlib.h>

#include "game.h"
#include "window.h"
#include "controller.h"
#include "turn.h"

struct controller{
	struct game *game;
	struct window *window;
};

struct controller *controller_create(){
	struct controller *controller = (struct controller *)malloc(sizeof(struct controller));
	if(controller == NULL) return NULL;
	
	controller->game = NULL;
	controller->window = NULL;
	return controller;
}

void controller_destroy(struct controller *controller){
	if(controller == NULL) return ;
	
	free(controller);
	return ;
}

struct game *controller_get_game(controller *controller){
	return controller->game;
}

struct window *controller_get_window(controller *controller){
	return controller->window;
}

void controller_set_game(controller *controller, game *game){
	controller->game = game;
	
	return ;
}
void controller_set_window(controller *controller, window *window){
	controller->window = window;
	
	return ;
}

static void show_notice(window *w, const TurnState &state) {
    switch (state.notice) {
    case TurnNotice::None: break;
    case TurnNotice::News: window_show_news(w, state.variant); break;
    case TurnNotice::Hospital: window_show_hospital(w, state.variant); break;
    case TurnNotice::Prison: window_show_prison(w, state.variant); break;
    case TurnNotice::Park: window_show_park(w, state.variant); break;
    case TurnNotice::Bank: window_show_bank(w); break;
    case TurnNotice::SkipHospital: window_show_hospitalday(w); break;
    case TurnNotice::SkipPrison: window_show_prisonday(w); break;
    }
}

void click_dice_event(controller *c) {
    game *g = c->game;
    window *w = c->window;
    if (!turn_submit(g, game_get_nowplayer(g), turn_state(g).revision, TurnAction::Roll))
        return;

    // The local UI answers synchronously. A different client can pause at
    // any prompt and send its answer with the revision it was shown.
    for (;;) {
        const TurnState state = turn_state(g);
        player *actor = game_get_nowplayer(g);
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
            window_fresh(w);
            if (!turn_advance(g, state.revision)) return;
            continue;
        case TurnPhase::EndTurn:
            show_notice(w, state);
            if (!turn_advance(g, state.revision)) return;
            continue;
        case TurnPhase::BuyHouse:
            accept = window_show_isBuyHouseMessage(w);
            break;
        case TurnPhase::UpgradeHouse:
            accept = window_show_isUpgradeHouseMessage(w);
            break;
        case TurnPhase::BuyCard:
            accept = window_show_isBuyCardMessage(w);
            break;
        case TurnPhase::BuyLottery:
            accept = window_show_isBuyLotteryMessage(w);
            break;
        case TurnPhase::UseCard:
            window_fresh(w);
            accept = window_show_isUseCardMessage(w);
            break;
        }
        if (!turn_submit(g, actor, state.revision,
                         accept ? TurnAction::Accept : TurnAction::Decline)) return;
    }
}
