package xin.ctkqiang.cyber.console.data.network

data class WirelessLinkSignal(
    val sequence: Long = 0L,
    val phase: WirelessLinkPhase = WirelessLinkPhase.IDLE,
)
