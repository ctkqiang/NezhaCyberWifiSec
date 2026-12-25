# 固件镜像目录

发布流水线在创建 GitHub Release 后，会把每个版本的完整刷写镜像与校验和镜像到 `docs/firmware/<tag>/`，供网页刷写器从同源站点加载（浏览器无法直接跨域读取 GitHub Release 资产）。

- `NezhaCyberWifiSec-<tag>-full-flash.bin`：完整刷写镜像，写入地址 `0x0`
- `NezhaCyberWifiSec-<tag>-sha256sums.txt`：SHA-256 校验和

GitLab Release 的构建产物则通过 GitLab API 的 CORS 端点直接从 Release 下载。
