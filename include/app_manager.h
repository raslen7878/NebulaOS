/*
 * NebulaOS Application Manager Header
 *
 * يدير تطبيقات NebulaOS الداخلية ويوفر واجهة لبدء وعرض حالة التطبيقات.
 */

#ifndef NEBULA_APP_MANAGER_H
#define NEBULA_APP_MANAGER_H

#include <types.h>

typedef enum {
    APP_STATE_INACTIVE = 0,
    APP_STATE_INITIALIZED = 1,
    APP_STATE_RUNNING = 2,
    APP_STATE_ERROR = 3
} app_state_t;

typedef struct {
    const char *name;
    const char *description;
    int (*init)(void);
    int (*run)(int argc, char **argv);
    int (*shutdown)(void);
    app_state_t state;
} nebula_app_t;

int app_manager_init(void);
const nebula_app_t *app_find(const char *name);
int app_list(const nebula_app_t **apps, int max_apps);
int app_launch(const char *name, int argc, char **argv);
int app_shutdown(const char *name);
const char *app_state_to_string(app_state_t state);

#endif /* NEBULA_APP_MANAGER_H */
