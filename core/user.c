/*
 * NebulaOS User Management Implementation
 * Multi-user support with authentication and permissions
 */

#include "../include/user.h"
#include "../include/vgacon.h"
#include "../include/string.h"
#include "../include/io.h"
#include "../include/keyboard.h"
#include "../include/serial.h"
#include "../include/stdio.h"
#include "../include/fs.h"

/* Global user and group databases */
static user_t g_users[MAX_USERS];
static group_t g_groups[MAX_GROUPS];
static session_t g_current_session;
static uint32_t g_next_uid = 1000;
static uint32_t g_next_gid = 1000;
static uint32_t g_session_token = 0;

static int user_read_line(char *buffer, int max_len, int mask_input, uint32_t max_idle_cycles)
{
    int index = 0;
    char ch;
    uint32_t idle_cycles = 0;

    if (!buffer || max_len <= 0) {
        return -1;
    }

    buffer[0] = '\0';

    while (index < max_len - 1) {
        if (kbd_getchar_nonblock(&ch) || serial_getchar_nonblock(&ch)) {
            idle_cycles = 0;
            if (ch == '\n' || ch == '\r') {
                vgacon_putchar('\n');
                break;
            }

            if (ch == '\b') {
                if (index > 0) {
                    index--;
                    vgacon_putchar('\b');
                    vgacon_putchar(' ');
                    vgacon_putchar('\b');
                }
                continue;
            }

            if (ch >= 0x20 && ch < 0x7f) {
                buffer[index++] = ch;
                if (mask_input) {
                    vgacon_putchar('*');
                } else {
                    vgacon_putchar(ch);
                }
            }
        } else {
            if (max_idle_cycles != 0 && ++idle_cycles >= max_idle_cycles) {
                buffer[index] = '\0';
                return -1;
            }
            __asm__ volatile("hlt");
        }
    }

    buffer[index] = '\0';
    return 0;
}

static uint32_t permission_to_mode(uint32_t permission, int scope_shift)
{
    uint32_t mode = 0;

    if (permission & PERM_READ) {
        mode |= 04u << scope_shift;
    }
    if (permission & PERM_WRITE) {
        mode |= 02u << scope_shift;
    }
    if (permission & PERM_EXECUTE) {
        mode |= 01u << scope_shift;
    }

    return mode;
}

static uint32_t mode_to_permission(uint32_t mode_bits)
{
    uint32_t permission = 0;

    if (mode_bits & 04u) {
        permission |= PERM_READ;
    }
    if (mode_bits & 02u) {
        permission |= PERM_WRITE;
    }
    if (mode_bits & 01u) {
        permission |= PERM_EXECUTE;
    }

    return permission;
}

static void build_user_home_path(const char *username, char *path, int path_size)
{
    if (!username || !path || path_size <= 0) {
        return;
    }

    snprintf(path, path_size, "/home/%s", username);
}

static void ensure_user_home_directory(uint32_t uid, uint32_t gid, const char *username)
{
    char home_path[256];
    fs_stat_t stat;

    build_user_home_path(username, home_path, sizeof(home_path));
    if (fs_stat(home_path, &stat) != 0) {
        if (fs_mkdir(home_path) == 0) {
            fs_chown(home_path, uid, gid);
            fs_chmod(home_path, 0750);
        }
    }
}

/* ============================================================
   User management initialization
   ============================================================ */
int user_init(void)
{
    int i;
    char root_home[256];
    
    /* Initialize user database */
    for (i = 0; i < MAX_USERS; i++) {
        memset(&g_users[i], 0, sizeof(user_t));
        g_users[i].uid = 0xFFFFFFFF;  /* Mark as empty */
    }
    
    /* Initialize group database */
    for (i = 0; i < MAX_GROUPS; i++) {
        memset(&g_groups[i], 0, sizeof(group_t));
        g_groups[i].gid = 0xFFFFFFFF;  /* Mark as empty */
    }
    
    /* Create root user */
    user_create("root", "admin", 0, 0);
    g_users[0].permissions = PERM_ADMIN | PERM_READ | PERM_WRITE | PERM_EXECUTE | PERM_DELETE;
    
    /* Create default users */
    user_create("user", "password", 1000, 1000);
    user_create("guest", "guest", 1001, 1001);
    
    /* Create default groups */
    group_create("root", 0);
    group_create("users", 1000);
    group_create("guests", 1001);
    group_add_member(0, 0);
    group_add_member(1000, 1000);
    group_add_member(1001, 1001);
    
    /* Initialize current session */
    memset(&g_current_session, 0, sizeof(session_t));
    g_current_session.uid = 0;  /* Root by default */
    g_current_session.gid = 0;
    build_user_home_path("root", root_home, sizeof(root_home));
    strncpy(g_current_session.current_dir, root_home, sizeof(g_current_session.current_dir) - 1);
    g_current_session.current_dir[sizeof(g_current_session.current_dir) - 1] = '\0';
    g_current_session.active = true;
    
    vgacon_print("User: Multi-user system initialized\n");
    return 0;
}

/* ============================================================
   User creation
   ============================================================ */
int user_create(const char *username, const char *password, uint32_t uid, uint32_t gid)
{
    int i;
    
    /* Find empty slot */
    for (i = 0; i < MAX_USERS; i++) {
        if (g_users[i].uid == 0xFFFFFFFF) {
            break;
        }
    }
    
    if (i >= MAX_USERS) {
        return -1;  /* No free slots */
    }
    
    /* Check if username already exists */
    int j;
    for (j = 0; j < MAX_USERS; j++) {
        if (g_users[j].uid != 0xFFFFFFFF && 
            strcmp(g_users[j].username, username) == 0) {
            return -2;  /* Username exists */
        }
    }
    
    /* Create user */
    memset(&g_users[i], 0, sizeof(user_t));
    
    if (uid == 0xFFFFFFFF) {
        g_users[i].uid = g_next_uid++;
    } else {
        g_users[i].uid = uid;
        if (uid >= g_next_uid) {
            g_next_uid = uid + 1;
        }
    }
    
    g_users[i].gid = gid;
    strncpy(g_users[i].username, username, MAX_USERNAME_LEN - 1);
    g_users[i].username[MAX_USERNAME_LEN - 1] = '\0';
    
    /* Hash password */
    uint32_t hash = hash_password(password);
    sprintf(g_users[i].password_hash, "%08x", hash);
    
    g_users[i].permissions = PERM_READ | PERM_WRITE | PERM_EXECUTE;
    g_users[i].login_time = 0;
    g_users[i].logged_in = false;
    g_users[i].failed_attempts = 0;

    group_add_member(gid, g_users[i].uid);

    ensure_user_home_directory(g_users[i].uid, gid, g_users[i].username);
    
    return g_users[i].uid;
}

/* ============================================================
   User authentication
   ============================================================ */
int user_authenticate(const char *username, const char *password, uint32_t *uid)
{
    int i;
    
    /* Find user */
    for (i = 0; i < MAX_USERS; i++) {
        if (g_users[i].uid != 0xFFFFFFFF && 
            strcmp(g_users[i].username, username) == 0) {
            break;
        }
    }
    
    if (i >= MAX_USERS) {
        return -1;  /* User not found */
    }
    
    /* Check if account is locked */
    if (g_users[i].failed_attempts >= MAX_LOGIN_ATTEMPTS) {
        return -2;  /* Account locked */
    }
    
    /* Verify password */
    uint32_t hash = hash_password(password);
    char hash_str[9];
    sprintf(hash_str, "%08x", hash);
    
    if (strcmp(hash_str, g_users[i].password_hash) == 0) {
        /* Authentication successful */
        g_users[i].failed_attempts = 0;
        g_users[i].logged_in = true;
        g_users[i].login_time = 1234567890;  /* Simplified timestamp */
        *uid = g_users[i].uid;
        return 0;
    } else {
        /* Authentication failed */
        g_users[i].failed_attempts++;
        return -3;  /* Invalid password */
    }
}

/* ============================================================
   Get user information
   ============================================================ */
int user_get_info(uint32_t uid, user_t *user)
{
    int i;
    
    for (i = 0; i < MAX_USERS; i++) {
        if (g_users[i].uid == uid) {
            *user = g_users[i];
            return 0;
        }
    }
    
    return -1;  /* User not found */
}

int user_get_by_name(const char *username, user_t *user)
{
    int i;

    if (!username || !user) {
        return -1;
    }

    for (i = 0; i < MAX_USERS; i++) {
        if (g_users[i].uid != 0xFFFFFFFF &&
            strcmp(g_users[i].username, username) == 0) {
            *user = g_users[i];
            return 0;
        }
    }

    return -1;
}

int user_delete(uint32_t uid)
{
    int i;

    if (uid == 0) {
        return -1;
    }

    for (i = 0; i < MAX_USERS; i++) {
        if (g_users[i].uid == uid) {
            memset(&g_users[i], 0, sizeof(user_t));
            g_users[i].uid = 0xFFFFFFFF;
            return 0;
        }
    }

    return -1;
}

/* ============================================================
   Set user permissions
   ============================================================ */
int user_set_permissions(uint32_t uid, uint32_t permissions)
{
    int i;
    
    for (i = 0; i < MAX_USERS; i++) {
        if (g_users[i].uid == uid) {
            g_users[i].permissions = permissions;
            return 0;
        }
    }
    
    return -1;  /* User not found */
}

int user_set_password(uint32_t uid, const char *old_password, const char *new_password)
{
    int i;

    if (!new_password) {
        return -1;
    }

    for (i = 0; i < MAX_USERS; i++) {
        if (g_users[i].uid == uid) {
            if (old_password) {
                if (verify_password(old_password, g_users[i].password_hash) != 0) {
                    return -1;
                }
            } else if (session_check_permission(PERM_ADMIN) != 0) {
                return -1;
            }

            sprintf(g_users[i].password_hash, "%08x", hash_password(new_password));
            return 0;
        }
    }

    return -1;
}

/* ============================================================
   Group creation
   ============================================================ */
int group_create(const char *name, uint32_t gid)
{
    int i;
    int existing_index;

    for (existing_index = 0; existing_index < MAX_GROUPS; existing_index++) {
        if (g_groups[existing_index].gid != 0xFFFFFFFF &&
            strcmp(g_groups[existing_index].name, name) == 0) {
            return -2;
        }
    }
    
    /* Find empty slot */
    for (i = 0; i < MAX_GROUPS; i++) {
        if (g_groups[i].gid == 0xFFFFFFFF) {
            break;
        }
    }
    
    if (i >= MAX_GROUPS) {
        return -1;  /* No free slots */
    }
    
    /* Create group */
    memset(&g_groups[i], 0, sizeof(group_t));
    
    if (gid == 0xFFFFFFFF) {
        g_groups[i].gid = g_next_gid++;
    } else {
        g_groups[i].gid = gid;
        if (gid >= g_next_gid) {
            g_next_gid = gid + 1;
        }
    }
    
    strncpy(g_groups[i].name, name, MAX_USERNAME_LEN - 1);
    g_groups[i].name[MAX_USERNAME_LEN - 1] = '\0';
    g_groups[i].permissions = PERM_READ | PERM_EXECUTE;
    g_groups[i].member_count = 0;
    
    return g_groups[i].gid;
}

int group_delete(uint32_t gid)
{
    int i;

    if (gid == 0) {
        return -1;
    }

    for (i = 0; i < MAX_GROUPS; i++) {
        if (g_groups[i].gid == gid) {
            memset(&g_groups[i], 0, sizeof(group_t));
            g_groups[i].gid = 0xFFFFFFFF;
            return 0;
        }
    }

    return -1;
}

int group_add_member(uint32_t gid, uint32_t uid)
{
    int i;
    int member_index;

    for (i = 0; i < MAX_GROUPS; i++) {
        if (g_groups[i].gid == gid) {
            if (g_groups[i].member_count >= MAX_USERS) {
                return -1;
            }

            for (member_index = 0; member_index < (int)g_groups[i].member_count; member_index++) {
                if (g_groups[i].members[member_index] == uid) {
                    return 0;
                }
            }

            g_groups[i].members[g_groups[i].member_count++] = uid;
            return 0;
        }
    }

    return -1;
}

int group_remove_member(uint32_t gid, uint32_t uid)
{
    int i;
    int member_index;

    for (i = 0; i < MAX_GROUPS; i++) {
        if (g_groups[i].gid == gid) {
            for (member_index = 0; member_index < (int)g_groups[i].member_count; member_index++) {
                if (g_groups[i].members[member_index] == uid) {
                    for (; member_index < (int)g_groups[i].member_count - 1; member_index++) {
                        g_groups[i].members[member_index] = g_groups[i].members[member_index + 1];
                    }
                    g_groups[i].member_count--;
                    return 0;
                }
            }
        }
    }

    return -1;
}

int group_get_info(uint32_t gid, group_t *group)
{
    int i;

    if (!group) {
        return -1;
    }

    for (i = 0; i < MAX_GROUPS; i++) {
        if (g_groups[i].gid == gid) {
            *group = g_groups[i];
            return 0;
        }
    }

    return -1;
}

int group_get_by_name(const char *name, group_t *group)
{
    int i;

    if (!name || !group) {
        return -1;
    }

    for (i = 0; i < MAX_GROUPS; i++) {
        if (g_groups[i].gid != 0xFFFFFFFF &&
            strcmp(g_groups[i].name, name) == 0) {
            *group = g_groups[i];
            return 0;
        }
    }

    return -1;
}

int group_has_member(uint32_t gid, uint32_t uid)
{
    int i;
    int member_index;

    for (i = 0; i < MAX_GROUPS; i++) {
        if (g_groups[i].gid == gid) {
            for (member_index = 0; member_index < (int)g_groups[i].member_count; member_index++) {
                if (g_groups[i].members[member_index] == uid) {
                    return 1;
                }
            }
            return 0;
        }
    }

    return 0;
}

int group_list(group_t *groups, int max_groups)
{
    int i;
    int count = 0;

    if (!groups || max_groups <= 0) {
        return -1;
    }

    for (i = 0; i < MAX_GROUPS && count < max_groups; i++) {
        if (g_groups[i].gid != 0xFFFFFFFF) {
            groups[count++] = g_groups[i];
        }
    }

    return count;
}

/* ============================================================
   Session management
   ============================================================ */
int session_create(uint32_t uid, session_t *session)
{
    user_t user;
    char home_path[256];
    fs_stat_t stat;
    
    if (user_get_info(uid, &user) != 0) {
        return -1;  /* User not found */
    }
    
    /* Create session */
    memset(session, 0, sizeof(session_t));
    session->uid = uid;
    session->gid = user.gid;
    build_user_home_path(user.username, home_path, sizeof(home_path));
    if (fs_stat(home_path, &stat) == 0 && (stat.st_mode & S_IFDIR)) {
        strncpy(session->current_dir, home_path, sizeof(session->current_dir) - 1);
        session->current_dir[sizeof(session->current_dir) - 1] = '\0';
    } else {
        strcpy(session->current_dir, "/");
    }
    session->session_start = 1234567890;  /* Simplified timestamp */
    session->active = true;
    
    /* Update current session */
    g_current_session = *session;
    
    /* Generate session token */
    g_session_token = generate_session_token();
    
    return 0;
}

int session_get_current(session_t *session)
{
    if (!g_current_session.active) {
        return -1;  /* No active session */
    }
    
    *session = g_current_session;
    return 0;
}

int session_destroy(session_t *session)
{
    int i;

    if (!session || !session->active) {
        return -1;
    }

    for (i = 0; i < MAX_USERS; i++) {
        if (g_users[i].uid == session->uid) {
            g_users[i].logged_in = false;
            break;
        }
    }

    memset(session, 0, sizeof(session_t));

    if (&g_current_session == session || g_current_session.uid == session->uid) {
        memset(&g_current_session, 0, sizeof(g_current_session));
    }

    return 0;
}

int session_set_user(uint32_t uid)
{
    session_t session;

    if (session_create(uid, &session) != 0) {
        return -1;
    }

    g_current_session = session;
    return 0;
}

int session_set_current_dir(const char *path)
{
    if (!path || !g_current_session.active) {
        return -1;
    }

    strncpy(g_current_session.current_dir, path, sizeof(g_current_session.current_dir) - 1);
    g_current_session.current_dir[sizeof(g_current_session.current_dir) - 1] = '\0';
    return 0;
}

int session_check_permission(uint32_t permission)
{
    user_t user;
    
    if (user_get_info(g_current_session.uid, &user) != 0) {
        return -1;  /* Invalid user */
    }
    
    /* Check admin permission */
    if (user.permissions & PERM_ADMIN) {
        return 0;  /* Admin has all permissions */
    }
    
    /* Check specific permission */
    if (user.permissions & permission) {
        return 0;  /* Permission granted */
    }
    
    return -1;  /* Permission denied */
}

/* ============================================================
   Password hashing
   ============================================================ */
uint32_t hash_password(const char *password)
{
    uint32_t hash = 0;
    int i;
    
    /* Simple hash function (in production, use proper cryptographic hash) */
    for (i = 0; password[i]; i++) {
        hash = hash * 31 + password[i];
    }
    
    /* Add salt */
    hash ^= 0x5A5A5A5A;
    
    return hash;
}

int verify_password(const char *password, const char *hash)
{
    uint32_t computed_hash = hash_password(password);
    char computed_str[9];
    
    sprintf(computed_str, "%08x", computed_hash);
    
    return strcmp(computed_str, hash) == 0 ? 0 : -1;
}

/* ============================================================
   Session token generation
   ============================================================ */
int generate_session_token(void)
{
    /* Simple token generation */
    static uint32_t counter = 0;
    return (counter++ << 16) | (g_current_session.uid & 0xFFFF);
}

int validate_session_token(uint32_t token)
{
    return token == g_session_token ? 0 : -1;
}

/* ============================================================
   File permission checking
   ============================================================ */
int check_file_permission(const char *path, uint32_t permission)
{
    session_t session;
    user_t user;
    fs_stat_t stat;
    uint32_t effective_permission;
    
    if (session_get_current(&session) != 0) {
        return -1;  /* No active session */
    }
    
    if (user_get_info(session.uid, &user) != 0) {
        return -1;  /* Invalid user */
    }
    
    /* Root has all permissions */
    if (user.permissions & PERM_ADMIN) {
        return 0;
    }

    if (fs_stat(path, &stat) != 0) {
        return (user.permissions & permission) ? 0 : -1;
    }

    if (stat.st_uid == session.uid) {
        effective_permission = mode_to_permission((stat.st_mode >> 6) & 0x7);
    } else if (stat.st_gid == session.gid || group_has_member(stat.st_gid, session.uid)) {
        effective_permission = mode_to_permission((stat.st_mode >> 3) & 0x7);
    } else {
        effective_permission = mode_to_permission(stat.st_mode & 0x7);
    }

    if ((permission & PERM_DELETE) != 0) {
        if (stat.st_uid == session.uid || (user.permissions & PERM_WRITE)) {
            return 0;
        }
    }

    if ((effective_permission & permission) == permission) {
        return 0;
    }
    
    return -1;  /* Permission denied */
}

/* ============================================================
   System permission checking
   ============================================================ */
int check_system_permission(uint32_t permission)
{
    return session_check_permission(permission);
}

int set_file_permission(const char *path, uint32_t owner_perm, uint32_t group_perm, uint32_t other_perm)
{
    session_t session;
    user_t user;
    fs_stat_t stat;
    uint32_t mode;

    if (!path) {
        return -1;
    }

    if (session_get_current(&session) != 0 || user_get_info(session.uid, &user) != 0) {
        return -1;
    }

    if (fs_stat(path, &stat) != 0) {
        return -1;
    }

    if ((user.permissions & PERM_ADMIN) == 0 && stat.st_uid != session.uid) {
        return -1;
    }

    mode = permission_to_mode(owner_perm, 6) |
           permission_to_mode(group_perm, 3) |
           permission_to_mode(other_perm, 0);

    return fs_chmod(path, mode);
}

/* ============================================================
   Login prompt
   ============================================================ */
int user_login_prompt(void)
{
    char username[MAX_USERNAME_LEN];
    char password[MAX_PASSWORD_LEN];
    uint32_t uid;
    int attempts = 0;
    
    while (attempts < MAX_LOGIN_ATTEMPTS) {
        vgacon_print("Login: ");
        if (user_read_line(username, MAX_USERNAME_LEN, 0, 1500) != 0) {
            vgacon_print("\nLogin timeout.\n");
            return -1;
        }
        
        vgacon_print("Password: ");
        if (user_read_line(password, MAX_PASSWORD_LEN, 1, 1500) != 0) {
            vgacon_print("\nLogin timeout.\n");
            return -1;
        }
        
        /* Authenticate */
        if (user_authenticate(username, password, &uid) == 0) {
            /* Success */
            session_set_user(uid);
            vgacon_print("Login successful. Welcome, ");
            vgacon_print(username);
            vgacon_print("!\n");
            return 0;
        } else {
            /* Failed */
            attempts++;
            vgacon_print("Login failed. ");
            if (attempts < MAX_LOGIN_ATTEMPTS) {
                vgacon_print_int(MAX_LOGIN_ATTEMPTS - attempts);
                vgacon_print(" attempts remaining.\n");
            } else {
                vgacon_print("Account locked.\n");
            }
        }
    }
    
    return -1;  /* Login failed */
}
