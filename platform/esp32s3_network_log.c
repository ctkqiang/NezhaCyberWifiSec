#include "esp32s3_network_log.h"

#include "esp32s3.h"

#include <esp_wifi_ap_get_sta_list.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define NZ_NETWORK_LOG_IPV6_CAPACITY 8u
#define NZ_NETWORK_LOG_MAC_TEXT_SIZE 18u

typedef struct {
    const char *key;
    const char *label;
} nz_network_log_interface_t;

static const char *TAG = "NezhaIP";
static const nz_network_log_interface_t s_network_log_interfaces[] = {
    {"WIFI_AP_DEF", "无线热点"},
    {"WIFI_STA_DEF", "无线终端"},
};
static bool s_network_log_registered;

static void nz_network_log_format_mac(const uint8_t mac[6], char *text, size_t capacity) {
    (void) snprintf(text,
                    capacity,
                    "%02X:%02X:%02X:%02X:%02X:%02X",
                    (unsigned) mac[0],
                    (unsigned) mac[1],
                    (unsigned) mac[2],
                    (unsigned) mac[3],
                    (unsigned) mac[4],
                    (unsigned) mac[5]);
}

static void nz_network_log_interface_ipv6(const char *label,
                                          const char *key,
                                          esp_netif_t *network_interface) {
    esp_ip6_addr_t addresses[NZ_NETWORK_LOG_IPV6_CAPACITY];
    int address_count;

    memset(addresses, 0, sizeof(addresses));
    address_count = esp_netif_get_all_ip6(network_interface, addresses);
    if (address_count <= 0) {
        return;
    }
    if (address_count > (int) NZ_NETWORK_LOG_IPV6_CAPACITY) {
        address_count = (int) NZ_NETWORK_LOG_IPV6_CAPACITY;
    }
    for (int index = 0; index < address_count; ++index) {
        ESP_LOGI(TAG, "网络地址：%s（%s）IPv6=" IPV6STR, label, key, IPV62STR(addresses[index]));
    }
}

static void nz_network_log_interface(const nz_network_log_interface_t *interface) {
    esp_netif_t *network_interface;
    esp_netif_ip_info_t ip_info;
    esp_err_t result;

    network_interface = esp_netif_get_handle_from_ifkey(interface->key);
    if (network_interface == NULL) {
        ESP_LOGI(TAG, "网络地址：%s（%s）接口不存在", interface->label, interface->key);
        return;
    }
    memset(&ip_info, 0, sizeof(ip_info));
    result = esp_netif_get_ip_info(network_interface, &ip_info);
    if (result != ESP_OK) {
        ESP_LOGW(TAG,
                 "网络地址：%s（%s）读取失败：%s",
                 interface->label,
                 interface->key,
                 esp_err_to_name(result));
    } else if (ip_info.ip.addr == 0u) {
        ESP_LOGI(TAG, "网络地址：%s（%s）IPv4=未分配", interface->label, interface->key);
    } else {
        ESP_LOGI(TAG,
                 "网络地址：%s（%s）IPv4=" IPSTR "，掩码=" IPSTR "，网关=" IPSTR,
                 interface->label,
                 interface->key,
                 IP2STR(&ip_info.ip),
                 IP2STR(&ip_info.netmask),
                 IP2STR(&ip_info.gw));
    }
    nz_network_log_interface_ipv6(interface->label, interface->key, network_interface);
}

static void nz_network_log_clients(void) {
    wifi_sta_list_t station_list;
    wifi_sta_mac_ip_list_t station_address_list;
    esp_err_t result;
    char mac_text[NZ_NETWORK_LOG_MAC_TEXT_SIZE];

    memset(&station_list, 0, sizeof(station_list));
    result = esp_wifi_ap_get_sta_list(&station_list);
    if (result != ESP_OK) {
        ESP_LOGW(TAG, "已连接客户端：读取失败：%s", esp_err_to_name(result));
        return;
    }
    if (station_list.num <= 0) {
        ESP_LOGI(TAG, "已连接客户端：0 个");
        return;
    }
    memset(&station_address_list, 0, sizeof(station_address_list));
    result = esp_wifi_ap_get_sta_list_with_ip(&station_list, &station_address_list);
    if (result != ESP_OK) {
        ESP_LOGW(TAG, "已连接客户端：读取地址失败：%s", esp_err_to_name(result));
        return;
    }
    ESP_LOGI(TAG, "已连接客户端：%d 个", station_address_list.num);
    for (int index = 0; index < station_address_list.num; ++index) {
        esp_netif_pair_mac_ip_t *client = &station_address_list.sta[index];

        nz_network_log_format_mac(client->mac, mac_text, sizeof(mac_text));
        if (client->ip.addr == 0u) {
            ESP_LOGI(TAG, "客户端地址：终端地址=%s，IPv4=未分配", mac_text);
        } else {
            ESP_LOGI(TAG, "客户端地址：终端地址=%s，IPv4=" IPSTR, mac_text, IP2STR(&client->ip));
        }
    }
}

void nz_esp32s3_network_log_report(void) {
    for (size_t index = 0;
         index < sizeof(s_network_log_interfaces) / sizeof(s_network_log_interfaces[0]);
         ++index) {
        nz_network_log_interface(&s_network_log_interfaces[index]);
    }
    nz_network_log_clients();
}

static void nz_network_log_event_handler(void *argument,
                                         esp_event_base_t event_base,
                                         int32_t event_id,
                                         void *event_data) {
    char mac_text[NZ_NETWORK_LOG_MAC_TEXT_SIZE];

    (void) argument;
    if (event_base != IP_EVENT || event_data == NULL) {
        return;
    }
    if (event_id == IP_EVENT_AP_STAIPASSIGNED) {
        const ip_event_ap_staipassigned_t *assigned = event_data;

        nz_network_log_format_mac(assigned->mac, mac_text, sizeof(mac_text));
        if (assigned->ip.addr == 0u) {
            ESP_LOGI(TAG, "客户端获取地址：终端地址=%s，IPv4=未分配", mac_text);
        } else {
            ESP_LOGI(TAG,
                     "客户端获取地址：终端地址=%s，IPv4=" IPSTR,
                     mac_text,
                     IP2STR(&assigned->ip));
        }
    } else if (event_id == IP_EVENT_STA_GOT_IP) {
        const ip_event_got_ip_t *got_address = event_data;

        ESP_LOGI(TAG,
                 "无线终端获取地址：IPv4=" IPSTR "，掩码=" IPSTR "，网关=" IPSTR,
                 IP2STR(&got_address->ip_info.ip),
                 IP2STR(&got_address->ip_info.netmask),
                 IP2STR(&got_address->ip_info.gw));
    } else if (event_id == IP_EVENT_STA_LOST_IP) {
        ESP_LOGW(TAG, "无线终端丢失 IPv4 地址");
    }
}

void nz_esp32s3_network_log_init(void) {
    esp_err_t result;

    if (!s_network_log_registered) {
        result = esp_event_handler_register(IP_EVENT,
                                            ESP_EVENT_ANY_ID,
                                            nz_network_log_event_handler,
                                            NULL);
        if (result == ESP_OK) {
            s_network_log_registered = true;
        } else {
            ESP_LOGW(TAG, "注册 IP 事件失败：%s", esp_err_to_name(result));
        }
    }
    nz_esp32s3_network_log_report();
}
