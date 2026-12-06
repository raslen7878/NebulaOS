/*
 * NebulaOS User Management
 * Multi-user support with permissions
 */

#ifndef NEBULA_USER_H
#define NEBULA_USER_H

#include <types.h>

/* User and group constants */
#define MAX_USERS           32
#define MAX_GROUPS          16
#define MAX_USERNAME_LEN    32
#define MAX_PASSWORD_LEN    64
#define MAX_LOGIN_ATTEMPTS  3

/* User permissions */
#define PERM_READ          0x01
#define PERM_WRITE         0x02
#define PERM_EXECUTE       0x04
#define PERM_DELETE        0x08
#define PERM_ADMIN         0x80

/* File permissions */
#define FILE_PERM_OWNER    (PERM_READ | PERM_WRITE | PERM_EXECUTE)
#define FILE_PERM_GROUP    (PERM_READ | PERM_EXECUTE)
#define FILE_PERM_OTHER    (PERM_READ)

/* User structure */
typedef struct {
    uint32_t uid;                    /* User ID */
    uint32_t gid;                    /* Group ID */
    char username[MAX_USERNAME_LEN];   /* Username */
    char password_hash[MAX_PASSWORD_LEN]; /* Password hash */
    uint32_t permissions;             /* User permissions */
    uint32_t login_time;              /* Last login time */
    bool logged_in;                  /* Login status */
    uint32_t failed_attempts;        /* Failed login attempts */
} user_t;

/* Group structure */
typedef struct {
    uint32_t gid;                    /* Group ID */
    char name[MAX_USERNAME_LEN];      /* Group name */
    uint32_t permissions;             /* Group permissions */
    uint32_t member_count;           /* Number of members */
    uint32_t members[MAX_USERS];      /* Member user IDs */
} group_t;

/* Session structure */
typedef struct {
    uint32_t uid;                    /* Current user ID */
    uint32_t gid;                    /* Current group ID */
    char current_dir[256];           /* Current directory */
    uint32_t session_start;          /* Session start time */
    bool active;                     /* Session active */
} session_t;

/* User management functions */
int user_init(void);
int user_create(const char *username, const char *password, uint32_t uid, uint32_t gid);
int user_delete(uint32_t uid);
int user_authenticate(const char *username, const char *password, uint32_t *uid);
int user_get_info(uint32_t uid, user_t *user);
int user_get_by_name(const char *username, user_t *user);
int user_set_password(uint32_t uid, const char *old_password, const char *new_password);
int user_set_permissions(uint32_t uid, uint32_t permissions);

/* Group management functions */
int group_create(const char *name, uint32_t gid);
int group_delete(uint32_t gid);
int group_add_member(uint32_t gid, uint32_t uid);
int group_remove_member(uint32_t gid, uint32_t uid);
int group_get_info(uint32_t gid, group_t *group);
int group_get_by_name(const char *name, group_t *group);
int group_has_member(uint32_t gid, uint32_t uid);
int group_list(group_t *groups, int max_groups);

/* Session management functions */
int session_create(uint32_t uid, session_t *session);
int session_destroy(session_t *session);
int session_get_current(session_t *session);
int session_set_user(uint32_t uid);
int session_set_current_dir(const char *path);
int session_check_permission(uint32_t permission);

/* Permission checking functions */
int check_file_permission(const char *path, uint32_t permission);
int check_system_permission(uint32_t permission);
int set_file_permission(const char *path, uint32_t owner_perm, uint32_t group_perm, uint32_t other_perm);

/* Security functions */
uint32_t hash_password(const char *password);
int verify_password(const char *password, const char *hash);
int generate_session_token(void);
int validate_session_token(uint32_t token);
int user_login_prompt(void);

#endif /* NEBULA_USER_H */
