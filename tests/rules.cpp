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
    game *g = game_create();
    controller *c = controller_create();
    Round() {
        CHECK(g && c);
        controller_set_game(c, g);
    }
    ~Round() { controller_destroy(c); game_destroy(g); }
};

static int x(int n) { return 60 * (n <= 12 ? n : n <= 19 ? 12 : n <= 31 ? 31-n : 0); }
static int y(int n) { return 60 * (n <= 12 ? 0 : n <= 19 ? n-12 : n <= 31 ? 7 : 38-n); }
static void place(player *p, int n) {
    player_set_x(p, x(n));
    player_set_y(p, y(n));
}

// Replay the first roll without relying on a particular STL distribution algorithm.
static void land(Round &r, int target, unsigned seed) {
    dice_seed(seed);
    place(game_get_nowplayer(r.g), target - dice_random(6));
    dice_seed(seed);
    click_dice_event(r.c);
}

static void movement() {
    Round r;
    player *p = game_get_nowplayer(r.g);
    int seen = 0;
    for (int seed = 0; seed < 1000 && seen != 63; ++seed) {
        dice_seed(seed);
        int steps = dice_random(6);
        CHECK(steps >= 1 && steps <= 6);
        if (seen & (1 << (steps-1))) continue;
        seen |= 1 << (steps-1);
        for (int i = 0; i < 38; ++i) {
            place(p, i);
            dice_seed(seed);
            game_walk(r.g);
            int target = (i + steps) % 38;
            CHECK(player_get_x(p) == x(target) && player_get_y(p) == y(target));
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
    player_set_cash(tenant, cash);
    int before = endings, prompts = card_prompts;
    land(r, 8, 21);
    if (cash < 300) {
        CHECK(game_is_over(r.g) && game_get_nowplayer(r.g) == tenant);
        CHECK(player_get_cash(tenant) == cash - 300 && player_get_cash(owner) == 9800);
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
    CHECK(game_get_nowplayer(r.g) == a && !player_get_card(a));
    CHECK(card_prompts == prompts + 1);
    CHECK((prison ? player_get_prison(b) : player_get_hospital(b)) == 2);
}

static void houses() {
    Round r;
    player *a = game_get_player1(r.g), *b = game_get_player2(r.g);
    place(a, 1);
    game_buy_house(r.g);
    for (int i = 0; i < 8; ++i) game_upgrade_house(r.g);
    house *first = house_get_next(game_get_houses(r.g));
    CHECK(house_get_level(first) == 5 && player_get_cash(a) == 8300);
    game_turn_round(r.g);
    place(b, 3);
    game_buy_house(r.g);
    game_put_shop(r.g, RobCard);
    game_use_card(r.g);
    CHECK(player_get_count(a) == 0 && player_get_count(b) == 2);
    CHECK(house_get_player(first) == b);
    game_put_shop(r.g, UpgradeCard);
    game_use_card(r.g);
    CHECK(house_get_level(first) == 5 && house_get_level(house_get_next(first)) == 2);
}

static void shop_and_lottery() {
    int seen = 0;
    for (int seed = 0; seed < 256 && seen != 15; ++seed) {
        Round r;
        land(r, 17, seed);
        player *p = game_get_player1(r.g);
        CHECK(player_get_card(p) && player_get_coin(p) == 50);
        int id = card_get_number(player_get_card(p));
        CHECK(id >= 1 && id <= 4);
        seen |= 1 << (id-1);
    }
    CHECK(seen == 15);
    bool won = false, lost = false;
    for (int seed = 0; seed < 3000 && !(won && lost); ++seed) {
        Round r;
        land(r, 6, seed);
        int balance = player_get_cash(game_get_player1(r.g));
        CHECK(balance == 9800 || balance == 19800);
        won |= balance == 19800;
        lost |= balance == 9800;
    }
    CHECK(won && lost);
    Round r;
    player *p = game_get_player1(r.g);
    player_set_cash(p, 199);
    land(r, 6, 10);
    CHECK(player_get_cash(p) == 199);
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
        if (prison) player_set_prison(a, 1);
        else player_set_hospital(a, 1);
        const int before = card_prompts, skipped = skips;
        controller_start(r.c);
        CHECK(skips == skipped + 1 && card_prompts == before + 1);
        CHECK(player_get_card(a) && !player_get_card(b));
        CHECK(game_get_nowplayer(r.g) == b && game_session(r.g).turn_number() == 2);
        CHECK(!player_get_prison(a) && !player_get_hospital(a));
    }
    Round r;
    player_set_hospital(game_get_player1(r.g), 2);
    player_set_prison(game_get_player2(r.g), 2);
    const int skipped = skips;
    controller_start(r.c);
    CHECK(skips == skipped + 4 && game_session(r.g).turn_number() == 5);
    CHECK(turn_state(r.g).phase == TurnPhase::AwaitRoll);
}

static void unavailable_actions() {
    Round poor;
    player_set_cash(game_get_player1(poor.g), 499);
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
