package xin.ctkqiang.cyber.console.ui.console

enum class ConnectionPhase {
    PROBING,
    AWAITING_PERMISSION,
    PERMISSION_DENIED,
    CONNECTING,
    ONLINE,
    RECOVERING,
    RESTARTING,
    UNAVAILABLE,
    BOOTLOADER,
}
