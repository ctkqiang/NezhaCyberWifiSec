package xin.ctkqiang.cyber.console.data.model

data class BluetoothSnapshot(
    val devices: List<BluetoothDevice>,
    val attack: BluetoothAttackStatus,
)
