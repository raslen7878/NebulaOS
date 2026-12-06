/*
 *  NebulaOS Filesystem - Simple RAM Filesystem
 *
 *  مستخرج من linux/fs/ (readdir.c, namei.c, open.c, stat.c)
 *  مع تبسيط هائل لنظام حقيقي - RAM-based filesystem
 */

#include "../include/fs.h"
#include "../include/string.h"

/* ============================================================
   RAM Filesystem Structures (مستخرج من linux/fs/stat.c + linux/include/linux/stat.h)
   ============================================================ */

/* File types (من stat.c) */
#define S_IFMT      0170000  /* mask for file type */
#define S_IFREG     0100000  /* regular file */
#define S_IFDIR     0040000  /* directory */
#define S_IFLNK     0120000  /* symbolic link */

/* File permissions (من stat.c) */
#define S_IRWXU     00700    /* owner rwx */
#define S_IRUSR     00400    /* owner read */
#define S_IWUSR     00200    /* owner write */
#define S_IXUSR     00100    /* owner execute */
#define S_IRWXG     00070    /* group rwx */
#define S_IRGRP     00040    /* group read */
#define S_IWGRP     00020    /* group write */
#define S_IXGRP     00010    /* group execute */
#define S_IRWXO     00007    /* other rwx */
#define S_IROTH     00004    /* other read */
#define S_IWOTH     00002    /* other write */
#define S_IXOTH     00001    /* other execute */

/* ============================================================
   RAM Filesystem Internal Structures (مستخرج من linux/fs/internal.h)
   ============================================================ */

#define MAX_FILES     64      /* أقصى عدد ملفات */
#define MAX_NAME      64      /* أقصى طول اسم */
#define MAX_PATH      256     /* أقصى طول مسار */
#define MAX_CONTENT   1024    /* أقصى حجم محتوى الملف */

typedef struct {
    char name[MAX_NAME];          /* اسم الملف */
    uint16_t mode;                /* النوع + الصلاحيات */
    uint32_t size;                /* حجم الملف */
    uint32_t inode;               /* رقم inode */
    uint32_t parent_inode;        /* inode الأب */
    uint32_t uid;                 /* المالك */
    uint32_t gid;                 /* المجموعة */
    char content[MAX_CONTENT];    /* محتوى الملف */
    bool in_use;                  /* هل الملف مستخدم؟ */
} ram_file_t;

/* ============================================================
   Global State (مستخرج من linux/fs/filesystems.c)
   ============================================================ */
static ram_file_t g_files[MAX_FILES];
static uint32_t g_next_inode = 1;

/* ============================================================
   Helper: إيجاد ملف بالـ inode
   (مستخرج من namei.c - lookup_dcache)
   ============================================================ */
static ram_file_t *find_by_inode(uint32_t ino)
{
    int i;
    for (i = 0; i < MAX_FILES; i++) {
        if (g_files[i].in_use && g_files[i].inode == ino)
            return &g_files[i];
    }
    return NULL;
}

/* ============================================================
   Helper: إيجاد ملف بالاسم في مجلد
   (مستخرج من namei.c - __lookup_hash)
   ============================================================ */
static ram_file_t *find_by_name(uint32_t parent_ino, const char *name)
{
    int i;
    for (i = 0; i < MAX_FILES; i++) {
        if (g_files[i].in_use &&
            g_files[i].parent_inode == parent_ino &&
            strcmp(g_files[i].name, name) == 0)
            return &g_files[i];
    }
    return NULL;
}

static int parse_path(const char *path, char *dir_path, char *filename);

static ram_file_t *lookup_path(const char *path)
{
    char component[MAX_NAME];
    ram_file_t *current = &g_files[0];
    uint32_t current_inode = 1;
    int index = 0;
    int component_index = 0;

    if (!path || path[0] == '\0')
        return NULL;

    if (strcmp(path, "/") == 0)
        return current;

    if (path[0] == '/')
        index = 1;

    while (1) {
        char ch = path[index];

        if (ch == '/' || ch == '\0') {
            if (component_index > 0) {
                component[component_index] = '\0';

                if (strcmp(component, ".") != 0) {
                    if (strcmp(component, "..") == 0)
                        current = find_by_inode(current->parent_inode);
                    else
                        current = find_by_name(current_inode, component);

                    if (!current)
                        return NULL;

                    current_inode = current->inode;
                }

                component_index = 0;
            }

            if (ch == '\0')
                return current;
        } else if (component_index < MAX_NAME - 1) {
            component[component_index++] = ch;
        }

        index++;
    }
}

static int resolve_parent_and_name(const char *path, uint32_t *parent_ino, char *name_out)
{
    char dir_path[MAX_PATH];
    char filename[MAX_NAME];
    ram_file_t *parent;

    if (!path || !parent_ino || !name_out)
        return -1;

    if (parse_path(path, dir_path, filename) < 0 || filename[0] == '\0')
        return -1;

    parent = lookup_path(dir_path);
    if (!parent || !(parent->mode & S_IFDIR))
        return -1;

    *parent_ino = parent->inode;
    strcpy(name_out, filename);
    return 0;
}

/* ============================================================
   Helper: تحليل المسار
   (مستخرج من namei.c - path_init + link_path_walk)
   ============================================================ */
static int parse_path(const char *path, char *dir_path, char *filename)
{
    /* نسخ المسار */
    int len = strlen(path);
    if (len >= MAX_PATH)
        return -1;

    /* إيجاد آخر / */
    int last_slash = -1;
    int i;
    for (i = 0; i < len; i++) {
        if (path[i] == '/')
            last_slash = i;
    }

    if (last_slash < 0) {
        /* لا يوجد / - ملف في الجذر */
        strcpy(dir_path, "/");
        strcpy(filename, path);
        return 0;
    }

    if (last_slash == 0) {
        /* ملف في الجذر */
        strcpy(dir_path, "/");
        strcpy(filename, path + 1);
        return 0;
    }

    /* فصل المسار عن الاسم */
    strncpy(dir_path, path, last_slash);
    dir_path[last_slash] = '\0';
    strcpy(filename, path + last_slash + 1);

    return 0;
}

/* ============================================================
   fs_init - تهيئة نظام الملفات
   (مستخرج من filesystems.c - fs_init)
   ============================================================ */
int fs_init(void)
{
    int i;

    /* مسح كل الملفات */
    for (i = 0; i < MAX_FILES; i++)
        g_files[i].in_use = false;

    /* إنشاء الجذر / */
    g_files[0].in_use = true;
    g_files[0].inode = 1;
    g_files[0].parent_inode = 1;  /* الجذر أب لنفسه */
    g_files[0].mode = S_IFDIR | S_IRWXU | S_IRWXG | S_IRWXO;
    g_files[0].size = 0;
    g_files[0].uid = 0;
    g_files[0].gid = 0;
    strcpy(g_files[0].name, "/");

    /* إنشاء بعض المجلدات الافتراضية */
    /* /bin */
    g_files[1].in_use = true;
    g_files[1].inode = 2;
    g_files[1].parent_inode = 1;
    g_files[1].mode = S_IFDIR | S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH;
    g_files[1].size = 0;
    g_files[1].uid = 0;
    g_files[1].gid = 0;
    strcpy(g_files[1].name, "bin");

    /* /etc */
    g_files[2].in_use = true;
    g_files[2].inode = 3;
    g_files[2].parent_inode = 1;
    g_files[2].mode = S_IFDIR | S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH;
    g_files[2].size = 0;
    g_files[2].uid = 0;
    g_files[2].gid = 0;
    strcpy(g_files[2].name, "etc");

    /* /home */
    g_files[3].in_use = true;
    g_files[3].inode = 4;
    g_files[3].parent_inode = 1;
    g_files[3].mode = S_IFDIR | S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH;
    g_files[3].size = 0;
    g_files[3].uid = 0;
    g_files[3].gid = 0;
    strcpy(g_files[3].name, "home");

    /* ملف في /etc */
    g_files[4].in_use = true;
    g_files[4].inode = 5;
    g_files[4].parent_inode = 3;
    g_files[4].mode = S_IFREG | S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH;
    g_files[4].size = 22;
    g_files[4].uid = 0;
    g_files[4].gid = 0;
    strcpy(g_files[4].name, "hostname");
    strcpy(g_files[4].content, "nebula-os.local\n");

    g_next_inode = 6;

    return 0;
}

/* ============================================================
   fs_stat - الحصول على معلومات ملف
   (مستخرج من stat.c - vfs_stat)
   ============================================================ */
int fs_stat(const char *path, fs_stat_t *stat)
{
    ram_file_t *file;

    if (!path || !stat)
        return -1;

    file = lookup_path(path);
    if (!file)
        return -1;

    /* ملء struct stat */
    stat->st_mode = file->mode;
    stat->st_size = file->size;
    stat->st_ino = file->inode;
    stat->st_nlink = 1;
    stat->st_uid = file->uid;
    stat->st_gid = file->gid;

    return 0;
}

/* ============================================================
   fs_readdir - قراءة محتوى مجلد
   (مستخرج من readdir.c - iterate_dir)
   ============================================================ */
int fs_readdir(const char *path, fs_dirent_t *entries, int max_entries)
{
    ram_file_t *dir;
    int i, count = 0;

    if (!path || !entries || max_entries < 2)
        return -1;

    dir = lookup_path(path);
    if (!dir || !(dir->mode & S_IFDIR))
        return -1;

    /* إضافة . و .. */
    entries[0].inode = dir->inode;
    strcpy(entries[0].name, ".");
    entries[0].type = FS_TYPE_DIR;
    entries[0].size = 0;
    count++;

    /* إيجاد .. */
    if (dir) {
        entries[1].inode = dir->parent_inode;
        strcpy(entries[1].name, "..");
        entries[1].type = FS_TYPE_DIR;
        entries[1].size = 0;
        count++;
    }

    /* قراءة الملفات في المجلد */
    for (i = 0; i < MAX_FILES && count < max_entries; i++) {
        if (g_files[i].in_use &&
            g_files[i].parent_inode == dir->inode &&
            g_files[i].inode != dir->inode) {
            entries[count].inode = g_files[i].inode;
            strcpy(entries[count].name, g_files[i].name);
            entries[count].type = (g_files[i].mode & S_IFDIR) ? FS_TYPE_DIR : FS_TYPE_FILE;
            entries[count].size = g_files[i].size;
            count++;
        }
    }

    return count;
}

/* ============================================================
   fs_open - فتح ملف
   (مستخرج من open.c - do_filp_open)
   ============================================================ */
int fs_open(const char *path)
{
    ram_file_t *file;

    if (!path)
        return -1;

    file = lookup_path(path);
    if (!file)
        return -1;

    return (int)file->inode;  /* نستخدم inode كـ file descriptor */
}

/* ============================================================
   fs_read - قراءة ملف
   (مستخرج من read_write.c - vfs_read)
   ============================================================ */
int fs_read(int fd, char *buf, int count)
{
    ram_file_t *file;

    if (fd <= 0)
        return -1;

    /* إيجاد الملف بالـ inode */
    file = find_by_inode((uint32_t)fd);
    if (!file || !(file->mode & S_IFREG))
        return -1;

    /* قراءة المحتوى */
    int to_read = count;
    if (to_read > (int)file->size)
        to_read = (int)file->size;

    memcpy(buf, file->content, to_read);

    return to_read;
}

/* ============================================================
   fs_mkdir - إنشاء مجلد
   (مستخرج من namei.c - vfs_mkdir)
   ============================================================ */
int fs_mkdir(const char *path)
{
    uint32_t parent_ino;
    char dirname[MAX_NAME];
    int i;

    if (!path)
        return -1;

    if (resolve_parent_and_name(path, &parent_ino, dirname) < 0)
        return -1;

    /* التحقق من عدم وجود الملف */
    if (find_by_name(parent_ino, dirname))
        return -1;

    /* إيجاد مكان فارغ */
    for (i = 0; i < MAX_FILES; i++) {
        if (!g_files[i].in_use) {
            g_files[i].in_use = true;
            g_files[i].inode = g_next_inode++;
            g_files[i].parent_inode = parent_ino;
            g_files[i].mode = S_IFDIR | S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH;
            g_files[i].size = 0;
            g_files[i].uid = 0;
            g_files[i].gid = 0;
            strcpy(g_files[i].name, dirname);
            return 0;
        }
    }

    return -1;  /* لا يوجد مكان */
}

/* ============================================================
   fs_create - إنشاء ملف
   (مستخرج من open.c - do_filp_open مع O_CREAT)
   ============================================================ */
int fs_create(const char *path, const char *content)
{
    uint32_t parent_ino;
    char filename[MAX_NAME];
    int i;

    if (!path)
        return -1;

    if (resolve_parent_and_name(path, &parent_ino, filename) < 0)
        return -1;

    /* التحقق من عدم وجود الملف */
    if (find_by_name(parent_ino, filename))
        return -1;

    /* إيجاد مكان فارغ */
    for (i = 0; i < MAX_FILES; i++) {
        if (!g_files[i].in_use) {
            g_files[i].in_use = true;
            g_files[i].inode = g_next_inode++;
            g_files[i].parent_inode = parent_ino;
            g_files[i].mode = S_IFREG | S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH;
            g_files[i].size = content ? strlen(content) : 0;
            g_files[i].uid = 0;
            g_files[i].gid = 0;
            strcpy(g_files[i].name, filename);
            if (content)
                strcpy(g_files[i].content, content);
            else
                g_files[i].content[0] = '\0';
            return 0;
        }
    }

    return -1;
}

int fs_write(const char *path, const char *content)
{
    ram_file_t *file;
    int content_len;

    if (!path || !content)
        return -1;

    file = lookup_path(path);
    if (!file)
        return fs_create(path, content);

    if (!(file->mode & S_IFREG))
        return -1;

    content_len = strlen(content);
    if (content_len >= MAX_CONTENT)
        content_len = MAX_CONTENT - 1;

    memcpy(file->content, content, content_len);
    file->content[content_len] = '\0';
    file->size = (uint32_t)content_len;
    return 0;
}

int fs_delete(const char *path)
{
    ram_file_t *file;
    int i;

    file = lookup_path(path);
    if (!file || file->inode == 1)
        return -1;

    if (file->mode & S_IFDIR) {
        for (i = 0; i < MAX_FILES; i++) {
            if (g_files[i].in_use && g_files[i].parent_inode == file->inode && g_files[i].inode != file->inode)
                return -1;
        }
    }

    memset(file, 0, sizeof(*file));
    return 0;
}

int fs_chmod(const char *path, uint32_t mode)
{
    ram_file_t *file;

    file = lookup_path(path);
    if (!file) {
        return -1;
    }

    file->mode = (uint16_t)((file->mode & S_IFMT) | (mode & 0777));
    return 0;
}

int fs_chown(const char *path, uint32_t uid, uint32_t gid)
{
    ram_file_t *file;

    file = lookup_path(path);
    if (!file) {
        return -1;
    }

    if (uid != 0xFFFFFFFF) {
        file->uid = uid;
    }

    if (gid != 0xFFFFFFFF) {
        file->gid = gid;
    }

    return 0;
}
