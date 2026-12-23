#ifndef NEZHA_CYBER_WIFISEC_H
#define NEZHA_CYBER_WIFISEC_H

/* 哪吒无线安全核心初始化入口 */
void nezha_wifisec_init(void);

/* 哪吒无线安全主循环调度钩子 */
void nezha_wifisec_loop(void);

#endif /* NEZHA_CYBER_WIFISEC_H */
