#include "Application.h"
#include "Console.h"
#include "support.h"

extern "C" void app_main(void) {
    // begin() blanks the panels before it starts the network (Application::do_begin).
    static Application application;
    application.begin();

    static Console console(&application);
    ESP_ERROR_CHECK(console.begin());

    // app_main returns: the app task and the console's task run the firmware from here.
}
