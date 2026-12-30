#include "controller.h"
#include "game.h"
#include "session.h"
#include "window.h"
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr, "Line %d failed: %s\n", __LINE__, #condition); \
    std::abort(); } } while (false)

// Headless UI for controller tests.
static int buys = 0, upgrades = 0, skips = 0;
static int endings = 0, card_prompts = 0;
void window_show_over(window*) { ++endings; }
void window_fresh(window*) {}
void window_show_news(window*, int) {}
void window_show_park(window*, int) {}
void window_show_hospital(window*, int) {}
void window_show_prison(window*, int) {}
void window_show_prisonday(window*, int days) { CHECK(days > 0); ++skips; }
void window_show_hospitalday(window*, int days) { CHECK(days > 0); ++skips; }
void window_show_bank(window*) {}
bool window_show_isUpgradeHouseMessage(window*) { ++upgrades; return true; }
bool window_show_isBuyHouseMessage(window*) { ++buys; return true; }
bool window_show_isBuyLotteryMessage(window*) { return true; }
bool window_show_isBuyCardMessage(window*) { return true; }
bool window_show_isUseCardMessage(window*) { ++card_prompts; return true; }

struct Round {
    GamePtr storage = game_create();
    game* g = storage.get();
    controller *c = controller_create();
    Round() {
        CHECK(g && c);
        controller_set_game(c, g);
    }
    ~Round() { controller_destroy(c); }
};

static int x(int n) { return (n <= 12 ? n : n <= 19 ? 12 : n <= 31 ? 31-n : 0); }
static int y(int n) { return (n <= 12 ? 0 : n <= 19 ? n-12 : n <= 31 ? 7 : 38-n); }
static void place(player *p, int n) {
    CHECK(p->place(n));
}

// Replay the first roll without relying on a particular STL distribution algorithm.
static void land(Round &r, int target, unsigned seed) {
    game_get_dice(r.g).seed(seed);
    place(game_get_nowplayer(r.g), target - game_get_dice(r.g).random(6));
    game_get_dice(r.g).seed(seed);
    click_dice_event(r.c);
}

static void movement() {
    Round r;
    player *p = game_get_nowplayer(r.g);
    int seen = 0;
    for (int seed = 0; seed < 1000 && seen != 63; ++seed) {
        game_get_dice(r.g).seed(seed);
        int steps = game_get_dice(r.g).random(6);
        CHECK(steps >= 1 && steps <= 6);
        if (seen & (1 << (steps-1))) continue;
        seen |= 1 << (steps-1);
        for (int i = 0; i < 38; ++i) {
            place(p, i);
            game_get_dice(r.g).seed(seed);
            game_walk(r.g);
            int target = (i + steps) % 38;
            CHECK(p->position() == target);
            const Cell cell = map_cell(p->position());
            CHECK(cell.column == x(target) && cell.row == y(target));
            CHECK(game_get_blocktype(r.g) != 0);
        }
    }
    CHECK(seen == 63);
}

static void rent(int cash) {
    Round r;
    player *owner = game_get_player1(r.g), *tenant = game_get_player2(r.g);
    place(owner, 8);
    game_buy_house(r.g);
    game_put_shop(r.g, AverageCard);
    game_turn_round(r.g);
    tenant->cash = cash;
    int before = endings, prompts = card_prompts;
    land(r, 8, 21);
    if (cash < 300) {
        CHECK(game_is_over(r.g) && game_get_nowplayer(r.g) == tenant);
        CHECK(tenant->cash == cash - 300 && owner->cash == 9800);
        CHECK(endings == before + 1 && card_prompts == prompts);
        click_dice_event(r.c);
        CHECK(endings == before + 1);
    } else {
        CHECK(!game_is_over(r.g) && endings == before && card_prompts == prompts + 1);
    }
}

static void skipped_turn(bool prison) {
    Round r;
    player *a = game_get_player1(r.g), *b = game_get_player2(r.g);
    game_put_shop(r.g, AverageCard);
    game_turn_round(r.g);
    if (prison) game_put_prison(r.g);
    else game_put_hospital(r.g);
    const int prompts = card_prompts;
    click_dice_event(r.c);
    CHECK(game_get_nowplayer(r.g) == a && !a->card);
    CHECK(card_prompts == prompts + 1);
    CHECK((prison ? b->prison_days : b->hospital_days) == 2);
}

static void houses() {
    Round r;
    player *a = game_get_player1(r.g), *b = game_get_player2(r.g);
    place(a, 1);
    game_buy_house(r.g);
    for (int i = 0; i < 8; ++i) game_upgrade_house(r.g);
    const Properties& homes = game_get_houses(r.g);
    const house* first = homes.at(1);
    CHECK(first);
    CHECK(first->level == 5 && a->cash == 8300);
    game_turn_round(r.g);
    place(b, 3);
    game_buy_house(r.g);
    game_put_shop(r.g, RobCard);
    game_use_card(r.g);
    CHECK(homes.count(a->id) == 0 && homes.count(b->id) == 2);
    CHECK(first->owner == b->id);
    game_put_shop(r.g, UpgradeCard);
    game_use_card(r.g);
    CHECK(first->level == 5 && homes.at(3) && homes.at(3)->level == 2);
}

static void shop_and_lottery() {
    int seen = 0;
    for (int seed = 0; seed < 256 && seen != 15; ++seed) {
        Round r;
        land(r, 17, seed);
        player *p = game_get_player1(r.g);
        CHECK(p->card && p->points == 50);
        int id = p->card;
        CHECK(id >= 1 && id <= 4);
        seen |= 1 << (id-1);
    }
    CHECK(seen == 15);
    bool won = false, lost = false;
    for (int seed = 0; seed < 3000 && !(won && lost); ++seed) {
        Round r;
        land(r, 6, seed);
        int balance = game_get_player1(r.g)->cash;
        CHECK(balance == 9800 || balance == 19800);
        won |= balance == 19800;
        lost |= balance == 9800;
    }
    CHECK(won && lost);
    Round r;
    player *p = game_get_player1(r.g);
    p->cash = 199;
    land(r, 6, 10);
    CHECK(p->cash == 199);
}

static void skipped_turns() {
    for (bool prison : {false, true}) {
        Round r;
        player* a = game_get_player1(r.g);
        player* b = game_get_player2(r.g);
        game_put_shop(r.g, UpgradeCard);
        game_turn_round(r.g);
        game_put_shop(r.g, UpgradeCard);
        game_turn_round(r.g);
        if (prison) a->prison_days = 1;
        else a->hospital_days = 1;
        const int before = card_prompts, skipped = skips;
        controller_start(r.c);
        CHECK(skips == skipped + 1 && card_prompts == before + 1);
        CHECK(a->card && !b->card);
        CHECK(game_get_nowplayer(r.g) == b && game_session(r.g).turn_number() == 2);
        CHECK(!a->prison_days && !a->hospital_days);
    }
    Round r;
    game_get_player1(r.g)->hospital_days = 2;
    game_get_player2(r.g)->prison_days = 2;
    const int skipped = skips;
    controller_start(r.c);
    CHECK(skips == skipped + 4 && game_session(r.g).turn_number() == 5);
    CHECK(turn_state(r.g).phase == TurnPhase::AwaitRoll);
}

static void unavailable_actions() {
    Round poor;
    game_get_player1(poor.g)->cash = 499;
    const int before = buys;
    land(poor, 8, 21);
    CHECK(buys == before);
    Round full;
    place(game_get_player1(full.g), 8);
    game_buy_house(full.g);
    for (int i = 1; i < MaxHouseLevel; ++i) game_upgrade_house(full.g);
    const int old = upgrades;
    land(full, 8, 21);
    CHECK(upgrades == old);
}

int main() {
    skipped_turns();
    unavailable_actions();
    movement();
    rent(100);
    rent(300);
    skipped_turn(true);
    skipped_turn(false);
    houses();
    shop_and_lottery();
    std::puts("Passed 228 moves, bankruptcy, turn order, houses, cards and lottery");
}
