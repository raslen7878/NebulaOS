/*
 * NebulaOS EXT2 Filesystem Support
 * Enhanced filesystem with better features
 */

#ifndef NEBULA_EXT2_H
#define NEBULA_EXT2_H

#include <types.h>

/* EXT2 constants */
#define EXT2_MAGIC            0xEF53
#define EXT2_ROOT_INO        2
#define EXT2_MAX_FILENAME_LEN 255
#define EXT2_BLOCK_SIZE       1024

/* EXT2 inode types */
#define EXT2_INO_FIFO        0x1000
#define EXT2_INO_CHRDEV      0x2000
#define EXT2_INO_DIR         0x4000
#define EXT2_INO_BLKDEV      0x6000
#define EXT2_INO_REGFILE     0x8000
#define EXT2_INO_SYMLINK     0xA000
#define EXT2_INO_SOCK        0xC000

/* EXT2 superblock structure */
typedef struct {
    uint32_t s_inodes_count;        /* Total inodes */
    uint32_t s_blocks_count;        /* Total blocks */
    uint32_t s_r_blocks_count;      /* Reserved blocks */
    uint32_t s_free_blocks_count;   /* Free blocks */
    uint32_t s_free_inodes_count;   /* Free inodes */
    uint32_t s_first_data_block;   /* First data block */
    uint32_t s_log_block_size;      /* Block size */
    uint32_t s_log_frag_size;       /* Fragment size */
    uint32_t s_blocks_per_group;    /* Blocks per group */
    uint32_t s_inodes_per_group;    /* Inodes per group */
    uint32_t s_mtime;               /* Mount time */
    uint32_t s_wtime;               /* Write time */
    uint16_t s_mnt_count;           /* Mount count */
    uint16_t s_max_mnt_count;       /* Max mount count */
    uint16_t s_magic;               /* Magic number */
    uint16_t s_state;               /* Filesystem state */
    uint16_t s_errors;              /* Error handling */
    uint16_t s_minor_rev_level;      /* Minor revision */
    uint32_t s_lastcheck;           /* Last check time */
    uint32_t s_checkinterval;        /* Check interval */
    uint32_t s_creator_os;          /* Creator OS */
    uint32_t s_rev_level;           /* Revision level */
    uint16_t s_def_resuid;          /* Default UID */
    uint16_t s_def_resgid;          /* Default GID */
    /* ... more fields ... */
} __attribute__((packed)) ext2_superblock_t;

/* EXT2 inode structure */
typedef struct {
    uint16_t i_mode;                /* File mode */
    uint16_t i_uid;                 /* User ID */
    uint32_t i_size;                /* File size */
    uint32_t i_atime;               /* Access time */
    uint32_t i_ctime;               /* Creation time */
    uint32_t i_mtime;               /* Modification time */
    uint32_t i_dtime;               /* Deletion time */
    uint16_t i_gid;                 /* Group ID */
    uint16_t i_links_count;          /* Links count */
    uint32_t i_blocks;              /* Blocks count */
    uint32_t i_flags;               /* File flags */
    uint32_t i_reserved1;            /* Reserved */
    uint32_t i_block[15];           /* Block pointers */
    uint32_t i_generation;           /* Generation */
    uint32_t i_file_acl;             /* File ACL */
    uint32_t i_dir_acl;             /* Directory ACL */
    uint32_t i_faddr;               /* Fragment address */
    /* ... more fields ... */
} __attribute__((packed)) ext2_inode_t;

/* EXT2 directory entry */
typedef struct {
    uint32_t inode;                 /* Inode number */
    uint16_t rec_len;               /* Record length */
    uint8_t  name_len;              /* Name length */
    uint8_t  file_type;             /* File type */
    char     name[EXT2_MAX_FILENAME_LEN]; /* Name */
} __attribute__((packed)) ext2_dirent_t;

/* EXT2 filesystem structure */
typedef struct {
    ext2_superblock_t sb;           /* Superblock */
    uint8_t *block_bitmap;          /* Block bitmap */
    uint8_t *inode_bitmap;          /* Inode bitmap */
    ext2_inode_t *inode_table;      /* Inode table */
    uint8_t *data_blocks;           /* Data blocks */
    uint32_t block_size;            /* Block size */
    uint32_t inodes_per_group;      /* Inodes per group */
    uint32_t blocks_per_group;       /* Blocks per group */
    bool mounted;                   /* Mount status */
} ext2_fs_t;

/* EXT2 functions */
int ext2_init(void);
int ext2_mount(const char *device);
int ext2_read_inode(uint32_t inode_num, ext2_inode_t *inode);
int ext2_write_inode(uint32_t inode_num, ext2_inode_t *inode);
int ext2_read_block(uint32_t block_num, uint8_t *buffer);
int ext2_write_block(uint32_t block_num, uint8_t *buffer);
int ext2_read_file(ext2_inode_t *inode, uint32_t offset, uint32_t size, uint8_t *buffer);
int ext2_write_file(ext2_inode_t *inode, uint32_t offset, uint32_t size, uint8_t *buffer);
int ext2_create_file(const char *path, uint16_t mode, uint32_t *inode_num);
int ext2_delete_file(const char *path);
int ext2_create_dir(const char *path, uint16_t mode);
int ext2_delete_dir(const char *path);
int ext2_readdir(const char *path, ext2_dirent_t *entries, int max_entries);
int ext2_find_dirent(const char *path, const char *name, ext2_dirent_t *entry);

#endif /* NEBULA_EXT2_H */
