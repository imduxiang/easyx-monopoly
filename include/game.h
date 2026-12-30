#ifndef MONOPOLY_GAME_H
#define MONOPOLY_GAME_H

#include "model/dice.h"
#include "model/house.h"
#include "model/map.h"
#include "model/player.h"

#include <memory>

struct game;
struct GameDeleter {
    void operator()(game* board) const;
};
using GamePtr = std::unique_ptr<game, GameDeleter>;

GamePtr game_create();
GamePtr game_create(unsigned seed);
// Copy one match in memory, including pending decisions and the random sequence.
GamePtr game_clone(const game& source);

// These views are borrowed from the match and expire with it.
Dice& game_get_dice(game* board);
player* game_get_player(game* board, PlayerId id);
player* game_get_player1(game* board);
player* game_get_player2(game* board);
player* game_get_nowplayer(game* board);
const Properties& game_get_houses(const game* board);

constexpr int HousePrice = 500;
constexpr int UpgradePrice = 300;
constexpr int LotteryPrice = 200;
constexpr int CardPrice = 50;

enum SpaceStatus { OwnHouse = 1, OtherHouse, Vacant };
bool game_can_buy_house(game* board);
bool game_can_buy_lottery(game* board);
bool game_can_upgrade_house(game* board);
void game_walk(game* board);
void game_turn_round(game* board);
void game_pay_cash(game* board);
void game_buy_house(game* board);
void game_upgrade_house(game* board);
void game_buy_lottery(game* board);
void game_use_card(game* board);
void game_reduce_prisonday(game* board);
void game_reduce_hospitalday(game* board);

bool game_is_prison(game* board);
bool game_is_hospital(game* board);
bool game_is_over(game* board);
bool game_is_card(game* board);
bool game_is_coin(game* board);

int game_get_blocktype(game* board);

SpaceStatus game_put_space(game* board);
void game_put_point(game* board, int state);
void game_put_news(game* board, int newsRandom);
void game_put_park(game* board, int parkRandom);
void game_put_bank(game* board);
void game_put_prison(game* board);
void game_put_hospital(game* board);
void game_put_shop(game* board, int cardRandom);
#endif
