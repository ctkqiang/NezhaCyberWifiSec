package xin.ctkqiang.cyber.console.ui.console

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import xin.ctkqiang.cyber.console.core.constants.ConsoleText
import xin.ctkqiang.cyber.console.core.format.ConsoleNumbers
import xin.ctkqiang.cyber.console.ui.theme.ConsolePalette
import xin.ctkqiang.cyber.console.ui.theme.ConsoleTypography

@Composable
fun ConsoleTelemetryBar(
    state: ConsoleUiState,
    modifier: Modifier = Modifier,
) {
    val status = state.deviceStatus
    val linkText = when (state.connectionPhase) {
        ConnectionPhase.ONLINE -> "已连接"
        ConnectionPhase.CONNECTING,
        ConnectionPhase.RECOVERING,
        ConnectionPhase.RESTARTING,
        -> "接入中"
        ConnectionPhase.PROBING -> "探测中"
        ConnectionPhase.AWAITING_PERMISSION -> "待授权"
        ConnectionPhase.PERMISSION_DENIED -> "无权限"
        ConnectionPhase.BOOTLOADER -> "BOOT"
        ConnectionPhase.UNAVAILABLE -> "未接入"
    }
    val linkColor = when (state.connectionPhase) {
        ConnectionPhase.ONLINE -> ConsolePalette.Success
        ConnectionPhase.PERMISSION_DENIED,
        ConnectionPhase.UNAVAILABLE,
        ConnectionPhase.BOOTLOADER,
        -> ConsolePalette.Danger
        else -> ConsolePalette.Warning
    }
    val transmitReady = status?.rawDeauthEnabled == true && status.activeTransmissionEnabled
    val transmitColor = when {
        status == null -> ConsolePalette.TextMuted
        transmitReady -> ConsolePalette.Success
        else -> ConsolePalette.Warning
    }
    val channelText = if (status != null) {
        ConsoleNumbers.formatChannel(status.channel)
    } else {
        ConsoleText.UNKNOWN_VALUE
    }
    val bleCountText = if (state.bluetoothLoaded) {
        state.bluetoothDevices.size.toString()
    } else {
        ConsoleText.UNKNOWN_VALUE
    }

    Column(modifier = modifier.fillMaxWidth().background(ConsolePalette.Background)) {
        Row(
            modifier = Modifier
                .fillMaxWidth()
                .padding(horizontal = 16.dp, vertical = 6.dp),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            TelemetryCell(
                label = "链路",
                value = linkText,
                valueColor = linkColor,
                modifier = Modifier.weight(1.2f),
            )
            TelemetryDivider()
            TelemetryCell(
                label = "信道",
                value = channelText,
                valueColor = ConsolePalette.TextPrimary,
                modifier = Modifier.weight(0.6f),
            )
            TelemetryDivider()
            TelemetryCell(
                label = "发射",
                value = when {
                    status == null -> ConsoleText.UNKNOWN_VALUE
                    transmitReady -> "就绪"
                    else -> "受限"
                },
                valueColor = transmitColor,
                modifier = Modifier.weight(0.8f),
            )
            TelemetryDivider()
            TelemetryCell(
                label = "BLE",
                value = bleCountText,
                valueColor = if (state.bluetoothLoaded) ConsolePalette.Accent else ConsolePalette.TextMuted,
                modifier = Modifier.weight(0.7f),
            )
        }
        HorizontalDivider(thickness = 1.dp, color = ConsolePalette.Border)
    }
}

@Composable
private fun TelemetryCell(
    label: String,
    value: String,
    valueColor: Color,
    modifier: Modifier = Modifier,
) {
    Column(modifier = modifier) {
        Text(
            text = label,
            style = ConsoleTypography.footer,
            color = ConsolePalette.TextMuted,
            maxLines = 1,
        )
        Spacer(Modifier.height(1.dp))
        Text(
            text = value,
            style = ConsoleTypography.badge,
            color = valueColor,
            maxLines = 1,
        )
    }
}

@Composable
private fun TelemetryDivider() {
    Box(
        modifier = Modifier
            .padding(horizontal = 8.dp)
            .width(1.dp)
            .height(24.dp)
            .background(ConsolePalette.Border),
    )
}
