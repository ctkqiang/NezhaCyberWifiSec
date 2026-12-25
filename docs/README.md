# 哪吒网络安全界面展示页

`index.html` 是「哪吒网络安全」的静态 HTML/CSS 展示页，采用 shadcn 风格的深色设计语言，集中展示终端、Web 门户、Android 终端、核心能力、架构与快速开始。

- `index.html`：页面结构与文案
- `styles.css`：深色视觉系统、响应式布局与标签页样式
- `app.js`：界面标签切换与命令复制
- `install.html` / `install.css` / `install.js`：USB 串口网页刷写器：选择 GitHub / GitLab Release 版本、校验固件、连接 Web Serial，并在页面终端显示刷写日志
- `vendor/esptool-js-0.8.0.js`：本地化的 esptool-js 浏览器库（Apache-2.0，许可证见 `vendor/esptool-js-LICENSE.txt`）
- `firmware/`：发布流水线镜像的 full-flash 固件、校验和与 `releases.json` 静态 Release 清单
- `screenshots/`：已脱敏的界面截图（含网页刷写器 `installer.png`）
- `assets/wechat-donation.png`：支持区微信捐赠二维码
- 根目录 `../assets/logo.png`：README logo

## 预览

直接在浏览器打开 `docs/index.html`，或从仓库根目录启动本地服务：

```bash
python3 -m http.server 8000 --directory docs
```

然后访问 `http://localhost:8000/`。

## USB 串口刷写

`install.html` 使用 Web Serial 与 esptool-js 在浏览器内写入 ESP8266、ESP32 系列等 ESP 芯片（当前项目 Release 固件目标为 ESP32-S3；其他芯片使用适配的本地 full-flash 镜像）。页面通过 GitHub Releases API 与 GitLab Releases API 列出可选择的版本：

- GitHub Release：优先读取同源 `firmware/releases.json` 静态清单（避免 GitHub API 匿名限流），其中包含版本、SHA-256 digest 与镜像路径；固件从 `firmware/<tag>/` 同源镜像读取（GitHub Release 资产直链不允许跨域 fetch）。清单不可用时回退 GitHub Releases API。
- GitLab Release：通过 GitLab API 的 artifacts 端点读取并校验 `sha256sums.txt`。
- 页面终端会显示下载进度、SHA-256 校验、ROM 握手、Flash 写入与 MD5 校验等日志。
- 页面从镜像头识别目标芯片；当发布固件目标与已连接芯片不匹配时默认阻止写入，并提示使用匹配的本地镜像。高级选项可显式允许写入不匹配镜像。
- ESP8266 等非 ESP32 家族镜像按通用 ESP full-flash 处理；写入参数沿用镜像头，不再固定为 8MB / DIO / 80MHz。

## GitLab Pages

默认分支会通过 `.gitlab-ci.yml` 的 `pages` job 调用 `scripts/ci/build_pages.sh`，把 `docs/` 与 `assets/` 构建到 `public/` 并发布为 GitLab Pages：<https://ctkqiang.gitlab.io/nezhacyberwifisec/>。

线上展示页（GitHub Pages 自定义域名）：<https://ctkqiang.xin/NezhaCyberWifiSec/>。`docs/assets/` 内已包含展示页所需二维码，因此无论直接发布 `docs/` 还是运行 Pages 构建，图片路径都能正确解析。

## 支持区

页面底部展示微信捐赠二维码；README 顶部使用 `assets/logo.png`，支持块与 README 使用同一张二维码。

## 脱敏说明

界面截图不包含真实 SSID、BSSID、BLE 地址、MAC 地址或扫描结果。串口终端为脱敏日志示意；Web 门户中的接入点名称、地址、信道、信号强度与安全类型均已隐藏；Android 终端的扫描与 BLE 数量以占位符表示。
