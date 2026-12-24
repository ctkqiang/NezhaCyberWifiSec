#include "nz_selftest.h"

#include "test_support.h"

#include <stdio.h>

int nz_selftest_run(void) {
    (void) printf("NezhaCyberWifiSec 宿主机纯 C11 自测\n");

    (void) printf("[1/5] 802.11 管理帧解析与构帧\n");
    nz_test_80211();
    (void) printf("[2/5] SPSC RX 环与信道调度\n");
    nz_test_ring_hopper();
    (void) printf("[3/5] 允许清单、门控与预算\n");
    nz_test_lab();
    (void) printf("[4/5] 引擎编排与驱动边界\n");
    nz_test_engine();
    (void) printf("[5/5] 隔离控制接口\n");
    nz_test_control();

    (void) printf("总计: %d 项检查, %d 项失败\n", nz_test_checks, nz_test_failures);
    if (nz_test_failures == 0) {
        (void) printf("结果: PASS\n");
        return 0;
    }
    (void) printf("结果: FAIL\n");
    return 1;
}
