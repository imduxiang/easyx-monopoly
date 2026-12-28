#include "session.h"
#include "game.h"

bool GameSession::start() {
    if (phase_ != GamePhase::Ready) return false;
    phase_ = GamePhase::Playing;
    return true;
}

bool GameSession::pause() {
    if (phase_ != GamePhase::Playing) return false;
    phase_ = GamePhase::Paused;
    return true;
}

bool GameSession::resume() {
    if (phase_ != GamePhase::Paused) return false;
    phase_ = GamePhase::Playing;
    return true;
}

StepResult GameSession::finishStep(StepResult result) {
    if (turn_.phase() == TurnPhase::Finished) phase_ = GamePhase::Finished;
    return result;
}

StepResult GameSession::advance() {
    if (phase_ != GamePhase::Playing) return false;
    return finishStep(turn_.advance(board_));
}

StepResult GameSession::submit(const player* actor, Action action) {
    if (phase_ != GamePhase::Playing || actor != game_get_nowplayer(&board_))
        return false;
    return finishStep(turn_.submit(board_, action));
}

StepResult TurnMachine::ask(Decision question) {
    pending_ = question;
    phase_ = TurnPhase::AwaitDecision;
    return true;
}

void TurnMachine::settle(game& board) {
    phase_ = game_is_over(&board) ? TurnPhase::Finished : TurnPhase::End;
}

StepResult TurnMachine::advance(game& board) {
    player* active = game_get_nowplayer(&board);
    switch (phase_) {
    case TurnPhase::Start:
        if (game_is_over(&board)) {
            phase_ = TurnPhase::Finished;
            return true;
        }
        if (game_is_prison(&board)) {
            const int days = player_get_prison(active);
            game_reduce_prisonday(&board);
            phase_ = TurnPhase::End;
            return {true, Notice::PrisonDay, days};
        }
        if (game_is_hospital(&board)) {
            const int days = player_get_hospital(active);
            game_reduce_hospitalday(&board);
            phase_ = TurnPhase::End;
            return {true, Notice::HospitalDay, days};
        }
        if (game_is_card(&board)) return ask(Decision::UseCard);
        phase_ = TurnPhase::AwaitRoll;
        return true;
    case TurnPhase::ResolveTile:
        return resolve(board);
    case TurnPhase::End:
        game_turn_round(&board);
        ++number_;
        phase_ = TurnPhase::Start;
        return true;
    default:
        return false; // No implicit answers or rolls.
    }
}

StepResult TurnMachine::submit(game& board, Action action) {
    if (phase_ == TurnPhase::AwaitRoll && action == Action::Roll) {
        game_walk(&board);
        phase_ = TurnPhase::ResolveTile;
        return true;
    }
    if (phase_ != TurnPhase::AwaitDecision ||
        (action != Action::Accept && action != Action::Decline)) return false;

    const Decision question = pending_;
    pending_ = Decision::None;
    if (action == Action::Accept) {
        switch (question) {
        case Decision::UseCard: game_use_card(&board); break;
        case Decision::BuyHouse: game_buy_house(&board); break;
        case Decision::UpgradeHouse: game_upgrade_house(&board); break;
        case Decision::BuyCard: game_put_shop(&board, dice_random(CardCount)); break;
        case Decision::BuyLottery: game_buy_lottery(&board); break;
        case Decision::None: return false;
        }
    }
    if (question == Decision::UseCard) phase_ = TurnPhase::AwaitRoll;
    else settle(board);
    return true;
}

StepResult TurnMachine::resolve(game& board) {
    StepResult result(true);
    switch (game_get_blocktype(&board)) {
    case tile::SPACE:
        if (game_can_buy_house(&board)) return ask(Decision::BuyHouse);
        if (game_can_upgrade_house(&board)) return ask(Decision::UpgradeHouse);
        if (game_put_space(&board) == Rented) game_pay_cash(&board);
        break;
    case tile::POINT_10: game_put_point(&board, 1); break;
    case tile::POINT_30: game_put_point(&board, 2); break;
    case tile::POINT_50: game_put_point(&board, 3); break;
    case tile::SHOP:
        if (game_is_coin(&board) && !game_is_card(&board)) return ask(Decision::BuyCard);
        break;
    case tile::LOTTERY:
        if (game_can_buy_lottery(&board)) return ask(Decision::BuyLottery);
        break;
    case tile::NEWS:
        result = {true, Notice::News, dice_random(15)};
        game_put_news(&board, result.value);
        break;
    case tile::HOSPITAL:
        result = {true, Notice::Hospital, dice_random(2)};
        game_put_hospital(&board);
        break;
    case tile::PARK:
        result = {true, Notice::Park, dice_random(4)};
        game_put_park(&board, result.value);
        break;
    case tile::BANK:
        game_put_bank(&board);
        result = {true, Notice::Bank};
        break;
    case tile::PRISON:
        result = {true, Notice::Prison, dice_random(3)};
        game_put_prison(&board);
        break;
    }
    settle(board);
    return result;
}
