#include "nz_selftest.h"

#include "test_support.h"

#include <stdio.h>

int nz_selftest_run(void) {
    (void) printf("NezhaCyberWifiSec 宿主机纯 C11 自测\n");

    (void) printf("[1/7] 802.11 管理帧解析与构帧\n");
    nz_test_80211();
    (void) printf("[2/7] 接收环与信道调度\n");
    nz_test_ring_hopper();
    (void) printf("[3/7] 允许清单、门控与预算\n");
    nz_test_lab();
    (void) printf("[4/7] 引擎编排与驱动边界\n");
    nz_test_engine();
    (void) printf("[5/7] 隔离控制接口\n");
    nz_test_control();
    (void) printf("[6/7] Wi-Fi 门户状态与 deauth 构帧\n");
    nz_test_portal();
    (void) printf("[7/7] 实时日志环形缓冲\n");
    nz_test_log_ring();

    (void) printf("总计：%d 项检查，%d 项失败\n", nz_test_checks, nz_test_failures);
    if (nz_test_failures == 0) {
        (void) printf("结果：通过\n");
        return 0;
    }
    (void) printf("结果：失败\n");
    return 1;
}
