package xin.ctkqiang.cyber.console.data.model

data class BluetoothAttackStatus(
    val active: Boolean,
    val targetAddress: String,
    val targetName: String,
    val targetAddressType: Int,
    val secondsLeft: Int,
    val attempts: Int,
    val connections: Int,
)
