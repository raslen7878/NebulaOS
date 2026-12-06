/*
 * NebulaOS Shell Interface
 */

#ifndef NEBULA_SHELL_H
#define NEBULA_SHELL_H

#include <types.h>

#define SHELL_MAX_CMD_LEN    256
#define SHELL_MAX_ARGS       16
#define SHELL_HISTORY_SIZE   50

typedef struct {
    char cmd[SHELL_MAX_CMD_LEN];
    char *args[SHELL_MAX_ARGS];
    char arg_storage[SHELL_MAX_ARGS][SHELL_MAX_CMD_LEN];
    int argc;
} shell_cmd_t;

typedef struct {
    const char *name;
    const char *desc;
    int (*func)(int argc, char **argv);
} shell_builtin_t;

/* Shell functions */
int shell_init(void);
void shell_run(void);
void shell_prompt(void);
int shell_parse(const char *input, shell_cmd_t *cmd);
int shell_execute(shell_cmd_t *cmd);

/* Built-in commands */
int cmd_help(int argc, char **argv);
int cmd_clear(int argc, char **argv);
int cmd_ls(int argc, char **argv);
int cmd_cd(int argc, char **argv);
int cmd_pwd(int argc, char **argv);
int cmd_cat(int argc, char **argv);
int cmd_mkdir(int argc, char **argv);
int cmd_rm(int argc, char **argv);
int cmd_cp(int argc, char **argv);
int cmd_mv(int argc, char **argv);
int cmd_touch(int argc, char **argv);
int cmd_writefile(int argc, char **argv);
int cmd_ps(int argc, char **argv);
int cmd_kill(int argc, char **argv);
int cmd_reboot(int argc, char **argv);
int cmd_halt(int argc, char **argv);
int cmd_meminfo(int argc, char **argv);
int cmd_date(int argc, char **argv);
int cmd_whoami(int argc, char **argv);
int cmd_login(int argc, char **argv);
int cmd_logout(int argc, char **argv);
int cmd_su(int argc, char **argv);
int cmd_passwd(int argc, char **argv);
int cmd_chmod(int argc, char **argv);
int cmd_chown(int argc, char **argv);
int cmd_useradd(int argc, char **argv);
int cmd_groupadd(int argc, char **argv);
int cmd_id(int argc, char **argv);
int cmd_chgrp(int argc, char **argv);
int cmd_groups(int argc, char **argv);
int cmd_usermod(int argc, char **argv);
int cmd_nebula(int argc, char **argv);
int cmd_ai(int argc, char **argv);
int cmd_security(int argc, char **argv);
int cmd_apps(int argc, char **argv);

#endif /* NEBULA_SHELL_H */
