package xin.ctkqiang.cyber.console.ui.console

import xin.ctkqiang.cyber.console.core.constants.ConsoleText
import xin.ctkqiang.cyber.console.core.constants.DeviceContract
import xin.ctkqiang.cyber.console.data.model.AccessPoint
import xin.ctkqiang.cyber.console.data.model.BluetoothAttackStatus
import xin.ctkqiang.cyber.console.data.model.BluetoothDevice
import xin.ctkqiang.cyber.console.data.model.DeviceStatus
import xin.ctkqiang.cyber.console.data.model.LogLine
import xin.ctkqiang.cyber.console.data.model.LogStreamState

data class ConsoleUiState(
    val connectionPhase: ConnectionPhase = ConnectionPhase.PROBING,
    val connectionNote: String = ConsoleText.PROBING_CONNECTION,
    val deviceStatus: DeviceStatus? = null,
    val accessPoints: List<AccessPoint> = emptyList(),
    val selectedAccessPoint: AccessPoint? = null,
    val accessPointsLoaded: Boolean = false,
    val loadingAccessPoints: Boolean = false,
    val scanInProgress: Boolean = false,
    val clientAddressInput: String = "",
    val clientAddressError: String? = null,
    val durationSeconds: Int = DeviceContract.DEFAULT_DURATION_SECONDS,
    val startingAttack: Boolean = false,
    val stoppingAttack: Boolean = false,
    val bluetoothDevices: List<BluetoothDevice> = emptyList(),
    val selectedBluetoothDevice: BluetoothDevice? = null,
    val bluetoothAttack: BluetoothAttackStatus? = null,
    val bluetoothLoaded: Boolean = false,
    val bluetoothError: String? = null,
    val bluetoothDurationSeconds: Int = DeviceContract.DEFAULT_DURATION_SECONDS,
    val bluetoothStarting: Boolean = false,
    val bluetoothStopping: Boolean = false,
    val restartDialogVisible: Boolean = false,
    val restartRequestInFlight: Boolean = false,
    val bootDialogVisible: Boolean = false,
    val bootRequestInFlight: Boolean = false,
    val notice: ConsoleNotice? = null,
    val logs: List<LogLine> = emptyList(),
    val logStreamState: LogStreamState = LogStreamState.DISCONNECTED,
    val logFollowEnabled: Boolean = true,
    val unreadLogLineCount: Int = 0,
    val logsCleared: Boolean = false,
)
