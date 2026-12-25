#ifndef NZ_PORTAL_H
#define NZ_PORTAL_H

#include "nz_config.h"
#include "nz_types.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define NZ_PORTAL_MAX_ACCESS_POINTS 16u
#define NZ_PORTAL_SSID_MAX_LENGTH 32u
#define NZ_PORTAL_MESSAGE_MAX_LENGTH 127u
#define NZ_PORTAL_MIN_ATTACK_SECONDS 5u
#define NZ_PORTAL_MAX_ATTACK_SECONDS 60u
#define NZ_PORTAL_DEFAULT_ATTACK_SECONDS 15u
#define NZ_PORTAL_DEAUTH_INTERVAL_MILLISECONDS 100u

typedef struct {
    char ssid[NZ_PORTAL_SSID_MAX_LENGTH + 1u];
    nz_mac_address_t bssid;
    uint8_t channel;
    int8_t rssi;
    bool encrypted;
} nz_portal_access_point_t;

typedef struct {
    bool active;
    size_t access_point_index;
    char ssid[NZ_PORTAL_SSID_MAX_LENGTH + 1u];
    nz_mac_address_t bssid;
    nz_mac_address_t station;
    bool broadcast;
    uint8_t channel;
    uint32_t started_time_milliseconds;
    uint32_t ends_time_milliseconds;
    uint32_t next_send_time_milliseconds;
    uint32_t frames_sent;
    uint32_t frames_failed;
} nz_portal_attack_t;

typedef struct {
    bool scanning;
    bool scan_requested;
    bool attack_stop_requested;
    bool scan_completed;
    size_t access_point_count;
    nz_portal_access_point_t access_points[NZ_PORTAL_MAX_ACCESS_POINTS];
    nz_portal_attack_t attack;
    uint8_t current_channel;
    char message[NZ_PORTAL_MESSAGE_MAX_LENGTH + 1u];
} nz_portal_t;

void nz_portal_init(nz_portal_t *portal);
void nz_portal_set_message(nz_portal_t *portal, const char *message);
void nz_portal_set_scan_results(nz_portal_t *portal,
                                const nz_portal_access_point_t *access_points,
                                size_t count);
nz_result_t nz_portal_begin_attack(nz_portal_t *portal,
                                   size_t access_point_index,
                                   const nz_mac_address_t *station,
                                   uint32_t seconds,
                                   uint32_t current_time_milliseconds);
void nz_portal_end_attack(nz_portal_t *portal);
bool nz_portal_attack_due(const nz_portal_t *portal, uint32_t current_time_milliseconds);
bool nz_portal_attack_expired(const nz_portal_t *portal, uint32_t current_time_milliseconds);
size_t nz_portal_json_escape(char *output, size_t capacity, const char *input);
size_t nz_portal_format_status_json(const nz_portal_t *portal,
                                    bool raw_deauth_enabled,
                                    bool active_transmit_enabled,
                                    uint32_t current_time_milliseconds,
                                    char *output,
                                    size_t capacity);
size_t nz_portal_format_access_points_json(const nz_portal_t *portal,
                                           char *output,
                                           size_t capacity);
size_t nz_portal_format_result_json(bool success,
                                    const char *message,
                                    char *output,
                                    size_t capacity);

#endif
