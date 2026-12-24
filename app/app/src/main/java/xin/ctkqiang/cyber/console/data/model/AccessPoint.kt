package xin.ctkqiang.cyber.console.data.model

data class AccessPoint(
    val index: Int,
    val networkName: String,
    val accessPointAddress: String,
    val channel: Int,
    val signalStrengthDbm: Int?,
    val secure: Boolean,
)
