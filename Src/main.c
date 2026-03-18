/**
 * @file main.c
 * @brief Bootstrap - init app, start scheduler.
 */

#include "app/app.h"
#include <string.h>

static app_ctx_t app_ctx;

int main(void)
{
    app_init(&app_ctx);
    app_run(&app_ctx);

    for (;;) { }
}
