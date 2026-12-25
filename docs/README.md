# 哪吒网络安全界面展示页

`index.html` 是「哪吒网络安全」的静态 HTML/CSS 展示页，采用 shadcn 风格的深色设计语言，集中展示终端、Web 门户、Android 终端、核心能力、架构与快速开始。

- `index.html`：页面结构与文案
- `styles.css`：深色视觉系统、响应式布局与标签页样式
- `app.js`：界面标签切换与命令复制
- `screenshots/`：已脱敏的界面截图
- `assets/wechat-donation.png`：支持区微信捐赠二维码
- 根目录 `../assets/logo.png`：README logo

## 预览

直接在浏览器打开 `docs/index.html`，或从仓库根目录启动本地服务：

```bash
python3 -m http.server 8000 --directory docs
```

然后访问 `http://localhost:8000/`。

## GitLab Pages

默认分支会通过 `.gitlab-ci.yml` 的 `pages` job 调用 `scripts/ci/build_pages.sh`，把 `docs/` 与 `assets/` 构建到 `public/` 并发布为 GitLab Pages：<https://ctkqiang.gitlab.io/nezhacyberwifisec/>。

线上展示页（GitHub Pages 自定义域名）：<https://ctkqiang.xin/NezhaCyberWifiSec/>。`docs/assets/` 内已包含展示页所需二维码，因此无论直接发布 `docs/` 还是运行 Pages 构建，图片路径都能正确解析。

## 支持区

页面底部展示微信捐赠二维码；README 顶部使用 `assets/logo.png`，支持块与 README 使用同一张二维码。

## 脱敏说明

界面截图不包含真实 SSID、BSSID、BLE 地址、MAC 地址或扫描结果。串口终端为脱敏日志示意；Web 门户中的接入点名称、地址、信道、信号强度与安全类型均已隐藏；Android 终端的扫描与 BLE 数量以占位符表示。
