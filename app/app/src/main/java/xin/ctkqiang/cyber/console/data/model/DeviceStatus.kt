package xin.ctkqiang.cyber.console.data.model

data class DeviceStatus(
    val portalState: String,
    val networkName: String,
    val deviceAddress: String,
    val channel: Int,
    val scanning: Boolean,
    val scanCount: Int,
    val attackActive: Boolean,
    val attackNetworkName: String,
    val attackAccessPointAddress: String,
    val attackChannel: Int,
    val attackClientAddress: String,
    val attackBroadcast: Boolean,
    val attackSecondsLeft: Int,
    val attackFramesSent: Int,
    val attackFramesFailed: Int,
    val rawDeauthEnabled: Boolean,
    val activeTransmissionEnabled: Boolean,
    val indicatorMode: String,
    val message: String,
)
