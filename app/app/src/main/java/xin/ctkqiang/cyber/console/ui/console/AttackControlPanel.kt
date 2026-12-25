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
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import xin.ctkqiang.cyber.console.core.constants.ConsoleText
import xin.ctkqiang.cyber.console.core.format.ConsoleNumbers
import xin.ctkqiang.cyber.console.data.model.AccessPoint
import xin.ctkqiang.cyber.console.data.model.DeviceStatus
import xin.ctkqiang.cyber.console.ui.components.ConsoleBadge
import xin.ctkqiang.cyber.console.ui.components.ConsolePanel
import xin.ctkqiang.cyber.console.ui.components.DurationSelector
import xin.ctkqiang.cyber.console.ui.components.TerminalButton
import xin.ctkqiang.cyber.console.ui.components.TerminalButtonTone
import xin.ctkqiang.cyber.console.ui.components.TerminalTextField
import xin.ctkqiang.cyber.console.ui.theme.ConsolePalette
import xin.ctkqiang.cyber.console.ui.theme.ConsoleTone
import xin.ctkqiang.cyber.console.ui.theme.ConsoleTypography

@OptIn(ExperimentalLayoutApi::class)
@Composable
fun AttackControlPanel(
    state: ConsoleUiState,
    onClientAddressChange: (String) -> Unit,
    onDurationSelect: (Int) -> Unit,
    onStartAttack: () -> Unit,
    onStopAttack: () -> Unit,
    modifier: Modifier = Modifier,
) {
    val status = state.deviceStatus
    val activeStatus = status?.takeIf { it.attackActive }
    val stateLabel = when {
        state.startingAttack -> ConsoleText.ATTACK_STATE_STARTING
        state.stoppingAttack -> ConsoleText.ATTACK_STATE_STOPPING
        activeStatus != null -> ConsoleText.ATTACK_STATE_ACTIVE
        else -> ConsoleText.ATTACK_STATE_IDLE
    }
    val stateTone = if (activeStatus != null || state.startingAttack || state.stoppingAttack) {
        ConsoleTone.DANGER
    } else {
        ConsoleTone.NEUTRAL
    }
    val inputLocked = state.isAttackInputLocked()
    val hint = attackHint(state)

    ConsolePanel(
        index = ConsoleText.PANEL_INDEX_ATTACK,
        title = ConsoleText.PANEL_TITLE_ATTACK,
        modifier = modifier,
        trailing = {
            ConsoleBadge(text = stateLabel, tone = stateTone)
        },
    ) {
        if (activeStatus != null) {
            LiveAttackMonitor(status = activeStatus)
        } else {
            TargetPreview(
                selectedAccessPoint = state.selectedAccessPoint,
                status = status,
            )
            Spacer(Modifier.height(14.dp))
            TerminalTextField(
                label = ConsoleText.CLIENT_ADDRESS_LABEL,
                value = state.clientAddressInput,
                onValueChange = onClientAddressChange,
                placeholder = ConsoleText.CLIENT_ADDRESS_PLACEHOLDER,
                helperText = if (state.clientAddressError == null) {
                    ConsoleText.CLIENT_ADDRESS_HELPER
                } else {
                    null
                },
                errorText = state.clientAddressError,
                enabled = !inputLocked,
                modifier = Modifier.fillMaxWidth(),
            )
            Spacer(Modifier.height(12.dp))
            DurationSelector(
                selectedSeconds = state.durationSeconds,
                onSelect = onDurationSelect,
                enabled = !inputLocked,
                modifier = Modifier.fillMaxWidth(),
            )
        }
        Spacer(Modifier.height(14.dp))
        Row(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.spacedBy(8.dp),
        ) {
            TerminalButton(
                text = if (state.startingAttack) ConsoleText.STARTING_ATTACK else ConsoleText.START_ATTACK,
                onClick = onStartAttack,
                enabled = state.canStartAttack(),
                tone = TerminalButtonTone.PRIMARY,
                modifier = Modifier.weight(1.15f),
            )
            TerminalButton(
                text = if (state.stoppingAttack) ConsoleText.STOPPING_ATTACK else ConsoleText.STOP_ATTACK,
                onClick = onStopAttack,
                enabled = state.canStopAttack(),
                tone = TerminalButtonTone.DANGER,
                modifier = Modifier.weight(0.85f),
            )
        }
        Spacer(Modifier.height(10.dp))
        Row(verticalAlignment = Alignment.Top) {
            Box(
                modifier = Modifier
                    .padding(top = 7.dp)
                    .size(6.dp)
                    .background(hint.second, RoundedCornerShape(50)),
            )
            Spacer(Modifier.width(8.dp))
            Text(
                text = hint.first,
                style = ConsoleTypography.helper,
                color = hint.second,
                modifier = Modifier.weight(1f),
            )
        }
    }
}

@OptIn(ExperimentalLayoutApi::class)
@Composable
private fun TargetPreview(
    selectedAccessPoint: AccessPoint?,
    status: DeviceStatus?,
) {
    Column(
        modifier = Modifier
            .fillMaxWidth()
            .background(ConsolePalette.Field, RoundedCornerShape(2.dp))
            .border(1.dp, ConsolePalette.Border, RoundedCornerShape(2.dp))
            .padding(horizontal = 12.dp, vertical = 11.dp),
    ) {
        if (selectedAccessPoint != null) {
            Text(
                text = ConsoleText.SELECTED_TARGET_LABEL,
                style = ConsoleTypography.label,
                color = ConsolePalette.Accent,
            )
            Spacer(Modifier.height(4.dp))
            Text(
                text = selectedAccessPoint.networkName.ifEmpty { ConsoleText.HIDDEN_NETWORK },
                style = ConsoleTypography.valueStrong,
                color = ConsolePalette.TextPrimary,
            )
            Spacer(Modifier.height(6.dp))
            FlowRow(
                horizontalArrangement = Arrangement.spacedBy(12.dp),
                verticalArrangement = Arrangement.spacedBy(4.dp),
            ) {
                AttackMeta(
                    label = ConsoleText.ACCESS_POINT_ADDRESS,
                    value = selectedAccessPoint.accessPointAddress.ifEmpty { ConsoleText.UNKNOWN_VALUE },
                )
                AttackMeta(
                    label = ConsoleText.CHANNEL,
                    value = ConsoleNumbers.formatChannel(selectedAccessPoint.channel),
                )
                AttackMeta(
                    label = ConsoleText.SIGNAL_STRENGTH,
                    value = ConsoleNumbers.formatSignalStrength(selectedAccessPoint.signalStrengthDbm),
                )
            }
        } else {
            Text(
                text = ConsoleText.NO_TARGET_LABEL,
                style = ConsoleTypography.emptyTitle,
                color = ConsolePalette.TextSecondary,
            )
            Spacer(Modifier.height(3.dp))
            Text(
                text = ConsoleText.NO_TARGET_BODY,
                style = ConsoleTypography.helper,
                color = ConsolePalette.TextMuted,
            )
        }
        if (
            status != null &&
            selectedAccessPoint != null &&
            selectedAccessPoint.channel != status.channel
        ) {
            Spacer(Modifier.height(8.dp))
            Text(
                text = ConsoleText.channelSwitchWarning(
                    targetChannel = selectedAccessPoint.channel,
                    currentChannel = status.channel,
                ),
                style = ConsoleTypography.helper,
                color = ConsolePalette.Warning,
            )
        }
        if (status != null && !status.attackActive && (status.attackFramesSent + status.attackFramesFailed) > 0) {
            Spacer(Modifier.height(10.dp))
            Box(
                modifier = Modifier
                    .fillMaxWidth()
                    .height(1.dp)
                    .background(ConsolePalette.Border),
            )
            Spacer(Modifier.height(8.dp))
            Text(
                text = ConsoleText.LAST_RESULT,
                style = ConsoleTypography.label,
                color = ConsolePalette.TextMuted,
            )
            Spacer(Modifier.height(2.dp))
            Text(
                text = ConsoleText.lastResult(status.attackFramesSent, status.attackFramesFailed),
                style = ConsoleTypography.bodySmall,
                color = ConsolePalette.TextSecondary,
            )
        }
    }
}

@OptIn(ExperimentalLayoutApi::class)
@Composable
private fun LiveAttackMonitor(status: DeviceStatus) {
    Column(
        modifier = Modifier
            .fillMaxWidth()
            .background(ConsolePalette.DangerSurface, RoundedCornerShape(2.dp))
            .border(1.dp, ConsolePalette.DangerBorder, RoundedCornerShape(2.dp))
            .padding(horizontal = 12.dp, vertical = 11.dp),
    ) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            Box(
                modifier = Modifier
                    .size(6.dp)
                    .background(ConsolePalette.Danger, RoundedCornerShape(2.dp)),
            )
            Spacer(Modifier.width(7.dp))
            Text(
                text = ConsoleText.ATTACK_ACTIVE_TITLE,
                style = ConsoleTypography.valueStrong,
                color = ConsolePalette.Danger,
                modifier = Modifier.weight(1f),
            )
        }
        Spacer(Modifier.height(10.dp))
        Row(
            modifier = Modifier.fillMaxWidth(),
            verticalAlignment = Alignment.Bottom,
        ) {
            Column(modifier = Modifier.weight(1f)) {
                Text(
                    text = ConsoleText.TIME_REMAINING,
                    style = ConsoleTypography.label,
                    color = ConsolePalette.TextSecondary,
                )
                Text(
                    text = ConsoleNumbers.formatCountdown(status.attackSecondsLeft),
                    style = ConsoleTypography.countdown,
                    color = ConsolePalette.Danger,
                    maxLines = 1,
                )
            }
            Column {
                Text(
                    text = ConsoleText.FRAMES_SENT,
                    style = ConsoleTypography.label,
                    color = ConsolePalette.TextSecondary,
                )
                Text(
                    text = ConsoleText.frameCount(status.attackFramesSent),
                    style = ConsoleTypography.frameCount,
                    color = ConsolePalette.TextPrimary,
                    maxLines = 1,
                )
            }
            Spacer(Modifier.width(14.dp))
            Column {
                Text(
                    text = ConsoleText.FRAMES_FAILED,
                    style = ConsoleTypography.label,
                    color = ConsolePalette.TextSecondary,
                )
                Text(
                    text = ConsoleText.frameCount(status.attackFramesFailed),
                    style = ConsoleTypography.frameCount,
                    color = if (status.attackFramesFailed > 0) {
                        ConsolePalette.Danger
                    } else {
                        ConsolePalette.TextPrimary
                    },
                    maxLines = 1,
                )
            }
        }
        Spacer(Modifier.height(10.dp))
        FlowRow(
            horizontalArrangement = Arrangement.spacedBy(12.dp),
            verticalArrangement = Arrangement.spacedBy(4.dp),
        ) {
            AttackMeta(
                label = ConsoleText.NETWORK_NAME,
                value = status.attackNetworkName.ifEmpty { ConsoleText.HIDDEN_NETWORK },
            )
            AttackMeta(
                label = ConsoleText.ACCESS_POINT_ADDRESS,
                value = status.attackAccessPointAddress.ifEmpty { ConsoleText.UNKNOWN_VALUE },
            )
            AttackMeta(
                label = ConsoleText.CHANNEL,
                value = ConsoleNumbers.formatChannel(status.attackChannel),
            )
            AttackMeta(
                label = ConsoleText.CLIENT_ADDRESS,
                value = if (status.attackBroadcast) {
                    ConsoleText.BROADCAST_TARGET
                } else {
                    status.attackClientAddress.ifEmpty { ConsoleText.UNKNOWN_VALUE }
                },
            )
        }
    }
}

@Composable
private fun AttackMeta(
    label: String,
    value: String,
) {
    Row(verticalAlignment = Alignment.CenterVertically) {
        Text(
            text = label,
            style = ConsoleTypography.label,
            color = ConsolePalette.TextMuted,
        )
        Spacer(Modifier.width(5.dp))
        Text(
            text = value,
            style = ConsoleTypography.bodySmall,
            color = ConsolePalette.TextPrimary,
        )
    }
}

private fun attackHint(state: ConsoleUiState): Pair<String, Color> {
    val status = state.deviceStatus
    val addressedClient = state.clientAddressInput.trim()
    return when {
        state.connectionPhase != ConnectionPhase.ONLINE || status == null -> {
            ConsoleText.HINT_OFFLINE to ConsolePalette.TextMuted
        }
        state.bluetoothAttack?.active == true ||
            state.bluetoothStarting ||
            state.bluetoothStopping -> {
            ConsoleText.HINT_BLE_ACTIVE to ConsolePalette.Warning
        }
        state.startingAttack || state.stoppingAttack || state.restartRequestInFlight -> {
            ConsoleText.HINT_BUSY to ConsolePalette.Warning
        }
        status.attackActive -> {
            ConsoleText.HINT_ATTACK_ACTIVE to ConsolePalette.Warning
        }
        state.scanInProgress || state.loadingAccessPoints -> {
            ConsoleText.HINT_SCANNING to ConsolePalette.Warning
        }
        !status.rawDeauthEnabled || !status.activeTransmissionEnabled -> {
            ConsoleText.HINT_CAPABILITY_BLOCKED to ConsolePalette.Danger
        }
        state.selectedAccessPoint == null -> {
            ConsoleText.HINT_NO_TARGET to ConsolePalette.TextMuted
        }
        state.clientAddressError != null -> {
            ConsoleText.HINT_INVALID_ADDRESS to ConsolePalette.Warning
        }
        state.selectedAccessPoint.channel != status.channel -> {
            val ready = if (addressedClient.isNotEmpty()) {
                ConsoleText.readyToStartUnicast(state.durationSeconds, addressedClient)
            } else {
                ConsoleText.readyToStartBroadcast(state.durationSeconds)
            }
            val target = state.selectedAccessPoint
            "$ready ${ConsoleText.channelSwitchWarning(target.channel, status.channel)}" to ConsolePalette.Warning
        }
        addressedClient.isNotEmpty() -> {
            ConsoleText.readyToStartUnicast(state.durationSeconds, addressedClient) to ConsolePalette.Accent
        }
        else -> {
            ConsoleText.readyToStartBroadcast(state.durationSeconds) to ConsolePalette.Accent
        }
    }
}
