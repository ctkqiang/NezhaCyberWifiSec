package xin.ctkqiang.cyber.console.data.model

data class BluetoothDevice(
    val address: String,
    val name: String,
    val addressType: Int,
    val signalStrengthDbm: Int?,
    val connectable: Boolean,
)
