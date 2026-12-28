#include <stdio.h> 
#include <stdlib.h>

#include <new>
#include "game.h"
#include "session.h"

static void game_use_exchange_card(struct game *game);
static void game_use_rob_card(struct game *game);
static void game_use_average_card(struct game *game);
static void game_use_upgrade_card(struct game *game);

struct game{
	struct map *map;
	struct dice *dice;
	struct player *player1;
	struct player *player2;
	struct player *nowplayer;
	struct house *houses;
    GameSession session{*this};
};

GameSession& game_session(game* board) {
    return board->session;
}

struct game *game_create() {
    struct game *game = new (std::nothrow) struct game();
    if (!game) return NULL;

    game->map = map_create();
    game->dice = dice_create(1);
    game->player1 = player_create("Alice", 2, 10000, 100, 0, 0);
    game->player2 = player_create("Bob", 1, 10000, 100, 0, 0);
    game->houses = house_create();
    if (!game->map || !game->dice || !game->player1 || !game->player2 || !game->houses) {
        game_destroy(game);
        return NULL;
    }
    map_init(game->map);
    game->nowplayer = game->player1;
    return game;
}

void game_destroy(struct game *game) {
    if (!game) return;
    // nowplayer and each house owner borrow one of the two players.
    while (game->houses) {
        struct house *next = house_get_next(game->houses);
        house_destroy(game->houses);
        game->houses = next;
    }
    player_destroy(game->player1);
    player_destroy(game->player2);
    dice_destroy(game->dice);
    map_destroy(game->map);
    delete game;
}

struct map *game_get_map(struct game *game){
	return game->map;
}

struct dice *game_get_dice(struct game *game){
	return game->dice;
}

struct player *game_get_player1(struct game *game){
	return game->player1;
}

struct player *game_get_player2(struct game *game){
	return game->player2;
}

struct player *game_get_nowplayer(struct game *game){
	return game->nowplayer;
}

struct house *game_get_houses(struct game *game){
	return game->houses;
}


static house* current_house(game* board) {
    player* active = board->nowplayer;
    for (house* h = house_get_next(board->houses); h; h = house_get_next(h)) {
        if (house_get_x(h) == player_get_x(active) && house_get_y(h) == player_get_y(active))
            return h;
    }
    return nullptr;
}

void game_pay_cash(game* board) {
    house* h = current_house(board);
    if (!h || house_get_player(h) == board->nowplayer) return;
    player* owner = house_get_player(h);
    const int rent = house_get_level(h) * 300;
    player_set_cash(board->nowplayer, player_get_cash(board->nowplayer) - rent);
    player_set_cash(owner, player_get_cash(owner) + rent);
}

void game_walk(struct game *game){
	struct player *player = NULL;
	struct map *map = NULL;
	struct dice *dice = NULL;
	int point = -1;
	
	player = game_get_nowplayer(game);
	map = game_get_map(game);
	dice = game_get_dice(game);
	dice_roll(dice, 6);
	
	point = dice_get_point(dice);
	
	int map_row = map_get_row(map) - 1;
	int map_col = map_get_col(map) - 1;
	
	int player_row = player_get_y(player) / 60;
	int player_col = player_get_x(player) / 60;
	
		if(player_row == 0) {
				player_col += point;
				int d = map_col - player_col;
				
				if(d < 0){
					player_col = map_col;
					player_row -= d;	
				}
				player_set_x(player , player_col * 60);
				player_set_y(player , player_row * 60);
				return ;
			}
			
		if(player_col == map_col){
			player_row += point;
			int d = map_row - player_row;
			
			if(d < 0){
				player_row = map_row;
				player_col += d;
			}
			player_set_x(player , player_col * 60);
			player_set_y(player , player_row * 60);
			return ;
		} 

		if(player_row == map_row){
			player_col -= point;
			int d = 0 - player_col;
			
			if(d > 0){
				player_col = 0;
				player_row -= d; 
			}
			
			player_set_x(player , player_col * 60);
			player_set_y(player , player_row * 60);
			return ;
		} 
		
		if(player_col == 0){
			player_row -= point;
			int d = 0 - player_row;
			if(d > 0){
				player_row = 0;
				player_col += d;
			}
			player_set_x(player , player_col * 60);
			player_set_y(player , player_row * 60);
			return ;
		}
		
		return ; 
}

int game_get_blocktype(struct game *game){
	struct player *player = game->nowplayer;
	struct map *map = game->map;
	
	return map_get_landtype(map , player_get_x(player) , player_get_y(player));
}

void game_turn_round(struct game *game){
	struct player *player = NULL;
	player = game->nowplayer;
	
	player == game->player1 ? game->nowplayer = game->player2 : game->nowplayer = game->player1;
}

void game_put_point(struct game *game,int state){
	struct  player *player = NULL;
	player = game->nowplayer;
	
	switch(state){
		case 1: 
			player_set_coin(player , player_get_coin(player) + 10);
			break;
		case 2:
			player_set_coin(player , player_get_coin(player) + 30);
			break;
		case 3:
			player_set_coin(player , player_get_coin(player) + 50);
			break;
	}
	return ;
}

PropertyStatus game_put_space(game* board) {
    house* h = current_house(board);
    if (!h) return Vacant;
    return house_get_player(h) == board->nowplayer ? Owned : Rented;
}

static constexpr int HouseCost = 500;
static constexpr int UpgradeCost = 300;
static constexpr int TicketCost = 200;

bool game_can_buy_house(game* board) {
    return player_get_cash(board->nowplayer) >= HouseCost &&
           game_get_blocktype(board) == tile::SPACE && !current_house(board);
}

bool game_can_upgrade_house(game* board) {
    house* h = current_house(board);
    return h && house_get_player(h) == board->nowplayer &&
           house_get_level(h) < MaxHouseLevel && player_get_cash(board->nowplayer) >= UpgradeCost;
}

bool game_can_buy_lottery(game* board) {
    return player_get_cash(board->nowplayer) >= TicketCost;
}

void game_buy_house(game* board) {
    if (!game_can_buy_house(board)) return;
    player* p = board->nowplayer;
    house* h = house_create(p, HouseCost, 1, player_get_x(p), player_get_y(p));
    if (!h) return;
    house_add(board->houses, h);
    player_set_cash(p, player_get_cash(p) - HouseCost);
    player_set_count(p, player_get_count(p) + 1);
}

void game_upgrade_house(game* board) {
    if (!game_can_upgrade_house(board)) return;
    house* h = current_house(board);
    house_set_level(h, house_get_level(h) + 1);
    player_set_cash(board->nowplayer, player_get_cash(board->nowplayer) - UpgradeCost);
}

void game_buy_lottery(struct game *game) {
    struct player *player = game->nowplayer;
    const int cash = player_get_cash(player);
    if (!game_can_buy_lottery(game)) return;
    const int prize = dice_random(100) == 50 ? 10000 : 0;
    player_set_cash(player, cash - TicketCost + prize);
}

void game_put_news(struct game *game,int newsRandom){
	struct player *player = NULL;
	player = game->nowplayer;
	
	switch(newsRandom){
		case 1:{
			int coin = player_get_coin(player);
			if(coin >= 40)
			player_set_coin(player , player_get_coin(player) - 40);
			else player_set_coin(player , 0);
			break;
		}
		
		case 2:
		player_set_cash(player , player_get_cash(player) - 300);
		break;
			
		case 3:
		player_set_cash(player , player_get_cash(player) - 300);
		break;	
			
		case 4:
		player_set_cash(player , player_get_cash(player) - 400);
		break;
			
		case 5:
		player_set_cash(player , player_get_cash(player) - 500);
		break;
			
		case 6:
		player_set_cash(player , player_get_cash(player) - 10000);
		break;
			
		case 7:
		player_set_cash(player , player_get_cash(player) - 1000);
		break;
			
		case 8:
		player_set_cash(player , player_get_cash(player) - 1500);
		break;
			
		case 9:
		player_set_cash(player , player_get_cash(player) - 2000);
		break;
			
		case 10:
		player_set_cash(player , player_get_cash(player) - 3000);
		break;	
			
		case 11: 
		player_set_coin(player , player_get_coin(player) + 300);
		break;
			
		case 12:
		player_set_cash(player , player_get_cash(player) + 1000);
		break;
			
		case 13:
		player_set_cash(player , player_get_cash(player) + 2000);
		break;
			
		case 14:
		player_set_cash(player , player_get_cash(player) + 2000);
		break;
			
		case 15:
		player_set_cash(player , player_get_cash(player) + 3999);
		player_set_coin(player , player_get_coin(player) + 100);
		break;
	}
}

void game_put_park(struct game *game,int parkRandom){
	struct player *player = NULL;
	player = game->nowplayer;
	
	switch(parkRandom){
		case 1: 
		player_set_cash(player , player_get_cash(player) - 1);
		break;
		
		case 2:
		player_set_cash(player , player_get_cash(player) + 1);
		break;
		
		case 3:
		player_set_cash(player , player_get_cash(player) - 200);
		break;
		
		case 4:
		player_set_cash(player , player_get_cash(player) + 200);
		break;
	}
	return ;
}

void game_put_bank(struct game *game){
	struct player *player = NULL;
	player = game->nowplayer;
	
	player_set_cash(player , player_get_cash(player) + 1000);
	return ;
}

void game_put_prison(struct game *game){
	struct player *player = NULL;
	player = game->nowplayer;
	
	player_set_prison(player , player_get_prison(player) + 3);
	return ; 
}

void game_put_hospital(struct game *game){
	struct player *player = NULL;
	player = game->nowplayer;
	
	player_set_hospital(player , player_get_hospital(player) + 3);
	return ; 
} 

void game_reduce_prisonday(struct game *game){
	struct player *player = NULL;
	player = game->nowplayer;
	
	player_set_prison(player , player_get_prison(player) - 1);
	return ;
}

void game_reduce_hospitalday(struct game *game){
	struct player *player = NULL;
	player = game->nowplayer;
	
	player_set_hospital(player , player_get_hospital(player) - 1);
}

bool game_is_prison(struct game *game){
	struct player *player = NULL;
	player = game->nowplayer;
	
	return player_get_prison(player) > 0;
}

bool game_is_hospital(struct game *game){
	struct player *player = NULL;
	player = game->nowplayer;
	
	return player_get_hospital(player) > 0;
}

bool game_is_over(struct game *game) {
    return player_get_cash(game->player1) < 0 || player_get_cash(game->player2) < 0;
}

bool game_is_card(struct game *game){
	struct player *player = NULL;
	player = game->nowplayer;
	
	return player_get_card(player) != NULL;
}

bool game_is_coin(struct game *game){
	struct player *player = NULL;
	player = game->nowplayer;
	
	return player_get_coin(player) >= 50;
}

void game_use_card(struct game *game){
	struct player *player = NULL;
	struct card *card = NULL;
	player = game->nowplayer;
	card = player_get_card(player);
	
	if (!card) return;
	int number = card_get_number(card);
	
	switch(number){
		case ExchangeCard: game_use_exchange_card(game); break;
		case RobCard: game_use_rob_card(game); break;
		case AverageCard: game_use_average_card(game); break;
		case UpgradeCard: game_use_upgrade_card(game); break;
	}
	
	player_set_card(player, NULL);
	card_destroy(card);
	
	return ;
}

static void game_use_exchange_card(struct game *game){
	struct player *player1 = game->player1;
	struct player *player2 = game->player2;
	
	int x1 = player_get_x(player1),y1 = player_get_y(player1);
	int x2 = player_get_x(player2),y2 = player_get_y(player2);
	
	player_set_x(player1 , x2), player_set_y(player1 , y2);
	player_set_x(player2 , x1), player_set_y(player2 , y1);
	return ;
}

static void game_use_rob_card(struct game *game) {
    struct player *owner = game->nowplayer;
    struct player *other = owner == game->player1 ? game->player2 : game->player1;
    int total = 0;
    for (struct house *p = house_get_next(game->houses); p; p = house_get_next(p)) {
        house_set_player(p, owner);
        ++total;
    }
    player_set_count(owner, total);
    player_set_count(other, 0);
}

static void game_use_average_card(struct game *game){
	struct player *player1 = game->player1;
	struct player *player2 = game->player2;
	
	int sum = player_get_cash(player1) + player_get_cash(player2);
	player_set_cash(player1 , sum / 2); 
	player_set_cash(player2 , sum / 2);
	return ;
}

static void game_use_upgrade_card(struct game *game){
	struct player *player = game->nowplayer;
	struct house *houses = game->houses;
	
	struct house *p = house_get_next(houses);
	
	while(p != NULL){
		if(house_get_player(p) == player){
			int level = house_get_level(p);
			if(level < MaxHouseLevel){
				house_set_level(p , level + 1);
			}
		}
		p = house_get_next(p);
	}
	return ;
}

void game_put_shop(struct game *game, int cardRandom) {
    static const char *names[] = {
        "Exchange Card", "Rob Card", "Average Card", "Upgrade Card"
    };
    if (cardRandom < 1 || cardRandom > CardCount || !game_is_coin(game) || game_is_card(game)) return;
    struct card *card = card_create(names[cardRandom - 1], cardRandom);
    if (!card) return;
    struct player *player = game->nowplayer;
    player_set_card(player, card);
    player_set_coin(player, player_get_coin(player) - 50);
}
