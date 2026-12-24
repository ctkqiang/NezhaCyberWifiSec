package com.nezha.cyber.console.ui.console

import com.nezha.cyber.console.core.constants.ConsoleText
import com.nezha.cyber.console.core.constants.DeviceContract
import com.nezha.cyber.console.data.model.AccessPoint
import com.nezha.cyber.console.data.model.DeviceStatus
import com.nezha.cyber.console.data.model.LogLine
import com.nezha.cyber.console.data.model.LogStreamState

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
    val restartDialogVisible: Boolean = false,
    val restartRequestInFlight: Boolean = false,
    val notice: ConsoleNotice? = null,
    val logs: List<LogLine> = emptyList(),
    val logStreamState: LogStreamState = LogStreamState.DISCONNECTED,
    val logFollowEnabled: Boolean = true,
    val unreadLogLineCount: Int = 0,
    val logsCleared: Boolean = false,
)
