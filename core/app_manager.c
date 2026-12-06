/*
 * NebulaOS Application Manager
 *
 * يشغل التطبيقات المدمجة ويوفر سجل تطبيقات قابل للاستعلام.
 */

#include "../include/app_manager.h"
#include "../include/vgacon.h"
#include "../include/string.h"
#include "../include/stdio.h"
#include "../include/ai_math_coprocessor.h"
#include "../include/ultra_fast_data_bridge.h"
#include "../include/quantum_sleep_mode.h"
#include "../include/anti_gravity_cooling.h"
#include "../include/teleportation_transfer.h"
#include "../include/time_dilation_mode.h"

static int app_run_stub(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    vgacon_print("Application is registered but has no runtime action.\n");
    return 0;
}

static int app_shutdown_stub(void)
{
    vgacon_print("Application shutdown not implemented.\n");
    return 0;
}

static nebula_app_t g_apps[] = {
    {
        .name = "ai-math",
        .description = "AI Math Coprocessor",
        .init = ai_math_coprocessor_init,
        .run = app_run_stub,
        .shutdown = app_shutdown_stub,
        .state = APP_STATE_INACTIVE
    },
    {
        .name = "data-bridge",
        .description = "Ultra-Fast Data Bridge",
        .init = ultra_fast_bridge_init,
        .run = app_run_stub,
        .shutdown = app_shutdown_stub,
        .state = APP_STATE_INACTIVE
    },
    {

        .name = "quantum-sleep",
        .description = "Quantum Sleep Mode",
        .init = quantum_sleep_init,
        .run = app_run_stub,
        .shutdown = app_shutdown_stub,
        .state = APP_STATE_INACTIVE
    },
    {
        .name = "anti-gravity",
        .description = "Anti-Gravity Cooling",
        .init = anti_gravity_cooling_init,
        .run = app_run_stub,
        .shutdown = app_shutdown_stub,
        .state = APP_STATE_INACTIVE
    },
    {
        .name = "teleport",
        .description = "Teleportation Transfer",
        .init = teleportation_transfer_init,
        .run = app_run_stub,
        .shutdown = app_shutdown_stub,
        .state = APP_STATE_INACTIVE
    },
    {
        .name = "time-dilation",
        .description = "Time Dilation Mode",
        .init = time_dilation_mode_init,
        .run = app_run_stub,
        .shutdown = app_shutdown_stub,
        .state = APP_STATE_INACTIVE
    },
    { NULL, NULL, NULL, NULL, NULL, APP_STATE_INACTIVE }
};

int app_manager_init(void)
{
    int i;

    vgacon_print("Initializing NebulaOS App Manager...\n");

    for (i = 0; g_apps[i].name != NULL; i++) {
        g_apps[i].state = APP_STATE_INACTIVE;
    }

    vgacon_print("NebulaOS App Manager ready.\n");
    return 0;
}

const nebula_app_t *app_find(const char *name)
{
    int i;
    for (i = 0; g_apps[i].name != NULL; i++) {
        if (strcmp(g_apps[i].name, name) == 0) {
            return &g_apps[i];
        }
    }
    return NULL;
}

int app_list(const nebula_app_t **apps, int max_apps)
{
    int i;
    int count = 0;

    for (i = 0; g_apps[i].name != NULL && count < max_apps; i++) {
        apps[count++] = &g_apps[i];
    }

    return count;
}

int app_launch(const char *name, int argc, char **argv)
{
    const nebula_app_t *app = app_find(name);
    int ret;

    if (!app) {
        vgacon_print("Application not found: ");
        vgacon_print(name);
        vgacon_print("\n");
        return -1;
    }

    if (app->state == APP_STATE_RUNNING) {
        vgacon_print("Application already running: ");
        vgacon_print(name);
        vgacon_print("\n");
        return 0;
    }

    if (app->init) {
        ret = app->init();
        if (ret != 0) {
            vgacon_print("Failed to initialize application: ");
            vgacon_print(name);
            vgacon_print("\n");
            return -1;
        }
        ((nebula_app_t *)app)->state = APP_STATE_INITIALIZED;
    }

    if (app->run) {
        ret = app->run(argc, argv);
        if (ret == 0) {
            ((nebula_app_t *)app)->state = APP_STATE_RUNNING;
        } else {
            ((nebula_app_t *)app)->state = APP_STATE_ERROR;
        }
        return ret;
    }

    ((nebula_app_t *)app)->state = APP_STATE_RUNNING;
    return 0;
}

int app_shutdown(const char *name)
{
    const nebula_app_t *app = app_find(name);
    int ret;

    if (!app) {
        vgacon_print("Application not found: ");
        vgacon_print(name);
        vgacon_print("\n");
        return -1;
    }

    if (app->shutdown) {
        ret = app->shutdown();
        if (ret == 0) {
            ((nebula_app_t *)app)->state = APP_STATE_INACTIVE;
        } else {
            ((nebula_app_t *)app)->state = APP_STATE_ERROR;
        }
        return ret;
    }

    return 0;
}

const char *app_state_to_string(app_state_t state)
{
    switch (state) {
    case APP_STATE_INACTIVE:    return "INACTIVE";
    case APP_STATE_INITIALIZED: return "INITIALIZED";
    case APP_STATE_RUNNING:     return "RUNNING";
    case APP_STATE_ERROR:       return "ERROR";
    default:                    return "UNKNOWN";
    }
}
