package xin.ctkqiang.cyber.console.ui.console

sealed interface ConsoleEvent {
    data class RequestWifiPermission(val permissionNames: List<String>) : ConsoleEvent

    data object OpenApplicationSettings : ConsoleEvent
}
