#include "game.h"
#include "session.h"
#include <cstdio>
#include <cstdlib>

#define CHECK(expr) do { if (!(expr)) { \
    std::fprintf(stderr, "Line %d failed: %s\n", __LINE__, #expr); \
    std::abort(); } } while (false)

static void boundaries() {
    auto board = game_create(7);
    player* p = game_get_nowplayer(board.get());
    const auto& homes = game_get_houses(board.get());
    CHECK(!p->place(-1) && !p->place(BoardSize) && p->position() == 0);
    CHECK(!homes.at(-1) && !homes.at(BoardSize));
    game_buy_house(board.get()); // bank
    CHECK(homes.count(p->id) == 0 && p->cash == 10000);
    CHECK(p->place(1));
    game_buy_house(board.get());
    game_buy_house(board.get());
    CHECK(homes.count(p->id) == 1 && p->cash == 10000 - HousePrice);
    game_put_shop(board.get(), CardCount + 1);
    CHECK(p->card == NoCard && p->points == 100);
    game_put_shop(board.get(), UpgradeCard);
    game_put_shop(board.get(), RobCard);
    CHECK(p->card == UpgradeCard && p->points == 100 - CardPrice);
}

static void independent_ownership() {
    auto original = game_create(11);
    CHECK(game_get_player1(original.get())->place(1));
    game_buy_house(original.get());
    game_turn_round(original.get());
    game_put_shop(original.get(), RobCard);
    CHECK(game_session(original.get()).start());
    CHECK(turn_state(original.get()).phase == TurnPhase::UseCard);

    auto copy = game_clone(*original);
    player* actor = game_get_nowplayer(copy.get());
    const auto revision = turn_state(copy.get()).revision;
    CHECK(actor != game_get_nowplayer(original.get()) && actor->id == PlayerId::Second);
    CHECK(!turn_submit(copy.get(), game_get_nowplayer(original.get()), revision, TurnAction::Accept));
    CHECK(turn_submit(copy.get(), actor, revision, TurnAction::Accept));
    CHECK(actor->card == NoCard && game_get_nowplayer(original.get())->card == RobCard);
    CHECK(game_get_houses(copy.get()).count(PlayerId::Second) == 1);
    CHECK(game_get_houses(original.get()).count(PlayerId::First) == 1);

    original.reset();
    game_turn_round(copy.get());
    game_pay_cash(copy.get());
    CHECK(actor->cash == 10300 && game_get_nowplayer(copy.get())->cash == 9200);
    CHECK(game_session(copy.get()).pause() && game_session(copy.get()).resume());
}

static void pending_decision() {
    auto original = game_create(42);
    player* p = game_get_nowplayer(original.get());
    Dice preview(42);
    CHECK(p->place(8 - preview.roll()));
    CHECK(turn_submit(original.get(), p, 0, TurnAction::Roll));
    CHECK(turn_advance(original.get(), turn_state(original.get()).revision));
    CHECK(game_session(original.get()).pause());

    auto copy = game_clone(*original);
    CHECK(game_session(copy.get()).phase() == GamePhase::Paused);
    CHECK(turn_state(copy.get()).phase == TurnPhase::BuyHouse);
    const auto paused = turn_state(original.get()).revision;
    CHECK(turn_state(copy.get()).revision == paused);
    CHECK(game_session(copy.get()).resume());
    player* buyer = game_get_nowplayer(copy.get());
    CHECK(!turn_submit(copy.get(), buyer, paused, TurnAction::Accept));
    CHECK(turn_submit(copy.get(), buyer, paused + 1, TurnAction::Accept));
    CHECK(buyer->cash == 9500 && p->cash == 10000);
    CHECK(game_session(original.get()).phase() == GamePhase::Paused);
    CHECK(turn_state(original.get()).revision == paused);
    CHECK(game_get_houses(copy.get()).at(8) && !game_get_houses(original.get()).at(8));
}

static void independent_random_streams() {
    auto first = game_create(123);
    auto second = game_create(123);
    auto noise = game_create(55);
    for (int i = 0; i < 100; ++i) {
        if (i == 37) second = game_clone(*first);
        game_walk(first.get());
        game_walk(noise.get());
        game_buy_lottery(noise.get());
        game_walk(second.get());
        CHECK(game_get_dice(first.get()).point() == game_get_dice(second.get()).point());
        CHECK(game_get_nowplayer(first.get())->position() == game_get_nowplayer(second.get())->position());
        CHECK(game_get_dice(first.get()).random(15) == game_get_dice(second.get()).random(15));
    }
}

int main() {
    boundaries();
    independent_ownership();
    pending_decision();
    independent_random_streams();
    std::puts("Passed board boundaries, property ownership, paused copies and random streams.");
}
