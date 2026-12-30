#include "app.h"
#include "controller.h"
#include "game.h"
#include "session.h"
#include "window.h"
#include <easyx.h>
#include <new>

struct app {
    game* board = nullptr;
    controller* controls = nullptr;
    window* view = nullptr;
};

static bool new_game(app* a) {
    game* board = game_create();
    if (!board) return false;
    controller_set_game(a->controls, board);
    window_set_game(a->view, board);
    game_destroy(a->board);
    a->board = board;
    return true;
}

app* app_create() {
    app* a = new (std::nothrow) app;
    if (!a) return nullptr;
    a->controls = controller_create();
    a->view = window_create(1080, 520);
    if (!a->controls || !a->view || !new_game(a)) {
        app_destroy(a);
        return nullptr;
    }
    controller_set_window(a->controls, a->view);
    window_set_controller(a->view, a->controls);
    return a;
}

void app_destroy(app* a) {
    if (!a) return;
    game_destroy(a->board);
    controller_destroy(a->controls);
    window_destroy(a->view);
    delete a;
}

void app_run(app* a) {
    window_show(a->view);
    controller_start(a->controls);
    for (;;) {
        const ExMessage msg = getmessage(EX_MOUSE | EX_KEY);
        const bool key = msg.message == WM_KEYDOWN && !msg.prevdown;
        if (key && msg.vkcode == VK_ESCAPE) return;

        const GamePhase phase = game_session(a->board).phase();
        if (phase == GamePhase::Finished) {
            if (key && msg.vkcode == VK_RETURN && new_game(a))
                controller_start(a->controls);
            continue;
        }
        if (key && msg.vkcode == 'P') {
            GameSession& session = game_session(a->board);
            if (phase == GamePhase::Paused) session.resume();
            else session.pause();
            window_fresh(a->view);
            continue;
        }
        if (phase != GamePhase::Playing) continue;
        if ((key && msg.vkcode == VK_SPACE) ||
            (msg.message == WM_LBUTTONDOWN && window_isDiceButtonClicked(a->view, msg.x, msg.y))) {
            click_dice_event(a->controls);
            // Don't replay input queued while a notice or a dialog was visible.
            flushmessage(EX_MOUSE | EX_KEY);
        }
    }
}
