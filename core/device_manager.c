/*
 *  NebulaOS Device Manager
 *
 *  إدارة الأجهزة والمحركات
 */

#include "device_manager.h"
#include "string.h"
#include "system.h"
#include "logging.h"

/* Define the concrete device structure (device_operations_t comes from header) */
struct device {
    char name[32];
    int type;
    int major;
    int minor;
    void *private_data;
    device_operations_t *ops;
    struct device *next;
};

/* ============================================================
   Device Types
   ============================================================ */
#define DEVICE_TYPE_BLOCK     1
#define DEVICE_TYPE_CHAR      2
#define DEVICE_TYPE_NETWORK   3

/* ============================================================
   Global Device List
   ============================================================ */
#define MAX_DEVICES 64
static device_t *g_device_list = NULL;
static int g_device_count = 0;

/* ============================================================
   device_manager_init - تهيئة مدير الأجهزة
   ============================================================ */
int device_manager_init(void)
{
    g_device_list = NULL;
    g_device_count = 0;

    logging_log(LOG_INFO, LOG_KERN, "Device manager initialized");

    /* Register built-in devices */
    device_manager_register_block_device("ramdisk", 1, 0);
    device_manager_register_char_device("console", 4, 0);
    device_manager_register_char_device("null", 1, 3);
    device_manager_register_char_device("zero", 1, 5);

    return 0;
}

/* ============================================================
   device_manager_register_block_device - تسجيل جهاز block
   ============================================================ */
int device_manager_register_block_device(const char *name, int major, int minor)
{
    device_t *dev;

    if (g_device_count >= MAX_DEVICES) {
        logging_log(LOG_ERR, LOG_KERN, "Maximum device count reached");
        return -1;
    }

    dev = (device_t*)kmalloc(sizeof(device_t));
    if (!dev) {
        logging_log(LOG_ERR, LOG_KERN, "Failed to allocate device structure");
        return -1;
    }

    memset(dev, 0, sizeof(device_t));
    strncpy(dev->name, name, sizeof(dev->name) - 1);
    dev->type = DEVICE_TYPE_BLOCK;
    dev->major = major;
    dev->minor = minor;
    dev->ops = NULL; /* Will be set by device driver */
    dev->next = g_device_list;

    g_device_list = dev;
    g_device_count++;

    logging_vlog(LOG_INFO, LOG_KERN, "Registered block device: %s (%d:%d)", name, major, minor);

    return 0;
}

/* ============================================================
   device_manager_register_char_device - تسجيل جهاز character
   ============================================================ */
int device_manager_register_char_device(const char *name, int major, int minor)
{
    device_t *dev;

    if (g_device_count >= MAX_DEVICES) {
        logging_log(LOG_ERR, LOG_KERN, "Maximum device count reached");
        return -1;
    }

    dev = (device_t*)kmalloc(sizeof(device_t));
    if (!dev) {
        logging_log(LOG_ERR, LOG_KERN, "Failed to allocate device structure");
        return -1;
    }

    memset(dev, 0, sizeof(device_t));
    strncpy(dev->name, name, sizeof(dev->name) - 1);
    dev->type = DEVICE_TYPE_CHAR;
    dev->major = major;
    dev->minor = minor;
    dev->ops = NULL; /* Will be set by device driver */
    dev->next = g_device_list;

    g_device_list = dev;
    g_device_count++;

    logging_vlog(LOG_INFO, LOG_KERN, "Registered char device: %s (%d:%d)", name, major, minor);

    return 0;
}

/* ============================================================
   device_manager_register_network_device - تسجيل جهاز network
   ============================================================ */
int device_manager_register_network_device(const char *name, int major, int minor)
{
    device_t *dev;

    if (g_device_count >= MAX_DEVICES) {
        logging_log(LOG_ERR, LOG_KERN, "Maximum device count reached");
        return -1;
    }

    dev = (device_t*)kmalloc(sizeof(device_t));
    if (!dev) {
        logging_log(LOG_ERR, LOG_KERN, "Failed to allocate device structure");
        return -1;
    }

    memset(dev, 0, sizeof(device_t));
    strncpy(dev->name, name, sizeof(dev->name) - 1);
    dev->type = DEVICE_TYPE_NETWORK;
    dev->major = major;
    dev->minor = minor;
    dev->ops = NULL; /* Will be set by device driver */
    dev->next = g_device_list;

    g_device_list = dev;
    g_device_count++;

    logging_vlog(LOG_INFO, LOG_KERN, "Registered network device: %s (%d:%d)", name, major, minor);

    return 0;
}

/* ============================================================
   device_manager_unregister_device - إلغاء تسجيل جهاز
   ============================================================ */
int device_manager_unregister_device(const char *name)
{
    device_t *dev = g_device_list;
    device_t *prev = NULL;

    while (dev) {
        if (strcmp(dev->name, name) == 0) {
            if (prev) {
                prev->next = dev->next;
            } else {
                g_device_list = dev->next;
            }

            kfree(dev);
            g_device_count--;

            logging_vlog(LOG_INFO, LOG_KERN, "Unregistered device: %s", name);
            return 0;
        }

        prev = dev;
        dev = dev->next;
    }

    logging_vlog(LOG_WARNING, LOG_KERN, "Device not found for unregister: %s", name);
    return -1;
}

/* ============================================================
   device_manager_find_device - البحث عن جهاز
   ============================================================ */
device_t* device_manager_find_device(const char *name)
{
    device_t *dev = g_device_list;

    while (dev) {
        if (strcmp(dev->name, name) == 0) {
            return dev;
        }
        dev = dev->next;
    }

    return NULL;
}

/* ============================================================
   device_manager_find_device_by_major_minor - البحث بالأرقام
   ============================================================ */
device_t* device_manager_find_device_by_major_minor(int major, int minor)
{
    device_t *dev = g_device_list;

    while (dev) {
        if (dev->major == major && dev->minor == minor) {
            return dev;
        }
        dev = dev->next;
    }

    return NULL;
}

/* ============================================================
   device_manager_set_operations - تعيين operations للجهاز
   ============================================================ */
int device_manager_set_operations(const char *name, device_operations_t *ops)
{
    device_t *dev = device_manager_find_device(name);

    if (!dev) {
        logging_vlog(LOG_ERR, LOG_KERN, "Device not found: %s", name);
        return -1;
    }

    dev->ops = ops;
    logging_vlog(LOG_INFO, LOG_KERN, "Operations set for device: %s", name);

    return 0;
}

/* ============================================================
   device_manager_get_operations - الحصول على operations
   ============================================================ */
device_operations_t* device_manager_get_operations(const char *name)
{
    device_t *dev = device_manager_find_device(name);

    if (!dev) {
        return NULL;
    }

    return dev->ops;
}

/* ============================================================
   device_manager_open_device - فتح جهاز
   ============================================================ */
int device_manager_open_device(const char *name)
{
    device_t *dev = device_manager_find_device(name);

    if (!dev) {
        logging_vlog(LOG_ERR, LOG_KERN, "Device not found: %s", name);
        return -1;
    }

    if (!dev->ops || !dev->ops->open) {
        logging_vlog(LOG_ERR, LOG_KERN, "No open operation for device: %s", name);
        return -1;
    }

    return dev->ops->open(dev);
}

/* ============================================================
   device_manager_close_device - إغلاق جهاز
   ============================================================ */
int device_manager_close_device(const char *name)
{
    device_t *dev = device_manager_find_device(name);

    if (!dev) {
        logging_vlog(LOG_ERR, LOG_KERN, "Device not found: %s", name);
        return -1;
    }

    if (!dev->ops || !dev->ops->close) {
        logging_vlog(LOG_WARNING, LOG_KERN, "No close operation for device: %s", name);
        return 0;
    }

    return dev->ops->close(dev);
}

/* ============================================================
   device_manager_read_device - قراءة من جهاز
   ============================================================ */
int device_manager_read_device(const char *name, void *buffer, size_t size)
{
    device_t *dev = device_manager_find_device(name);

    if (!dev) {
        logging_vlog(LOG_ERR, LOG_KERN, "Device not found: %s", name);
        return -1;
    }

    if (!dev->ops || !dev->ops->read) {
        logging_vlog(LOG_ERR, LOG_KERN, "No read operation for device: %s", name);
        return -1;
    }

    return dev->ops->read(dev, buffer, size);
}

/* ============================================================
   device_manager_write_device - كتابة لجهاز
   ============================================================ */
int device_manager_write_device(const char *name, const void *buffer, size_t size)
{
    device_t *dev = device_manager_find_device(name);

    if (!dev) {
        logging_vlog(LOG_ERR, LOG_KERN, "Device not found: %s", name);
        return -1;
    }

    if (!dev->ops || !dev->ops->write) {
        logging_vlog(LOG_ERR, LOG_KERN, "No write operation for device: %s", name);
        return -1;
    }

    return dev->ops->write(dev, buffer, size);
}

/* ============================================================
   device_manager_ioctl_device - إرسال ioctl لجهاز
   ============================================================ */
int device_manager_ioctl_device(const char *name, int cmd, void *arg)
{
    device_t *dev = device_manager_find_device(name);

    if (!dev) {
        logging_vlog(LOG_ERR, LOG_KERN, "Device not found: %s", name);
        return -1;
    }

    if (!dev->ops || !dev->ops->ioctl) {
        logging_vlog(LOG_ERR, LOG_KERN, "No ioctl operation for device: %s", name);
        return -1;
    }

    return dev->ops->ioctl(dev, cmd, arg);
}

/* ============================================================
   device_manager_list_devices - عرض قائمة الأجهزة
   ============================================================ */
void device_manager_list_devices(void)
{
    device_t *dev = g_device_list;
    const char *type_str;

    logging_log(LOG_INFO, LOG_KERN, "Device list:");

    while (dev) {
        switch (dev->type) {
            case DEVICE_TYPE_BLOCK: type_str = "block"; break;
            case DEVICE_TYPE_CHAR: type_str = "char"; break;
            case DEVICE_TYPE_NETWORK: type_str = "network"; break;
            default: type_str = "unknown"; break;
        }

        logging_vlog(LOG_INFO, LOG_KERN, "  %s: %s (%d:%d)",
                    type_str, dev->name, dev->major, dev->minor);

        dev = dev->next;
    }
}

/* ============================================================
   device_manager_get_device_count - عدد الأجهزة
   ============================================================ */
int device_manager_get_device_count(void)
{
    return g_device_count;
}

/* ============================================================
   device_manager_get_device_info - معلومات الجهاز
   ============================================================ */
int device_manager_get_device_info(const char *name, int *type, int *major, int *minor)
{
    device_t *dev = device_manager_find_device(name);

    if (!dev) {
        return -1;
    }

    if (type) *type = dev->type;
    if (major) *major = dev->major;
    if (minor) *minor = dev->minor;

    return 0;
}