/* NebulaOS interactive shell: serial and keyboard console. */

#include "../include/shell.h"
#include "../include/vgacon.h"
#include "../include/keyboard.h"
#include "../include/serial.h"
#include "../include/string.h"
#include "../include/fs.h"
#include "../include/user.h"
#include "../include/stdio.h"
#include "../include/network.h"
#include "../include/disk_fs.h"
#include "../include/pit.h"
#include "../include/sched/scheduler_test.h"

static char g_current_dir[256] = "/";

/* output capture, implemented in drivers/vgacon.c */
extern void vgacon_capture_begin(char *buf, int size);
extern int vgacon_capture_end(void);

static int shell_read_char(char *ch)
{
    if (kbd_getchar_nonblock(ch)) {
        return 1;
    }
    return serial_getchar_nonblock(ch);
}

static void shell_append(char *destination, int destination_size, const char *source)
{
    int destination_length = strlen(destination);
    int source_index = 0;

    while (source[source_index] && destination_length < destination_size - 1) {
        destination[destination_length++] = source[source_index++];
    }
    destination[destination_length] = '\0';
}

static void shell_path(const char *input, char *output, int output_size)
{
    int length;

    if (!input || !output || output_size <= 0) {
        return;
    }

    if (input[0] == '/') {
        strncpy(output, input, output_size - 1);
        output[output_size - 1] = '\0';
        return;
    }

    strncpy(output, g_current_dir, output_size - 1);
    output[output_size - 1] = '\0';
    length = strlen(output);
    if (length > 1 && output[length - 1] != '/') {
        output[length++] = '/';
        output[length] = '\0';
    }
    strncpy(output + length, input, output_size - length - 1);
    output[output_size - 1] = '\0';
}

static int shell_copy_file(const char *source, const char *destination)
{
    char buffer[1024];
    int fd = fs_open(source);
    int length;

    if (fd < 0) {
        return -1;
    }
    length = fs_read(fd, buffer, sizeof(buffer) - 1);
    if (length < 0) {
        return -1;
    }
    buffer[length] = '\0';
    return fs_write(destination, buffer);
}

static int shell_remove_tree(const char *path)
{
    fs_stat_t stat;
    fs_dirent_t entries[FS_DIRENT_MAX];
    int count;
    int index;

    if (fs_stat(path, &stat) < 0) {
        return -1;
    }
    if (!(stat.st_mode & S_IFDIR)) {
        return fs_delete(path);
    }

    count = fs_readdir(path, entries, FS_DIRENT_MAX);
    if (count < 0) {
        return -1;
    }
    for (index = 0; index < count; index++) {
        char child[256];
        if (strcmp(entries[index].name, ".") == 0 || strcmp(entries[index].name, "..") == 0) {
            continue;
        }
        if (strcmp(path, "/") == 0) {
            snprintf(child, sizeof(child), "/%s", entries[index].name);
        } else {
            snprintf(child, sizeof(child), "%s/%s", path, entries[index].name);
        }
        if (shell_remove_tree(child) < 0) {
            return -1;
        }
    }
    return fs_delete(path);
}

void shell_prompt(void)
{
    session_t session;
    user_t user;

    vgacon_print("nebula");
    if (session_get_current(&session) == 0 && user_get_info(session.uid, &user) == 0) {
        vgacon_print("(");
        vgacon_print(user.username);
        vgacon_print(")");
    }
    vgacon_print(":");
    vgacon_print(g_current_dir);
    vgacon_print("$ ");
}

int shell_init(void)
{
    session_t session;

    if (session_get_current(&session) == 0) {
        strncpy(g_current_dir, session.current_dir, sizeof(g_current_dir) - 1);
        g_current_dir[sizeof(g_current_dir) - 1] = '\0';
    }
    vgacon_clear();
    vgacon_print("NebulaOS Shell v1.0\n");
    vgacon_print("Type 'help' for available commands\n\n");
    return 0;
}

int shell_parse(const char *input, shell_cmd_t *cmd)
{
    int input_index = 0;
    int arg_index = 0;
    int char_index;

    if (!input || !cmd) {
        return -1;
    }
    memset(cmd, 0, sizeof(*cmd));

    while (input[input_index] == ' ' || input[input_index] == '\t') {
        input_index++;
    }
    while (input[input_index] && arg_index < SHELL_MAX_ARGS - 1) {
        char_index = 0;
        while (input[input_index] && input[input_index] != ' ' && input[input_index] != '\t' &&
               char_index < SHELL_MAX_CMD_LEN - 1) {
            cmd->arg_storage[arg_index][char_index++] = input[input_index++];
        }
        cmd->arg_storage[arg_index][char_index] = '\0';
        cmd->args[arg_index] = cmd->arg_storage[arg_index];
        arg_index++;
        while (input[input_index] == ' ' || input[input_index] == '\t') {
            input_index++;
        }
    }
    if (arg_index == 0) {
        return -1;
    }
    strncpy(cmd->cmd, cmd->args[0], sizeof(cmd->cmd) - 1);
    cmd->argc = arg_index;
    cmd->args[arg_index] = 0;
    return 0;
}

int cmd_help(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    vgacon_print("help clear ls cd pwd cat echo mkdir touch write rm cp mv ping diskinfo diskls uptime schedtest\n");
    vgacon_print("redirect output with:  command > file   or   command >> file\n");
    vgacon_print("whoami id login logout su useradd groupadd groups\n");
    return 0;
}

int cmd_schedtest(int argc, char **argv)
{
    (void)argc;

    if (argc < 2) {
        vgacon_print("Usage: schedtest [start|stop|status]\n");
        return -1;
    }

    if (strcmp(argv[1], "start") == 0) {
        int pid = scheduler_test_start();
        if (pid < 0) {
            vgacon_print("schedtest: failed to start\n");
            return -1;
        }
        vgacon_print("schedtest: started with PID ");
        vgacon_print_int(pid);
        vgacon_print("\n");
        return 0;
    }

    if (strcmp(argv[1], "stop") == 0) {
        if (scheduler_test_stop() < 0) {
            vgacon_print("schedtest: not running\n");
            return -1;
        }
        vgacon_print("schedtest: stopped\n");
        return 0;
    }

    if (strcmp(argv[1], "status") == 0) {
        if (scheduler_test_is_running()) {
            vgacon_print("schedtest: running with ");
            vgacon_print_int((int)scheduler_test_get_ticks());
            vgacon_print(" ticks\n");
        } else {
            vgacon_print("schedtest: not running\n");
        }
        return 0;
    }

    vgacon_print("schedtest: unknown command\n");
    return -1;
}

int cmd_uptime(int argc, char **argv)
{
    uint32_t ticks = pit_get_ticks();
    uint32_t seconds = pit_get_seconds();
    (void)argc;
    (void)argv;

    vgacon_print("uptime: ");
    vgacon_print_int((int)seconds);
    vgacon_print("s (ticks=");
    vgacon_print_int((int)ticks);
    vgacon_print(")\n");
    return 0;
}

int cmd_diskinfo(int argc, char **argv)
{
    char label[32];
    char root[256];
    int length;
    (void)argc;
    (void)argv;

    vgacon_print("Disk filesystem: FAT32\n");
    if (disk_fs_get_volume_label(label, sizeof(label)) == 0) {
        vgacon_print("Volume label: ");
        vgacon_print(label);
        vgacon_print("\n");
    } else {
        vgacon_print("Volume label: unknown\n");
    }

    length = disk_fs_list_root(root, sizeof(root));
    vgacon_print("Root entries: ");
    if (length > 0) {
        vgacon_print(root);
    } else {
        vgacon_print("(empty)");
    }
    vgacon_print("\n");
    return 0;
}

int cmd_diskls(int argc, char **argv)
{
    char root[256];
    int length;
    (void)argc;
    (void)argv;

    length = disk_fs_list_root(root, sizeof(root));
    if (length < 0) {
        vgacon_print("diskls: FAT32 not ready\n");
        return -1;
    }
    vgacon_print(root);
    vgacon_print("\n");
    return 0;
}

int cmd_clear(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    return vgacon_clear();
}

int cmd_pwd(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    vgacon_print(g_current_dir);
    vgacon_print("\n");
    return 0;
}

int cmd_ls(int argc, char **argv)
{
    fs_dirent_t entries[FS_DIRENT_MAX];
    char path[256];
    int count;
    int index;
    int long_format = argc > 1 && strcmp(argv[1], "-l") == 0;
    int path_index = 1 + long_format;

    shell_path(argc > path_index ? argv[path_index] : g_current_dir, path, sizeof(path));
    count = fs_readdir(path, entries, FS_DIRENT_MAX);
    if (count < 0) {
        vgacon_print("ls: directory not found\n");
        return -1;
    }
    for (index = 0; index < count; index++) {
        if (long_format) {
            vgacon_print(entries[index].type == FS_TYPE_DIR ? "d " : "- ");
            vgacon_print_int((int)entries[index].size);
            vgacon_print(" ");
        }
        vgacon_print(entries[index].name);
        if (entries[index].type == FS_TYPE_DIR) {
            vgacon_print("/");
        }
        vgacon_print("\n");
    }
    return 0;
}

int cmd_cd(int argc, char **argv)
{
    fs_stat_t stat;
    char path[256];

    if (argc < 2) {
        strcpy(g_current_dir, "/");
    } else {
        shell_path(argv[1], path, sizeof(path));
        if (fs_stat(path, &stat) < 0 || !(stat.st_mode & S_IFDIR)) {
            vgacon_print("cd: directory not found\n");
            return -1;
        }
        strncpy(g_current_dir, path, sizeof(g_current_dir) - 1);
        g_current_dir[sizeof(g_current_dir) - 1] = '\0';
    }
    session_set_current_dir(g_current_dir);
    return 0;
}

int cmd_cat(int argc, char **argv)
{
    char path[256];
    char content[1024];
    int fd;
    int length;

    if (argc < 2) {
        vgacon_print("Usage: cat <file>\n");
        return -1;
    }
    shell_path(argv[1], path, sizeof(path));
    fd = fs_open(path);
    length = fd < 0 ? -1 : fs_read(fd, content, sizeof(content) - 1);
    if (length < 0) {
        vgacon_print("cat: file not found\n");
        return -1;
    }
    content[length] = '\0';
    vgacon_print(content);
    if (length == 0 || content[length - 1] != '\n') {
        vgacon_print("\n");
    }
    return 0;
}

int cmd_mkdir(int argc, char **argv)
{
    char path[256];
    if (argc < 2) return -1;
    shell_path(argv[1], path, sizeof(path));
    return fs_mkdir(path);
}

int cmd_touch(int argc, char **argv)
{
    char path[256];
    if (argc < 2) return -1;
    shell_path(argv[1], path, sizeof(path));
    return fs_create(path, "");
}

int cmd_writefile(int argc, char **argv)
{
    char path[256];
    char content[512];
    int index;

    if (argc < 3) return -1;
    content[0] = '\0';
    for (index = 2; index < argc; index++) {
        if (index > 2) shell_append(content, sizeof(content), " ");
        shell_append(content, sizeof(content), argv[index]);
    }
    shell_path(argv[1], path, sizeof(path));
    return fs_write(path, content);
}

int cmd_rm(int argc, char **argv)
{
    char path[256];
    int recursive = argc > 2 && strcmp(argv[1], "-r") == 0;
    int index = recursive ? 2 : 1;
    if (argc <= index) return -1;
    shell_path(argv[index], path, sizeof(path));
    return recursive ? shell_remove_tree(path) : fs_delete(path);
}

int cmd_cp(int argc, char **argv)
{
    char source[256];
    char destination[256];
    if (argc < 3) return -1;
    shell_path(argv[1], source, sizeof(source));
    shell_path(argv[2], destination, sizeof(destination));
    return shell_copy_file(source, destination);
}

int cmd_mv(int argc, char **argv)
{
    char source[256];
    char destination[256];
    if (argc < 3) return -1;
    shell_path(argv[1], source, sizeof(source));
    shell_path(argv[2], destination, sizeof(destination));
    if (shell_copy_file(source, destination) < 0) return -1;
    return fs_delete(source);
}

int cmd_whoami(int argc, char **argv)
{
    session_t session;
    user_t user;
    (void)argc;
    (void)argv;
    if (session_get_current(&session) == 0 && user_get_info(session.uid, &user) == 0) {
        vgacon_print(user.username);
    } else {
        vgacon_print("unknown");
    }
    vgacon_print("\n");
    return 0;
}

int cmd_id(int argc, char **argv)
{
    session_t session;
    (void)argc;
    (void)argv;
    if (session_get_current(&session) != 0) return -1;
    vgacon_print("uid=");
    vgacon_print_int((int)session.uid);
    vgacon_print(" gid=");
    vgacon_print_int((int)session.gid);
    vgacon_print("\n");
    return 0;
}

int cmd_login(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    return user_login_prompt();
}

int cmd_logout(int argc, char **argv)
{
    session_t session;
    (void)argc;
    (void)argv;
    if (session_get_current(&session) != 0) return -1;
    session_destroy(&session);
    return session_set_user(0);
}

int cmd_su(int argc, char **argv)
{
    uint32_t uid;
    if (argc < 3) return -1;
    if (user_authenticate(argv[1], argv[2], &uid) != 0) return -1;
    if (session_set_user(uid) != 0) return -1;
    return shell_init();
}

int cmd_useradd(int argc, char **argv)
{
    int gid;
    int uid;
    if (argc < 3 || check_system_permission(PERM_ADMIN) != 0) return -1;
    gid = group_create(argv[1], 0xFFFFFFFF);
    uid = gid < 0 ? -1 : user_create(argv[1], argv[2], 0xFFFFFFFF, (uint32_t)gid);
    if (uid >= 0) group_add_member((uint32_t)gid, (uint32_t)uid);
    return uid < 0 ? -1 : 0;
}

int cmd_groupadd(int argc, char **argv)
{
    if (argc < 2 || check_system_permission(PERM_ADMIN) != 0) return -1;
    return group_create(argv[1], 0xFFFFFFFF) < 0 ? -1 : 0;
}

int cmd_groups(int argc, char **argv)
{
    session_t session;
    user_t user;
    group_t groups[MAX_GROUPS];
    int count;
    int index;
    int printed = 0;
    if (argc > 1) {
        if (user_get_by_name(argv[1], &user) != 0) return -1;
    } else {
        if (session_get_current(&session) != 0 || user_get_info(session.uid, &user) != 0) return -1;
    }
    count = group_list(groups, MAX_GROUPS);
    for (index = 0; index < count; index++) {
        if (group_has_member(groups[index].gid, user.uid)) {
            if (printed) vgacon_print(",");
            vgacon_print(groups[index].name);
            printed = 1;
        }
    }
    vgacon_print("\n");
    return 0;
}

int cmd_ping(int argc, char **argv)
{
    uint32_t ip;
    if (argc < 2) {
        vgacon_print("Usage: ping <ip>\n");
        return -1;
    }
    ip = net_aton(argv[1]);
    if (icmp_send_echo(ip) == 0) {
        vgacon_print("Ping sent\n");
        return 0;
    }
    vgacon_print("Ping failed\n");
    return -1;
}

/* --- redirection support: begin --- */
static char g_capture_buf[1024];
static char g_file_buf[2048];

static int cmd_echo(int argc, char **argv)
{
    int index;

    for (index = 1; index < argc; index++) {
        if (index > 1) vgacon_print(" ");
        vgacon_print(argv[index]);
    }
    vgacon_print("\n");
    return 0;
}

static int shell_write_file(const char *path, const char *data, int append)
{
    int fd = fs_open(path);
    int old_length = 0;

    g_file_buf[0] = '\0';
    if (fd < 0) {
        if (fs_create(path, "") < 0) return -1;
    } else if (append) {
        old_length = fs_read(fd, g_file_buf, sizeof(g_file_buf) / 2 - 1);
        if (old_length < 0) old_length = 0;
        g_file_buf[old_length] = '\0';
    }
    shell_append(g_file_buf, sizeof(g_file_buf), data);
    return fs_write(path, g_file_buf);
}
/* --- redirection support: end --- */

static int shell_dispatch(shell_cmd_t *cmd)
{
    if (strcmp(cmd->cmd, "echo") == 0) return cmd_echo(cmd->argc, cmd->args);
    if (strcmp(cmd->cmd, "help") == 0) return cmd_help(cmd->argc, cmd->args);
    if (strcmp(cmd->cmd, "clear") == 0) return cmd_clear(cmd->argc, cmd->args);
    if (strcmp(cmd->cmd, "ls") == 0) return cmd_ls(cmd->argc, cmd->args);
    if (strcmp(cmd->cmd, "cd") == 0) return cmd_cd(cmd->argc, cmd->args);
    if (strcmp(cmd->cmd, "pwd") == 0) return cmd_pwd(cmd->argc, cmd->args);
    if (strcmp(cmd->cmd, "cat") == 0) return cmd_cat(cmd->argc, cmd->args);
    if (strcmp(cmd->cmd, "mkdir") == 0) return cmd_mkdir(cmd->argc, cmd->args);
    if (strcmp(cmd->cmd, "touch") == 0) return cmd_touch(cmd->argc, cmd->args);
    if (strcmp(cmd->cmd, "write") == 0) return cmd_writefile(cmd->argc, cmd->args);
    if (strcmp(cmd->cmd, "rm") == 0) return cmd_rm(cmd->argc, cmd->args);
    if (strcmp(cmd->cmd, "cp") == 0) return cmd_cp(cmd->argc, cmd->args);
    if (strcmp(cmd->cmd, "mv") == 0) return cmd_mv(cmd->argc, cmd->args);
    if (strcmp(cmd->cmd, "whoami") == 0) return cmd_whoami(cmd->argc, cmd->args);
    if (strcmp(cmd->cmd, "id") == 0) return cmd_id(cmd->argc, cmd->args);
    if (strcmp(cmd->cmd, "login") == 0) return cmd_login(cmd->argc, cmd->args);
    if (strcmp(cmd->cmd, "logout") == 0) return cmd_logout(cmd->argc, cmd->args);
    if (strcmp(cmd->cmd, "su") == 0) return cmd_su(cmd->argc, cmd->args);
    if (strcmp(cmd->cmd, "useradd") == 0) return cmd_useradd(cmd->argc, cmd->args);
    if (strcmp(cmd->cmd, "groupadd") == 0) return cmd_groupadd(cmd->argc, cmd->args);
    if (strcmp(cmd->cmd, "groups") == 0) return cmd_groups(cmd->argc, cmd->args);
    if (strcmp(cmd->cmd, "ping") == 0) return cmd_ping(cmd->argc, cmd->args);
    if (strcmp(cmd->cmd, "diskinfo") == 0) return cmd_diskinfo(cmd->argc, cmd->args);
    if (strcmp(cmd->cmd, "diskls") == 0) return cmd_diskls(cmd->argc, cmd->args);
    if (strcmp(cmd->cmd, "uptime") == 0) return cmd_uptime(cmd->argc, cmd->args);
    if (strcmp(cmd->cmd, "schedtest") == 0) return cmd_schedtest(cmd->argc, cmd->args);
    vgacon_print("Command not found: ");
    vgacon_print(cmd->cmd);
    vgacon_print("\n");
    return -1;
}

int shell_execute(shell_cmd_t *cmd)
{
    int index;
    int append = 0;
    int result;
    const char *target = 0;
    char path[256];

    for (index = 1; index < cmd->argc; index++) {
        if (strcmp(cmd->args[index], ">") == 0 || strcmp(cmd->args[index], ">>") == 0) {
            append = cmd->args[index][1] == '>';
            if (index + 1 >= cmd->argc) {
                vgacon_print("syntax error: missing file name after redirection\n");
                return -1;
            }
            target = cmd->args[index + 1];
            cmd->argc = index;
            cmd->args[index] = 0;
            break;
        }
    }
    if (!target) return shell_dispatch(cmd);

    shell_path(target, path, sizeof(path));
    vgacon_capture_begin(g_capture_buf, sizeof(g_capture_buf));
    result = shell_dispatch(cmd);
    vgacon_capture_end();

    if (result < 0) {
        /* the command failed: show its message and leave the file untouched */
        vgacon_print(g_capture_buf);
        return result;
    }
    if (shell_write_file(path, g_capture_buf, append) < 0) {
        vgacon_print("redirect: cannot write file\n");
        return -1;
    }
    return result;
}

void shell_run(void)
{
    char input[SHELL_MAX_CMD_LEN];
    char ch;
    int input_length;
    shell_cmd_t cmd;

    while (1) {
        shell_prompt();
        input_length = 0;
        input[0] = '\0';
        while (1) {
            if (!shell_read_char(&ch)) {
                __asm__ volatile("hlt");
                continue;
            }
            if (ch == '\r' || ch == '\n') {
                vgacon_putchar('\n');
                break;
            }
            if (ch == '\b' || ch == 0x7F) {
                if (input_length > 0) {
                    input[--input_length] = '\0';
                    vgacon_putchar('\b');
                    vgacon_putchar(' ');
                    vgacon_putchar('\b');
                }
                continue;
            }
            if (ch >= 0x20 && ch < 0x7F && input_length < SHELL_MAX_CMD_LEN - 1) {
                input[input_length++] = ch;
                input[input_length] = '\0';
                vgacon_putchar(ch);
            }
        }
        if (shell_parse(input, &cmd) == 0) {
            shell_execute(&cmd);
        }
    }
}
