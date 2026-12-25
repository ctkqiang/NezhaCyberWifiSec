package xin.ctkqiang.cyber.console.ui.console

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ExperimentalLayoutApi
import androidx.compose.foundation.layout.FlowRow
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import xin.ctkqiang.cyber.console.core.constants.ConsoleText
import xin.ctkqiang.cyber.console.core.constants.DeviceContract
import xin.ctkqiang.cyber.console.core.format.ConsoleNumbers
import xin.ctkqiang.cyber.console.core.format.DeviceMessageNormalizer
import xin.ctkqiang.cyber.console.ui.components.ConsolePanel
import xin.ctkqiang.cyber.console.ui.components.StatusStrip
import xin.ctkqiang.cyber.console.ui.components.TerminalButton
import xin.ctkqiang.cyber.console.ui.components.TerminalButtonTone
import xin.ctkqiang.cyber.console.ui.theme.ConsolePalette
import xin.ctkqiang.cyber.console.ui.theme.ConsoleTypography

@OptIn(ExperimentalLayoutApi::class)
@Composable
fun ConnectionPanel(
    state: ConsoleUiState,
    onRetryConnection: () -> Unit,
    onOpenSystemSettings: () -> Unit,
    onRequestRestart: () -> Unit,
    onRequestBoot: () -> Unit,
    modifier: Modifier = Modifier,
) {
    val status = state.deviceStatus
    val networkName = status?.networkName?.takeIf { it.isNotBlank() } ?: DeviceContract.NETWORK_NAME
    val deviceAddress = status?.deviceAddress?.takeIf { it.isNotBlank() } ?: DeviceContract.DEVICE_ADDRESS
    val channelText = if (status != null) {
        ConsoleNumbers.formatChannel(status.channel)
    } else {
        ConsoleText.UNKNOWN_VALUE
    }
    val resetButtonText = when {
        state.restartRequestInFlight -> ConsoleText.RESTART_BUTTON_PENDING
        state.connectionPhase == ConnectionPhase.RESTARTING -> ConsoleText.RESTART_BUTTON_RUNNING
        else -> ConsoleText.RESTART_BUTTON
    }
    val bootButtonText = if (state.bootRequestInFlight) {
        ConsoleText.BOOT_BUTTON_PENDING
    } else {
        ConsoleText.BOOT_BUTTON
    }
    val noteColor = connectionNoteColor(state.connectionPhase)
    val normalizedDeviceMessage = DeviceMessageNormalizer.normalize(status?.message.orEmpty())
    val hasDeviceMessage = normalizedDeviceMessage.isNotBlank()
    val messageText = if (hasDeviceMessage) normalizedDeviceMessage else ConsoleText.NO_DEVICE_MESSAGE
    val messageColor = if (hasDeviceMessage) ConsolePalette.TextPrimary else ConsolePalette.TextMuted

    ConsolePanel(
        index = ConsoleText.PANEL_INDEX_LINK,
        title = ConsoleText.PANEL_TITLE_LINK,
        modifier = modifier,
    ) {
        Row(verticalAlignment = Alignment.Top) {
            Box(
                modifier = Modifier
                    .padding(top = 7.dp)
                    .size(8.dp)
                    .background(noteColor, RoundedCornerShape(50)),
            )
            Spacer(Modifier.width(10.dp))
            Text(
                text = state.connectionNote,
                style = ConsoleTypography.body,
                color = noteColor,
                modifier = Modifier.weight(1f),
            )
        }
        Spacer(Modifier.height(14.dp))
        StatusStrip(
            networkName = networkName,
            deviceAddress = deviceAddress,
            channelText = channelText,
            modifier = Modifier.fillMaxWidth(),
        )
        Spacer(Modifier.height(12.dp))
        FlowRow(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.spacedBy(8.dp),
            verticalArrangement = Arrangement.spacedBy(8.dp),
        ) {
            CapabilityItem(
                label = ConsoleText.RAW_DEAUTH,
                enabled = status?.rawDeauthEnabled,
            )
            CapabilityItem(
                label = ConsoleText.ACTIVE_TRANSMISSION,
                enabled = status?.activeTransmissionEnabled,
            )
        }
        Spacer(Modifier.height(14.dp))
        Text(
            text = ConsoleText.DEVICE_MESSAGE,
            style = ConsoleTypography.label,
            color = ConsolePalette.TextMuted,
        )
        Spacer(Modifier.height(6.dp))
        Box(
            modifier = Modifier
                .fillMaxWidth()
                .background(ConsolePalette.Field, RoundedCornerShape(12.dp))
                .border(1.dp, ConsolePalette.Border, RoundedCornerShape(12.dp))
                .padding(horizontal = 12.dp, vertical = 10.dp),
        ) {
            Text(
                text = messageText,
                style = ConsoleTypography.bodySmall,
                color = messageColor,
            )
        }
        if (connectionAllowsRetry(state.connectionPhase)) {
            Spacer(Modifier.height(14.dp))
            ConnectionActions(
                phase = state.connectionPhase,
                onRetryConnection = onRetryConnection,
                onOpenSystemSettings = onOpenSystemSettings,
            )
        }
        Spacer(Modifier.height(16.dp))
        HorizontalDivider(thickness = 1.dp, color = ConsolePalette.Border)
        Spacer(Modifier.height(14.dp))
        Text(
            text = ConsoleText.DEVICE_ACTIONS_TITLE,
            style = ConsoleTypography.valueStrong,
            color = ConsolePalette.TextPrimary,
        )
        Spacer(Modifier.height(4.dp))
        Text(
            text = ConsoleText.DEVICE_ACTIONS_BODY,
            style = ConsoleTypography.helper,
            color = ConsolePalette.TextMuted,
        )
        Spacer(Modifier.height(12.dp))
        Row(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.spacedBy(8.dp),
        ) {
            TerminalButton(
                text = resetButtonText,
                onClick = onRequestRestart,
                enabled = state.canRequestRestart(),
                tone = TerminalButtonTone.SECONDARY,
                modifier = Modifier.weight(1f),
            )
            TerminalButton(
                text = bootButtonText,
                onClick = onRequestBoot,
                enabled = state.canRequestBoot(),
                tone = TerminalButtonTone.WARNING,
                modifier = Modifier.weight(1f),
            )
        }
    }
}

@Composable
private fun CapabilityItem(
    label: String,
    enabled: Boolean?,
) {
    val valueText: String
    val valueColor: Color
    when (enabled) {
        true -> {
            valueText = ConsoleText.ENABLED
            valueColor = ConsolePalette.Success
        }
        false -> {
            valueText = ConsoleText.DISABLED
            valueColor = ConsolePalette.Warning
        }
        null -> {
            valueText = ConsoleText.UNKNOWN_VALUE
            valueColor = ConsolePalette.TextMuted
        }
    }
    Row(
        modifier = Modifier
            .background(ConsolePalette.SurfaceRaised, RoundedCornerShape(50))
            .padding(horizontal = 10.dp, vertical = 6.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Box(
            modifier = Modifier
                .size(6.dp)
                .background(valueColor, RoundedCornerShape(50)),
        )
        Spacer(Modifier.width(6.dp))
        Text(
            text = label,
            style = ConsoleTypography.label,
            color = ConsolePalette.TextSecondary,
        )
        Spacer(Modifier.width(6.dp))
        Text(
            text = valueText,
            style = ConsoleTypography.badge,
            color = valueColor,
        )
    }
}

@OptIn(ExperimentalLayoutApi::class)
@Composable
private fun ConnectionActions(
    phase: ConnectionPhase,
    onRetryConnection: () -> Unit,
    onOpenSystemSettings: () -> Unit,
) {
    val retryLabel = when (phase) {
        ConnectionPhase.PERMISSION_DENIED -> ConsoleText.REQUEST_PERMISSION_AGAIN
        ConnectionPhase.UNAVAILABLE, ConnectionPhase.BOOTLOADER -> ConsoleText.RETRY_CONNECTION
        else -> ConsoleText.RETRY_NOW
    }
    FlowRow(
        modifier = Modifier.fillMaxWidth(),
        horizontalArrangement = Arrangement.spacedBy(8.dp),
        verticalArrangement = Arrangement.spacedBy(8.dp),
    ) {
        TerminalButton(
            text = retryLabel,
            onClick = onRetryConnection,
            tone = if (
                phase == ConnectionPhase.PERMISSION_DENIED ||
                phase == ConnectionPhase.UNAVAILABLE ||
                phase == ConnectionPhase.BOOTLOADER
            ) {
                TerminalButtonTone.PRIMARY
            } else {
                TerminalButtonTone.SECONDARY
            },
        )
        if (phase == ConnectionPhase.PERMISSION_DENIED) {
            TerminalButton(
                text = ConsoleText.OPEN_SYSTEM_SETTINGS,
                onClick = onOpenSystemSettings,
                tone = TerminalButtonTone.SECONDARY,
            )
        }
    }
}
