#ifndef NEZHA_PLATFORM_ESP32S3_BLUETOOTH_LOG_H
#define NEZHA_PLATFORM_ESP32S3_BLUETOOTH_LOG_H

#include "nz_types.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define NZ_BLUETOOTH_LOG_NAME_SIZE 48u
#define NZ_BLUETOOTH_LOG_ADDRESS_TEXT_SIZE 18u
#define NZ_BLUETOOTH_LOG_SNAPSHOT_DEVICE_LIMIT 24u

typedef struct {
    char address[NZ_BLUETOOTH_LOG_ADDRESS_TEXT_SIZE];
    char name[NZ_BLUETOOTH_LOG_NAME_SIZE + 1u];
    uint8_t address_type;
    int8_t rssi;
    bool connectable;
} nz_bluetooth_log_device_snapshot_t;

typedef struct {
    bool active;
    char target_address[NZ_BLUETOOTH_LOG_ADDRESS_TEXT_SIZE];
    char target_name[NZ_BLUETOOTH_LOG_NAME_SIZE + 1u];
    uint8_t target_address_type;
    uint32_t seconds_left;
    uint32_t attempts;
    uint32_t connections;
} nz_bluetooth_log_attack_snapshot_t;

void nz_esp32s3_bluetooth_log_init(void);
void nz_esp32s3_bluetooth_log_report(void);
size_t nz_esp32s3_bluetooth_log_device_snapshot(nz_bluetooth_log_device_snapshot_t *devices,
                                                size_t capacity);
void nz_esp32s3_bluetooth_log_attack_snapshot(nz_bluetooth_log_attack_snapshot_t *snapshot);
nz_result_t nz_esp32s3_bluetooth_log_start_attack(const char *address,
                                                  unsigned address_type,
                                                  unsigned seconds);
bool nz_esp32s3_bluetooth_log_stop_attack(void);
bool nz_esp32s3_bluetooth_log_attack_is_active(void);

#endif
