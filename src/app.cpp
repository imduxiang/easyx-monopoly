#include <stdio.h>
#include <stdlib.h>
#include <conio.h>
#include <easyx.h>
#include <windows.h>

#include "game.h"
#include "controller.h"
#include "window.h"
#include "app.h"

struct app{
	struct game *game;
	struct controller *controller;
	struct window *window;
};

struct app *app_create(){
	struct app *app = (struct app *)malloc(sizeof(struct app));
	if(app == NULL) return NULL;
	
	app->game = game_create();
	app->window = window_create(1300,550);
	app->controller = controller_create();
	
	if (!app->game || !app->controller || !app->window) {
        app_destroy(app);
        return NULL;
    }
    controller_set_game(app->controller , app->game);
	controller_set_window(app->controller , app->window);
	
	window_set_controller(app->window , app->controller);
	window_set_game(app->window , app->game);
	
	return app;
}

void app_destroy(app *app){
	if(app == NULL) return ;
	
	game_destroy(app->game);
	controller_destroy(app->controller);
	window_destroy(app->window);
	
	free(app);
}

void app_run(app *app) {
    window_show(app->window);
    while (!game_is_over(app->game)) {
        ExMessage msg;
        if (!peekmessage(&msg, EX_MOUSE)) {
            if (_kbhit()) break;
            Sleep(10);
            continue;
        }
        if (msg.message == WM_LBUTTONDOWN &&
            window_isDiceButtonClicked(app->window, msg.x, msg.y)) {
            click_dice_event(app->controller);
            // Do not pass clicks queued during a notice to the next player.
            flushmessage(EX_MOUSE);
        }
    }
}
