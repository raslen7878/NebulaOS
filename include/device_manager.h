/*
 *  NebulaOS Device Manager Header
 *
 *  تعريفات إدارة الأجهزة والمحركات
 */

#ifndef DEVICE_MANAGER_H
#define DEVICE_MANAGER_H

#include "types.h"

/* Device types */
#define DEVICE_TYPE_BLOCK     1
#define DEVICE_TYPE_CHAR      2
#define DEVICE_TYPE_NETWORK   3

/* Device operations structure */
typedef struct device_operations {
    int (*open)(struct device *dev);
    int (*close)(struct device *dev);
    int (*read)(struct device *dev, void *buffer, size_t size);
    int (*write)(struct device *dev, const void *buffer, size_t size);
    int (*ioctl)(struct device *dev, int cmd, void *arg);
} device_operations_t;

/* Device structure (opaque) */
typedef struct device device_t;

/* Device manager functions */
int device_manager_init(void);
int device_manager_register_block_device(const char *name, int major, int minor);
int device_manager_register_char_device(const char *name, int major, int minor);
int device_manager_register_network_device(const char *name, int major, int minor);
int device_manager_unregister_device(const char *name);
device_t* device_manager_find_device(const char *name);
device_t* device_manager_find_device_by_major_minor(int major, int minor);
int device_manager_set_operations(const char *name, device_operations_t *ops);
device_operations_t* device_manager_get_operations(const char *name);
int device_manager_open_device(const char *name);
int device_manager_close_device(const char *name);
int device_manager_read_device(const char *name, void *buffer, size_t size);
int device_manager_write_device(const char *name, const void *buffer, size_t size);
int device_manager_ioctl_device(const char *name, int cmd, void *arg);
void device_manager_list_devices(void);
int device_manager_get_device_count(void);
int device_manager_get_device_info(const char *name, int *type, int *major, int *minor);

#endif /* DEVICE_MANAGER_H */