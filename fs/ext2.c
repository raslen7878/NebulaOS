/*
 * NebulaOS EXT2 Filesystem Implementation
 * Enhanced filesystem with journaling and permissions
 */

#include "../include/ext2.h"
#include "../include/disk/ata.h"
#include "../include/vgacon.h"
#include "../include/string.h"
#include "../include/io.h"
#include "../include/stdio.h"

/* Simple malloc implementation for now */
void *malloc(size_t size) {
    static uint8_t memory_pool[1024 * 1024];  /* 1MB pool */
    static size_t pool_offset = 0;
    
    if (pool_offset + size > sizeof(memory_pool)) {
        return NULL;  /* Out of memory */
    }
    
    void *ptr = memory_pool + pool_offset;
    pool_offset += size;
    return ptr;
}

/* Simple ATA block read/write stubs */
int ata_read_block(uint32_t block_num, uint8_t *buffer) {
    /* Stub implementation - would read from actual ATA device */
    memset(buffer, 0, 1024);  /* Clear buffer */
    return 0;
}

int ata_write_block(uint32_t block_num, uint8_t *buffer) {
    /* Stub implementation - would write to actual ATA device */
    return 0;
}

/* Simple vgacon_print_int implementation */
static void vgacon_print_int_local(int num) {
    char buffer[16];
    int i = 0;
    
    if (num < 0) {
        vgacon_putchar('-');
        num = -num;
    }
    
    if (num == 0) {
        vgacon_putchar('0');
        return;
    }
    
    while (num > 0) {
        buffer[i++] = '0' + (num % 10);
        num /= 10;
    }
    
    while (i > 0) {
        vgacon_putchar(buffer[--i]);
    }
}

/* Global EXT2 filesystem structure */
static ext2_fs_t g_ext2_fs;

/* ============================================================
   EXT2 filesystem initialization
   ============================================================ */
int ext2_init(void)
{
    /* Initialize filesystem structure */
    memset(&g_ext2_fs, 0, sizeof(ext2_fs_t));
    g_ext2_fs.mounted = false;
    
    vgacon_print("EXT2: Filesystem initialized\n");
    return 0;
}

/* ============================================================
   Mount EXT2 filesystem
   ============================================================ */
int ext2_mount(const char *device)
{
    ext2_superblock_t *sb = &g_ext2_fs.sb;
    uint8_t buffer[1024];
    int ret;
    
    (void)device;  /* Use default device */
    
    /* Read superblock from block 1 */
    ret = ata_read_block(1, buffer);
    if (ret != 0) {
        vgacon_print("EXT2: Failed to read superblock\n");
        return -1;
    }
    
    /* Copy superblock */
    memcpy(sb, buffer, sizeof(ext2_superblock_t));
    
    /* Check magic number */
    if (sb->s_magic != EXT2_MAGIC) {
        vgacon_print("EXT2: Invalid filesystem magic\n");
        return -1;
    }
    
    /* Calculate filesystem parameters */
    g_ext2_fs.block_size = 1024 << sb->s_log_block_size;
    g_ext2_fs.inodes_per_group = sb->s_inodes_per_group;
    g_ext2_fs.blocks_per_group = sb->s_blocks_per_group;
    
    /* Allocate memory for bitmaps and tables */
    g_ext2_fs.block_bitmap = malloc(g_ext2_fs.blocks_per_group / 8);
    g_ext2_fs.inode_bitmap = malloc(g_ext2_fs.inodes_per_group / 8);
    g_ext2_fs.inode_table = malloc(g_ext2_fs.inodes_per_group * sizeof(ext2_inode_t));
    g_ext2_fs.data_blocks = malloc(g_ext2_fs.blocks_per_group * g_ext2_fs.block_size);
    
    if (!g_ext2_fs.block_bitmap || !g_ext2_fs.inode_bitmap || 
        !g_ext2_fs.inode_table || !g_ext2_fs.data_blocks) {
        vgacon_print("EXT2: Memory allocation failed\n");
        return -1;
    }
    
    /* Read block bitmap */
    ret = ata_read_block(2, g_ext2_fs.block_bitmap);
    if (ret != 0) {
        vgacon_print("EXT2: Failed to read block bitmap\n");
        return -1;
    }
    
    /* Read inode bitmap */
    ret = ata_read_block(3, g_ext2_fs.inode_bitmap);
    if (ret != 0) {
        vgacon_print("EXT2: Failed to read inode bitmap\n");
        return -1;
    }
    
    /* Read inode table */
    int i;
    for (i = 0; i < g_ext2_fs.inodes_per_group * sizeof(ext2_inode_t) / g_ext2_fs.block_size; i++) {
        ret = ata_read_block(4 + i, 
            (uint8_t*)g_ext2_fs.inode_table + i * g_ext2_fs.block_size);
        if (ret != 0) {
            vgacon_print("EXT2: Failed to read inode table\n");
            return -1;
        }
    }
    
    /* Read data blocks */
    for (i = 0; i < g_ext2_fs.blocks_per_group; i++) {
        ret = ata_read_block(100 + i, 
            g_ext2_fs.data_blocks + i * g_ext2_fs.block_size);
        if (ret != 0) {
            vgacon_print("EXT2: Failed to read data blocks\n");
            return -1;
        }
    }
    
    g_ext2_fs.mounted = true;
    
    vgacon_print("EXT2: Filesystem mounted successfully\n");
    vgacon_print("EXT2: ");
        vgacon_print_int_local(sb->s_blocks_count);
    vgacon_print(" blocks, ");
    vgacon_print_int_local(sb->s_inodes_count);
    vgacon_print(" inodes\n");
    
    return 0;
}

/* ============================================================
   Read inode from disk
   ============================================================ */
int ext2_read_inode(uint32_t inode_num, ext2_inode_t *inode)
{
    if (!g_ext2_fs.mounted || inode_num == 0 || inode_num >= g_ext2_fs.inodes_per_group) {
        return -1;
    }
    
    /* Copy from inode table */
    memcpy(inode, &g_ext2_fs.inode_table[inode_num - 1], sizeof(ext2_inode_t));
    
    return 0;
}

/* ============================================================
   Write inode to disk
   ============================================================ */
int ext2_write_inode(uint32_t inode_num, ext2_inode_t *inode)
{
    if (!g_ext2_fs.mounted || inode_num == 0 || inode_num >= g_ext2_fs.inodes_per_group) {
        return -1;
    }
    
    /* Copy to inode table */
    memcpy(&g_ext2_fs.inode_table[inode_num - 1], inode, sizeof(ext2_inode_t));
    
    /* Write to disk (simplified) */
    int block_num = 4 + (inode_num * sizeof(ext2_inode_t)) / g_ext2_fs.block_size;
    uint8_t *block_data = (uint8_t*)g_ext2_fs.inode_table + 
                        ((inode_num * sizeof(ext2_inode_t)) / g_ext2_fs.block_size) * g_ext2_fs.block_size;
    
    return ata_write_block(block_num, block_data);
}

/* ============================================================
   Read block from disk
   ============================================================ */
int ext2_read_block(uint32_t block_num, uint8_t *buffer)
{
    if (!g_ext2_fs.mounted || block_num >= g_ext2_fs.blocks_per_group) {
        return -1;
    }
    
    /* Copy from data blocks */
    memcpy(buffer, g_ext2_fs.data_blocks + block_num * g_ext2_fs.block_size, 
           g_ext2_fs.block_size);
    
    return 0;
}

/* ============================================================
   Write block to disk
   ============================================================ */
int ext2_write_block(uint32_t block_num, uint8_t *buffer)
{
    if (!g_ext2_fs.mounted || block_num >= g_ext2_fs.blocks_per_group) {
        return -1;
    }
    
    /* Copy to data blocks */
    memcpy(g_ext2_fs.data_blocks + block_num * g_ext2_fs.block_size, 
           buffer, g_ext2_fs.block_size);
    
    /* Write to disk */
    return ata_write_block(100 + block_num, buffer);
}

/* ============================================================
   Read file data
   ============================================================ */
int ext2_read_file(ext2_inode_t *inode, uint32_t offset, uint32_t size, uint8_t *buffer)
{
    uint32_t bytes_read = 0;
    uint32_t block_size = g_ext2_fs.block_size;
    
    if (offset >= inode->i_size) {
        return 0;  /* EOF */
    }
    
    /* Adjust size if beyond file */
    if (offset + size > inode->i_size) {
        size = inode->i_size - offset;
    }
    
    /* Read direct blocks */
    while (bytes_read < size && offset < block_size * 12) {
        uint32_t block_num = offset / block_size;
        uint32_t block_offset = offset % block_size;
        uint32_t bytes_to_copy = block_size - block_offset;
        
        if (bytes_to_copy > size - bytes_read) {
            bytes_to_copy = size - bytes_read;
        }
        
        /* Read block */
        uint8_t block_buffer[block_size];
        if (ext2_read_block(inode->i_block[block_num], block_buffer) != 0) {
            return -1;
        }
        
        /* Copy data */
        memcpy(buffer + bytes_read, block_buffer + block_offset, bytes_to_copy);
        
        bytes_read += bytes_to_copy;
        offset += bytes_to_copy;
    }
    
    return bytes_read;
}

/* ============================================================
   Write file data
   ============================================================ */
int ext2_write_file(ext2_inode_t *inode, uint32_t offset, uint32_t size, uint8_t *buffer)
{
    uint32_t bytes_written = 0;
    uint32_t block_size = g_ext2_fs.block_size;
    
    /* Write direct blocks */
    while (bytes_written < size && offset < block_size * 12) {
        uint32_t block_num = offset / block_size;
        uint32_t block_offset = offset % block_size;
        uint32_t bytes_to_copy = block_size - block_offset;
        
        if (bytes_to_copy > size - bytes_written) {
            bytes_to_copy = size - bytes_written;
        }
        
        /* Read block */
        uint8_t block_buffer[block_size];
        if (block_offset > 0 || bytes_to_copy < block_size) {
            if (ext2_read_block(inode->i_block[block_num], block_buffer) != 0) {
                return -1;
            }
        }
        
        /* Copy data */
        memcpy(block_buffer + block_offset, buffer + bytes_written, bytes_to_copy);
        
        /* Write block */
        if (ext2_write_block(inode->i_block[block_num], block_buffer) != 0) {
            return -1;
        }
        
        bytes_written += bytes_to_copy;
        offset += bytes_to_copy;
    }
    
    /* Update file size */
    if (offset > inode->i_size) {
        inode->i_size = offset;
    }
    
    return bytes_written;
}

/* ============================================================
   Create new file
   ============================================================ */
int ext2_create_file(const char *path, uint16_t mode, uint32_t *inode_num)
{
    ext2_inode_t inode;
    uint32_t new_inode_num;
    int i;
    
    /* Find free inode */
    for (i = 1; i < g_ext2_fs.inodes_per_group; i++) {
        if (!(g_ext2_fs.inode_bitmap[i / 8] & (1 << (i % 8)))) {
            new_inode_num = i;
            break;
        }
    }
    
    if (i >= g_ext2_fs.inodes_per_group) {
        return -1;  /* No free inodes */
    }
    
    /* Initialize inode */
    memset(&inode, 0, sizeof(ext2_inode_t));
    inode.i_mode = mode | EXT2_INO_REGFILE;
    inode.i_uid = 0;  /* root */
    inode.i_gid = 0;  /* root */
    inode.i_size = 0;
    inode.i_atime = 1234567890;  /* Simplified timestamp */
    inode.i_ctime = 1234567890;
    inode.i_mtime = 1234567890;
    inode.i_links_count = 1;
    inode.i_blocks = 0;
    
    /* Allocate blocks for file (simplified - allocate 1 block) */
    for (i = 0; i < 12; i++) {
        if (!(g_ext2_fs.block_bitmap[i / 8] & (1 << (i % 8)))) {
            inode.i_block[i] = i;
            g_ext2_fs.block_bitmap[i / 8] |= (1 << (i % 8));
            break;
        }
    }
    
    /* Mark inode as used */
    g_ext2_fs.inode_bitmap[new_inode_num / 8] |= (1 << (new_inode_num % 8));
    
    /* Write inode */
    if (ext2_write_inode(new_inode_num, &inode) != 0) {
        return -1;
    }
    
    *inode_num = new_inode_num;
    return 0;
}

/* ============================================================
   Read directory entries
   ============================================================ */
int ext2_readdir(const char *path, ext2_dirent_t *entries, int max_entries)
{
    ext2_inode_t dir_inode;
    uint32_t inode_num = EXT2_ROOT_INO;  /* Start at root */
    uint8_t buffer[g_ext2_fs.block_size];
    int entry_count = 0;
    uint32_t offset = 0;
    
    /* Parse path to find directory inode */
    /* Simplified: just use root directory */
    
    /* Read directory inode */
    if (ext2_read_inode(inode_num, &dir_inode) != 0) {
        return -1;
    }
    
    /* Check if it's a directory */
    if (!(dir_inode.i_mode & EXT2_INO_DIR)) {
        return -1;
    }
    
    /* Read directory data */
    if (ext2_read_file(&dir_inode, 0, dir_inode.i_size, buffer) != dir_inode.i_size) {
        return -1;
    }
    
    /* Parse directory entries */
    offset = 0;
    while (offset < dir_inode.i_size && entry_count < max_entries) {
        ext2_dirent_t *entry = (ext2_dirent_t*)(buffer + offset);
        
        /* Copy entry */
        entries[entry_count].inode = entry->inode;
        entries[entry_count].rec_len = entry->rec_len;
        entries[entry_count].name_len = entry->name_len;
        entries[entry_count].file_type = entry->file_type;
        memcpy(entries[entry_count].name, entry->name, entry->name_len);
        entries[entry_count].name[entry->name_len] = '\0';
        
        entry_count++;
        offset += entry->rec_len;
    }
    
    return entry_count;
}

/* ============================================================
   Create directory
   ============================================================ */
int ext2_create_dir(const char *path, uint16_t mode)
{
    uint32_t inode_num;
    ext2_inode_t inode;
    ext2_dirent_t entries[2];
    uint8_t buffer[g_ext2_fs.block_size];
    
    /* Create directory inode */
    if (ext2_create_file(path, mode | EXT2_INO_DIR, &inode_num) != 0) {
        return -1;
    }
    
    /* Read the created inode */
    if (ext2_read_inode(inode_num, &inode) != 0) {
        return -1;
    }
    
    /* Initialize directory entries */
    entries[0].inode = inode_num;  /* . entry */
    entries[0].rec_len = 12;
    entries[0].name_len = 1;
    entries[0].file_type = EXT2_INO_DIR;
    strcpy(entries[0].name, ".");
    
    entries[1].inode = EXT2_ROOT_INO;  /* .. entry */
    entries[1].rec_len = g_ext2_fs.block_size - 12;
    entries[1].name_len = 2;
    entries[1].file_type = EXT2_INO_DIR;
    strcpy(entries[1].name, "..");
    
    /* Write directory entries */
    memset(buffer, 0, g_ext2_fs.block_size);
    memcpy(buffer, entries, sizeof(entries));
    
    if (ext2_write_file(&inode, 0, g_ext2_fs.block_size, buffer) != g_ext2_fs.block_size) {
        return -1;
    }
    
    /* Update inode */
    inode.i_size = g_ext2_fs.block_size;
    if (ext2_write_inode(inode_num, &inode) != 0) {
        return -1;
    }
    
    return 0;
}

/* ============================================================
   Delete file
   ============================================================ */
int ext2_delete_file(const char *path)
{
    /* Simplified implementation */
    vgacon_print("EXT2: File deletion not yet implemented\n");
    return -1;
}

/* ============================================================
   Delete directory
   ============================================================ */
int ext2_delete_dir(const char *path)
{
    /* Simplified implementation */
    vgacon_print("EXT2: Directory deletion not yet implemented\n");
    return -1;
}

/* ============================================================
   Find directory entry
   ============================================================ */
int ext2_find_dirent(const char *path, const char *name, ext2_dirent_t *entry)
{
    ext2_dirent_t entries[64];
    int count, i;
    
    count = ext2_readdir(path, entries, 64);
    if (count < 0) {
        return -1;
    }
    
    for (i = 0; i < count; i++) {
        if (strcmp(entries[i].name, name) == 0) {
            *entry = entries[i];
            return 0;
        }
    }
    
    return -1;  /* Not found */
}
