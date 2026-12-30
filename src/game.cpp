#include "game_internal.h"
#include <algorithm>
#include <new>

GamePtr game_create() {
    return game_create(std::random_device{}());
}

GamePtr game_create(unsigned seed) {
    return GamePtr(new (std::nothrow) game(seed));
}

GamePtr game_clone(const game& source) {
    return GamePtr(new (std::nothrow) game(source.state));
}

void GameDeleter::operator()(game* board) const {
    delete board;
}

Dice& game_get_dice(game* board) { return board->state.die; }
const Properties& game_get_houses(const game* board) { return board->state.houses; }
player* game_get_player1(game* board) { return &board->state.first; }
player* game_get_player2(game* board) { return &board->state.second; }

player* game_get_player(game* board, PlayerId id) {
    return id == PlayerId::First ? game_get_player1(board) : game_get_player2(board);
}

player* game_get_nowplayer(game* board) {
    return game_get_player(board, board->state.active);
}

void game_turn_round(game* board) {
    PlayerId& active = board->state.active;
    active = active == PlayerId::First ? PlayerId::Second : PlayerId::First;
}

void game_walk(game* board) {
    player& p = *game_get_nowplayer(board);
    p.place((p.position() + board->state.die.roll()) % BoardSize);
}

int game_get_blocktype(game* board) {
    return map_land(game_get_nowplayer(board)->position());
}

void game_put_point(game* board, int state) {
    constexpr int rewards[] = {0, 10, 30, 50};
    if (state >= 1 && state <= 3) game_get_nowplayer(board)->points += rewards[state];
}

SpaceStatus game_put_space(game* board) {
    const player& p = *game_get_nowplayer(board);
    const house* h = board->state.houses.at(p.position());
    if (!h) return Vacant;
    return h->owner == p.id ? OwnHouse : OtherHouse;
}

bool game_can_buy_house(game* board) {
    const player& p = *game_get_nowplayer(board);
    return p.cash >= HousePrice && map_land(p.position()) == LandSpace &&
           !board->state.houses.at(p.position());
}

void game_buy_house(game* board) {
    player& p = *game_get_nowplayer(board);
    if (p.cash >= HousePrice && board->state.houses.buy(p.position(), p.id))
        p.cash -= HousePrice;
}

bool game_can_upgrade_house(game* board) {
    const player& p = *game_get_nowplayer(board);
    const house* h = board->state.houses.at(p.position());
    return h && h->owner == p.id && h->level < MaxHouseLevel && p.cash >= UpgradePrice;
}

void game_upgrade_house(game* board) {
    player& p = *game_get_nowplayer(board);
    if (p.cash >= UpgradePrice && board->state.houses.upgrade(p.position(), p.id))
        p.cash -= UpgradePrice;
}

void game_pay_cash(game* board) {
    player& tenant = *game_get_nowplayer(board);
    const house* h = board->state.houses.at(tenant.position());
    if (!h || h->owner == tenant.id) return;
    const int rent = h->level * 300;
    tenant.cash -= rent;
    game_get_player(board, h->owner)->cash += rent;
}

bool game_can_buy_lottery(game* board) {
    return game_get_nowplayer(board)->cash >= LotteryPrice;
}

void game_buy_lottery(game* board) {
    if (!game_can_buy_lottery(board)) return;
    const int prize = board->state.die.random(100) == 50 ? 10000 : 0;
    game_get_nowplayer(board)->cash += prize - LotteryPrice;
}

void game_put_news(game* board, int variant) {
    // Index matches the numbered news artwork. Events 1, 11 and 15 also affect points.
    constexpr int cash[] = {0, 0, -300, -300, -400, -500, -10000, -1000,
                            -1500, -2000, -3000, 0, 1000, 2000, 2000, 3999};
    if (variant < 1 || variant > 15) return;
    player& p = *game_get_nowplayer(board);
    p.cash += cash[variant];
    if (variant == 1) p.points = std::max(0, p.points - 40);
    if (variant == 11) p.points += 300;
    if (variant == 15) p.points += 100;
}

void game_put_park(game* board, int variant) {
    constexpr int cash[] = {0, -1, 1, -200, 200};
    if (variant >= 1 && variant <= 4) game_get_nowplayer(board)->cash += cash[variant];
}

void game_put_bank(game* board) { game_get_nowplayer(board)->cash += 1000; }
void game_put_prison(game* board) { game_get_nowplayer(board)->prison_days += 3; }
void game_put_hospital(game* board) { game_get_nowplayer(board)->hospital_days += 3; }
void game_reduce_prisonday(game* board) { --game_get_nowplayer(board)->prison_days; }
void game_reduce_hospitalday(game* board) { --game_get_nowplayer(board)->hospital_days; }
bool game_is_prison(game* board) { return game_get_nowplayer(board)->prison_days > 0; }
bool game_is_hospital(game* board) { return game_get_nowplayer(board)->hospital_days > 0; }
bool game_is_card(game* board) { return game_get_nowplayer(board)->card != NoCard; }
bool game_is_coin(game* board) { return game_get_nowplayer(board)->points >= CardPrice; }

bool game_is_over(game* board) {
    return board->state.first.cash < 0 || board->state.second.cash < 0;
}

void game_put_shop(game* board, int card) {
    if (card < 1 || card > CardCount || !game_is_coin(board) || game_is_card(board)) return;
    player& p = *game_get_nowplayer(board);
    p.card = static_cast<CardType>(card);
    p.points -= CardPrice;
}

void game_use_card(game* board) {
    GameState& state = board->state;
    player& p = *game_get_nowplayer(board);
    switch (p.card) {
    case NoCard: return;
    case ExchangeCard: {
        const int first = state.first.position();
        state.first.place(state.second.position());
        state.second.place(first);
        break;
    }
    case RobCard:
        state.houses.transfer_all(p.id);
        break;
    case AverageCard: {
        const int average = static_cast<int>((static_cast<long long>(state.first.cash) +
                                              state.second.cash) / 2);
        state.first.cash = state.second.cash = average;
        break;
    }
    case UpgradeCard:
        state.houses.upgrade_all(p.id);
        break;
    }
    p.card = NoCard;
}
