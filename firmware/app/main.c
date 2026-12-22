/* main.c -- Battery Guardian entry point (same for every MCU). */
#include "app.h"

int main(void)
{
    app_init();
    for (;;) app_poll();
}
