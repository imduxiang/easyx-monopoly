#include "app.h"

int main() {
    struct app *app = app_create();
    if (!app) return 1;
    app_run(app);
    app_destroy(app);
    return 0;
}
