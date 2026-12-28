#include "game_internal.h"

TurnState turn_state(const game *g) {
    return g->turn;
}

static void transition(game *g, TurnPhase phase, TurnNotice notice = TurnNotice::None,
                       int variant = 0) {
    if (game_is_over(g)) phase = TurnPhase::GameOver;
    g->turn = {phase, g->turn.revision + 1, notice, variant};
}

void begin_turn(game* g) {
    TurnPhase next = TurnPhase::AwaitRoll;
    if (game_is_prison(g) || game_is_hospital(g)) next = TurnPhase::SkipTurn;
    else if (game_is_card(g)) next = TurnPhase::UseCard;
    transition(g, next);
}

static void roll(game *g) {
    // Leave the counter intact until the UI has shown how many days remain.
    if (game_is_prison(g)) {
        transition(g, TurnPhase::EndTurn, TurnNotice::SkipPrison, player_get_prison(g->nowplayer));
    } else if (game_is_hospital(g)) {
        transition(g, TurnPhase::EndTurn, TurnNotice::SkipHospital, player_get_hospital(g->nowplayer));
    } else {
        game_walk(g);
        transition(g, TurnPhase::ResolveLanding);
    }
}

static void resolve_landing(game *g) {
    TurnPhase next = TurnPhase::EndTurn;
    TurnNotice notice = TurnNotice::None;
    int variant = 0;
    const int land = game_get_blocktype(g);
    switch (land) {
    case LandSpace:
        switch (game_put_space(g)) {
        case OwnHouse:
            if (game_can_upgrade_house(g)) next = TurnPhase::UpgradeHouse;
            break;
        case OtherHouse:
            game_pay_cash(g);
            break;
        case Vacant:
            if (game_can_buy_house(g)) next = TurnPhase::BuyHouse;
            break;
        }
        break;
    case LandPoint10:
    case LandPoint30:
    case LandPoint50:
        game_put_point(g, land - LandPoint10 + 1);
        break;
    case LandShop:
        if (game_is_coin(g) && !game_is_card(g)) next = TurnPhase::BuyCard;
        break;
    case LandLottery:
        if (game_can_buy_lottery(g)) next = TurnPhase::BuyLottery;
        break;
    case LandNews:
        notice = TurnNotice::News;
        variant = dice_random(15);
        game_put_news(g, variant);
        break;
    case LandHospital:
        notice = TurnNotice::Hospital;
        variant = dice_random(2);
        game_put_hospital(g);
        break;
    case LandPark:
        notice = TurnNotice::Park;
        variant = dice_random(4);
        game_put_park(g, variant);
        break;
    case LandBank:
        notice = TurnNotice::Bank;
        game_put_bank(g);
        break;
    case LandPrison:
        notice = TurnNotice::Prison;
        variant = dice_random(3);
        game_put_prison(g);
        break;
    }
    transition(g, next, notice, variant);
}

bool turn_advance(game *g, unsigned long long revision) {
    if (!g || g->turn.revision != revision || game_is_over(g)) return false;
    if (g->session.phase() != GamePhase::Playing) return false;
    switch (g->turn.phase) {
    case TurnPhase::SkipTurn:
        roll(g); // Emits a notice without consuming a die roll.
        return true;
    case TurnPhase::ResolveLanding:
        resolve_landing(g);
        return true;
    case TurnPhase::EndTurn:
        if (g->turn.notice == TurnNotice::SkipPrison) game_reduce_prisonday(g);
        if (g->turn.notice == TurnNotice::SkipHospital) game_reduce_hospitalday(g);
        game_turn_round(g);
        ++g->session.number_;
        begin_turn(g);
        return true;
    default:
        return false;
    }
}

bool turn_submit(game *g, const player *actor, unsigned long long revision, TurnAction action) {
    if (!g || actor != g->nowplayer || revision != g->turn.revision || game_is_over(g))
        return false;

    // The original turn API permits starting a fresh match with its first roll.
    // Validate the input before starting so rejected commands never change state.
    if (g->session.phase() == GamePhase::Ready) {
        if (action != TurnAction::Roll || game_is_card(g)) return false;
        if (!g->session.start()) return false;
    }
    if (g->session.phase() != GamePhase::Playing) return false;
    if (action == TurnAction::Roll) {
        if (g->turn.phase != TurnPhase::AwaitRoll && g->turn.phase != TurnPhase::SkipTurn)
            return false;
        roll(g);
        return true;
    }
    if (action != TurnAction::Accept && action != TurnAction::Decline) return false;

    const bool accept = action == TurnAction::Accept;
    switch (g->turn.phase) {
    case TurnPhase::BuyHouse:
        if (accept) game_buy_house(g);
        break;
    case TurnPhase::UpgradeHouse:
        if (accept) game_upgrade_house(g);
        break;
    case TurnPhase::BuyCard:
        if (accept) game_put_shop(g, dice_random(CardCount));
        break;
    case TurnPhase::BuyLottery:
        if (accept) game_buy_lottery(g);
        break;
    case TurnPhase::UseCard:
        if (accept) game_use_card(g);
        transition(g, TurnPhase::AwaitRoll);
        return true;
    default:
        return false;
    }
    transition(g, TurnPhase::EndTurn);
    return true;
}
