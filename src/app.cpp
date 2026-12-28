#include <stdio.h>
#include <stdlib.h>
#include <conio.h>
#include <easyx.h>
#include <windows.h>

#include "game.h"
#include "session.h"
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

void app_run(app* app) {
    GameSession& session = game_session(app->game);
    window_show(app->window);
    controller_start(app->controller);
    puts("P: pause/resume in console. Esc: exit.");
    while (session.phase() != GamePhase::Finished) {
        if (_kbhit()) {
            const int key = _getch();
            if (key == 27) break;
            if (key == 'p' || key == 'P') {
                if (session.pause()) puts("Paused. Press P to resume.");
                else if (session.resume()) puts("Resumed.");
            }
        }
        ExMessage msg;
        if (!peekmessage(&msg, EX_MOUSE)) {
            Sleep(10);
            continue;
        }
        if (msg.message == WM_LBUTTONDOWN &&
            window_isDiceButtonClicked(app->window, msg.x, msg.y)) {
            click_dice_event(app->controller);
            // Discard clicks queued while showing a modal notice.
            flushmessage(EX_MOUSE);
        }
    }
}
