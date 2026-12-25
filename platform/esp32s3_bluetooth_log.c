#include "esp32s3_bluetooth_log.h"

#include "esp32s3.h"

#include "host/ble_gap.h"
#include "host/ble_hs.h"
#include "host/ble_hs_adv.h"
#include "host/ble_hs_id.h"
#include "host/util/util.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define NZ_BLUETOOTH_LOG_DEVICE_CAPACITY 96u
#define NZ_BLUETOOTH_LOG_NAME_SIZE 48u
#define NZ_BLUETOOTH_LOG_ADDRESS_TEXT_SIZE 18u
#define NZ_BLUETOOTH_LOG_SIGNAL_TEXT_SIZE 24u
#define NZ_BLUETOOTH_LOG_SCAN_INTERVAL 320u
#define NZ_BLUETOOTH_LOG_SCAN_WINDOW 32u

typedef struct {
    bool in_use;
    ble_addr_t address;
    char name[NZ_BLUETOOTH_LOG_NAME_SIZE];
    int8_t rssi;
} nz_bluetooth_log_device_t;

static const char *TAG = "NezhaBT";
static portMUX_TYPE s_bluetooth_log_lock = portMUX_INITIALIZER_UNLOCKED;
static nz_bluetooth_log_device_t s_bluetooth_log_devices[NZ_BLUETOOTH_LOG_DEVICE_CAPACITY];
static size_t s_bluetooth_log_next_eviction;
static uint8_t s_bluetooth_log_own_address[6];
static bool s_bluetooth_log_own_address_valid;
static bool s_bluetooth_log_synced;
static bool s_bluetooth_log_started;

static void nz_bluetooth_log_format_address(const uint8_t address[6], char *text, size_t capacity) {
    (void) snprintf(text,
                    capacity,
                    "%02X:%02X:%02X:%02X:%02X:%02X",
                    (unsigned) address[5],
                    (unsigned) address[4],
                    (unsigned) address[3],
                    (unsigned) address[2],
                    (unsigned) address[1],
                    (unsigned) address[0]);
}

static const char *nz_bluetooth_log_address_type_text(uint8_t type) {
    switch (type) {
        case BLE_ADDR_PUBLIC:
            return "公共";
        case BLE_ADDR_RANDOM:
            return "随机";
        case BLE_ADDR_PUBLIC_ID:
            return "公共身份";
        case BLE_ADDR_RANDOM_ID:
            return "随机身份";
        default:
            return "未知";
    }
}

static void nz_bluetooth_log_emit_device(const nz_bluetooth_log_device_t *device) {
    char address_text[NZ_BLUETOOTH_LOG_ADDRESS_TEXT_SIZE];
    char signal_text[NZ_BLUETOOTH_LOG_SIGNAL_TEXT_SIZE];
    const char *name = device->name[0] != '\0' ? device->name : "未广播";

    nz_bluetooth_log_format_address(device->address.val, address_text, sizeof(address_text));
    if (device->rssi == 127) {
        (void) snprintf(signal_text, sizeof(signal_text), "不可用");
    } else {
        (void) snprintf(signal_text, sizeof(signal_text), "%d dBm", (int) device->rssi);
    }
    ESP_LOGI(TAG,
             "蓝牙设备：地址=%s，地址类型=%s，名称=%s，信号强度=%s",
             address_text,
             nz_bluetooth_log_address_type_text(device->address.type),
             name,
             signal_text);
}

static void nz_bluetooth_log_update_device(const struct ble_gap_disc_desc *disc) {
    struct ble_hs_adv_fields fields;
    nz_bluetooth_log_device_t local_device;
    char name[NZ_BLUETOOTH_LOG_NAME_SIZE];
    bool should_log = false;
    size_t slot = NZ_BLUETOOTH_LOG_DEVICE_CAPACITY;

    memset(&fields, 0, sizeof(fields));
    memset(name, 0, sizeof(name));
    memset(&local_device, 0, sizeof(local_device));
    if (ble_hs_adv_parse_fields(&fields, disc->data, disc->length_data) == 0 &&
        fields.name != NULL && fields.name_len > 0u) {
        size_t name_length = fields.name_len;

        if (name_length >= sizeof(name)) {
            name_length = sizeof(name) - 1u;
        }
        memcpy(name, fields.name, name_length);
        name[name_length] = '\0';
    }

    portENTER_CRITICAL(&s_bluetooth_log_lock);
    for (size_t index = 0; index < NZ_BLUETOOTH_LOG_DEVICE_CAPACITY; ++index) {
        if (s_bluetooth_log_devices[index].in_use &&
            ble_addr_cmp(&s_bluetooth_log_devices[index].address, &disc->addr) == 0) {
            slot = index;
            break;
        }
    }
    if (slot < NZ_BLUETOOTH_LOG_DEVICE_CAPACITY) {
        nz_bluetooth_log_device_t *device = &s_bluetooth_log_devices[slot];

        if (name[0] != '\0' && strcmp(device->name, name) != 0) {
            memcpy(device->name, name, sizeof(device->name));
            should_log = true;
        }
        device->rssi = disc->rssi;
    } else {
        for (size_t index = 0; index < NZ_BLUETOOTH_LOG_DEVICE_CAPACITY; ++index) {
            if (!s_bluetooth_log_devices[index].in_use) {
                slot = index;
                break;
            }
        }
        if (slot == NZ_BLUETOOTH_LOG_DEVICE_CAPACITY) {
            slot = s_bluetooth_log_next_eviction;
            s_bluetooth_log_next_eviction =
                (s_bluetooth_log_next_eviction + 1u) % NZ_BLUETOOTH_LOG_DEVICE_CAPACITY;
        }
        memset(&s_bluetooth_log_devices[slot], 0, sizeof(s_bluetooth_log_devices[slot]));
        s_bluetooth_log_devices[slot].in_use = true;
        s_bluetooth_log_devices[slot].address = disc->addr;
        s_bluetooth_log_devices[slot].rssi = disc->rssi;
        memcpy(s_bluetooth_log_devices[slot].name, name, sizeof(name));
        should_log = true;
    }
    if (slot < NZ_BLUETOOTH_LOG_DEVICE_CAPACITY) {
        local_device = s_bluetooth_log_devices[slot];
    }
    portEXIT_CRITICAL(&s_bluetooth_log_lock);

    if (should_log && local_device.in_use) {
        nz_bluetooth_log_emit_device(&local_device);
    }
}

static int nz_bluetooth_log_gap_event(struct ble_gap_event *event, void *argument) {
    (void) argument;

    if (event == NULL) {
        return 0;
    }
    if (event->type == BLE_GAP_EVENT_DISC) {
        nz_bluetooth_log_update_device(&event->disc);
    } else if (event->type == BLE_GAP_EVENT_DISC_COMPLETE) {
        ESP_LOGW(TAG, "蓝牙扫描已结束");
    }
    return 0;
}

static void nz_bluetooth_log_start_scan(void) {
    struct ble_gap_disc_params parameters;
    uint8_t own_address_type = 0;
    int result;

    result = ble_hs_id_infer_auto(0, &own_address_type);
    if (result != 0) {
        ESP_LOGW(TAG, "蓝牙扫描：无法确定本机地址类型：%d", result);
        return;
    }
    memset(&parameters, 0, sizeof(parameters));
    parameters.passive = 1;
    parameters.filter_duplicates = 1;
    parameters.itvl = NZ_BLUETOOTH_LOG_SCAN_INTERVAL;
    parameters.window = NZ_BLUETOOTH_LOG_SCAN_WINDOW;
    result = ble_gap_disc(own_address_type,
                          BLE_HS_FOREVER,
                          &parameters,
                          nz_bluetooth_log_gap_event,
                          NULL);
    if (result == 0) {
        ESP_LOGI(TAG, "蓝牙扫描：已启动（BLE 被动扫描）");
    } else if (result != BLE_HS_EALREADY) {
        ESP_LOGW(TAG, "蓝牙扫描启动失败：%d", result);
    }
}

static void nz_bluetooth_log_on_sync(void) {
    uint8_t own_address[6] = {0};
    uint8_t own_address_type = 0;
    bool own_address_valid = false;
    int result;

    result = ble_hs_util_ensure_addr(0);
    if (result == 0) {
        result = ble_hs_id_infer_auto(0, &own_address_type);
    }
    if (result == 0) {
        result = ble_hs_id_copy_addr(own_address_type, own_address, NULL);
        if (result == 0) {
            own_address_valid = true;
        }
    }
    portENTER_CRITICAL(&s_bluetooth_log_lock);
    s_bluetooth_log_synced = true;
    s_bluetooth_log_own_address_valid = own_address_valid;
    if (own_address_valid) {
        memcpy(s_bluetooth_log_own_address, own_address, sizeof(s_bluetooth_log_own_address));
    }
    portEXIT_CRITICAL(&s_bluetooth_log_lock);
    if (!own_address_valid) {
        ESP_LOGW(TAG, "读取本机蓝牙地址失败：%d", result);
    }
    nz_esp32s3_bluetooth_log_report();
    nz_bluetooth_log_start_scan();
}

static void nz_bluetooth_log_on_reset(int reason) {
    portENTER_CRITICAL(&s_bluetooth_log_lock);
    memset(s_bluetooth_log_devices, 0, sizeof(s_bluetooth_log_devices));
    s_bluetooth_log_next_eviction = 0;
    memset(s_bluetooth_log_own_address, 0, sizeof(s_bluetooth_log_own_address));
    s_bluetooth_log_own_address_valid = false;
    s_bluetooth_log_synced = false;
    portEXIT_CRITICAL(&s_bluetooth_log_lock);
    ESP_LOGW(TAG, "蓝牙主机已复位：%d", reason);
}

static void nz_bluetooth_log_host_task(void *argument) {
    (void) argument;
    nimble_port_run();
    nimble_port_freertos_deinit();
}

void nz_esp32s3_bluetooth_log_report(void) {
    bool synced;
    bool own_address_valid;
    uint8_t own_address[6];
    size_t device_count = 0;

    portENTER_CRITICAL(&s_bluetooth_log_lock);
    synced = s_bluetooth_log_synced;
    own_address_valid = s_bluetooth_log_own_address_valid;
    memcpy(own_address, s_bluetooth_log_own_address, sizeof(own_address));
    for (size_t index = 0; index < NZ_BLUETOOTH_LOG_DEVICE_CAPACITY; ++index) {
        if (s_bluetooth_log_devices[index].in_use) {
            ++device_count;
        }
    }
    portEXIT_CRITICAL(&s_bluetooth_log_lock);
    if (!synced) {
        ESP_LOGI(TAG, "蓝牙扫描：尚未就绪");
        return;
    }
    if (own_address_valid) {
        char address_text[NZ_BLUETOOTH_LOG_ADDRESS_TEXT_SIZE];

        nz_bluetooth_log_format_address(own_address, address_text, sizeof(address_text));
        ESP_LOGI(TAG, "蓝牙地址：本机（BLE）=%s", address_text);
    }
    if (device_count == 0u) {
        ESP_LOGI(TAG, "蓝牙设备：0 个（扫描中）");
        return;
    }
    ESP_LOGI(TAG, "蓝牙设备：%u 个", (unsigned) device_count);
    for (size_t index = 0; index < NZ_BLUETOOTH_LOG_DEVICE_CAPACITY; ++index) {
        nz_bluetooth_log_device_t device;

        portENTER_CRITICAL(&s_bluetooth_log_lock);
        device = s_bluetooth_log_devices[index];
        portEXIT_CRITICAL(&s_bluetooth_log_lock);
        if (device.in_use) {
            nz_bluetooth_log_emit_device(&device);
        }
    }
}

void nz_esp32s3_bluetooth_log_init(void) {
    esp_err_t result;

    if (s_bluetooth_log_started) {
        nz_esp32s3_bluetooth_log_report();
        return;
    }
    memset(s_bluetooth_log_devices, 0, sizeof(s_bluetooth_log_devices));
    s_bluetooth_log_next_eviction = 0;
    ESP_LOGI(TAG, "蓝牙日志：正在初始化 BLE 扫描");
    result = nimble_port_init();
    if (result != ESP_OK) {
        ESP_LOGE(TAG, "蓝牙初始化失败：%s", esp_err_to_name(result));
        return;
    }
    ble_hs_cfg.reset_cb = nz_bluetooth_log_on_reset;
    ble_hs_cfg.sync_cb = nz_bluetooth_log_on_sync;
    s_bluetooth_log_started = true;
    nimble_port_freertos_init(nz_bluetooth_log_host_task);
}
