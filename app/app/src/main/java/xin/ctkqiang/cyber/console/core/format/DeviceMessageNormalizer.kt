package xin.ctkqiang.cyber.console.core.format

object DeviceMessageNormalizer {
    private val deauthPattern = Regex("deauth", RegexOption.IGNORE_CASE)
    private val chineseSpacingPattern = Regex("(?<=[\\u3400-\\u9FFF]) +(?=[\\u3400-\\u9FFF])")

    fun normalize(message: String): String {
        var normalized = message.trim()
        normalized = normalized.replace("RAW_DEAUTH", "原始反认证")
        normalized = normalized.replace("ACTIVE_TX", "主动发送")
        normalized = deauthPattern.replace(normalized, "反认证")
        normalized = normalized.replace("Wi-Fi", "无线网络")
        normalized = normalized.replace("WiFi", "无线网络")
        normalized = normalized.replace("终端 MAC", "终端地址")
        normalized = normalized.replace("SSID", "网络名称")
        normalized = normalized.replace("BSSID", "接入点地址")
        normalized = normalized.replace("RSSI", "信号强度")
        normalized = normalized.replace("MAC", "终端地址")
        normalized = chineseSpacingPattern.replace(normalized, "")
        return normalized
    }
}
