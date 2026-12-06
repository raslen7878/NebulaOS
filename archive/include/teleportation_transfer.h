/*
 * NebulaOS Teleportation Transfer Header
 * 
 * Revolutionary instant file transfer system
 */

#ifndef NEBULA_TELEPORTATION_TRANSFER_H
#define NEBULA_TELEPORTATION_TRANSFER_H

#include <types.h>

/* Teleportation States */
typedef enum {
    TELEPORT_OFF = 0,         /* Off - no teleportation */
    TELEPORT_BASIC = 1,        /* Basic teleportation */
    TELEPORT_QUANTUM = 2,     /* Quantum teleportation */
    TELEPORT_DIMENSIONAL = 3,  /* Dimensional teleportation */
    TELEPORT_OMNISCIENT = 4    /* Omniscient teleportation */
} teleport_state_t;

/* Teleportation Protocols */
typedef enum {
    TELEPORT_PROTOCOL_CLASSIC = 0,    /* Classic quantum teleportation */
    TELEPORT_PROTOCOL_ENTANGLED = 1,  /* Entangled teleportation */
    TELEPORT_PROTOCOL_WORMHOLE = 2,   /* Wormhole teleportation */
    TELEPORT_PROTOCOL_DIMENSIONAL = 3, /* Dimensional teleportation */
    TELEPORT_PROTOCOL_OMNISCIENT = 4   /* Omniscient teleportation */
} teleport_protocol_t;

/* File Structure for Teleportation */
typedef struct {
    char filename[256];
    uint32_t file_size;
    uint8_t *data;
    uint32_t checksum;
    uint32_t quantum_signature;
    bool is_teleported;
    uint32_t teleportation_count;
    float teleportation_distance_km;
    uint64_t teleportation_timestamp;
} teleport_file_t;

/* Main Functions */
int teleportation_transfer_init(void);
int teleportation_get_status(void);
int teleportation_test_all_modes(void);

/* Teleportation Functions */
int teleportation_set_state(teleport_state_t state);
int teleportation_set_protocol(teleport_protocol_t protocol);
int teleport_file_instant(teleport_file_t *file, const char *destination);
teleport_file_t* create_teleport_file(const char *filename, uint8_t *data, uint32_t size);

/* Performance Metrics */
float teleportation_get_speed_gbps(void);
uint32_t teleportation_get_max_distance_km(void);

#endif /* NEBULA_TELEPORTATION_TRANSFER_H */
