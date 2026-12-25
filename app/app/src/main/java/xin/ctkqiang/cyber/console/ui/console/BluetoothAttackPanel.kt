package xin.ctkqiang.cyber.console.ui.console

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.interaction.collectIsFocusedAsState
import androidx.compose.foundation.interaction.collectIsPressedAsState
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.selection.selectable
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import xin.ctkqiang.cyber.console.core.constants.ConsoleText
import xin.ctkqiang.cyber.console.core.format.ConsoleNumbers
import xin.ctkqiang.cyber.console.data.model.BluetoothAttackStatus
import xin.ctkqiang.cyber.console.data.model.BluetoothDevice
import xin.ctkqiang.cyber.console.ui.components.ConsoleBadge
import xin.ctkqiang.cyber.console.ui.components.ConsolePanel
import xin.ctkqiang.cyber.console.ui.components.DurationSelector
import xin.ctkqiang.cyber.console.ui.components.TerminalButton
import xin.ctkqiang.cyber.console.ui.components.TerminalButtonTone
import xin.ctkqiang.cyber.console.ui.theme.ConsolePalette
import xin.ctkqiang.cyber.console.ui.theme.ConsoleTone
import xin.ctkqiang.cyber.console.ui.theme.ConsoleTypography

private const val BLUETOOTH_DEVICE_DISPLAY_LIMIT = 12

@Composable
fun BluetoothAttackPanel(
    state: ConsoleUiState,
    onSelectDevice: (BluetoothDevice) -> Unit,
    onDurationSelect: (Int) -> Unit,
    onStartAttack: () -> Unit,
    onStopAttack: () -> Unit,
    modifier: Modifier = Modifier,
) {
    val activeAttack = state.bluetoothAttack?.takeIf { it.active }
    val stateLabel = when {
        state.bluetoothStarting -> ConsoleText.BLUETOOTH_STATE_STARTING
        state.bluetoothStopping -> ConsoleText.BLUETOOTH_STATE_STOPPING
        activeAttack != null -> ConsoleText.BLUETOOTH_STATE_ACTIVE
        else -> ConsoleText.BLUETOOTH_STATE_IDLE
    }
    val stateTone = if (activeAttack != null || state.bluetoothStarting || state.bluetoothStopping) {
        ConsoleTone.WARNING
    } else {
        ConsoleTone.NEUTRAL
    }
    val inputLocked = state.isBluetoothInputLocked()
    val hint = bluetoothAttackHint(state)

    ConsolePanel(
        index = ConsoleText.PANEL_INDEX_BLUETOOTH,
        title = ConsoleText.PANEL_TITLE_BLUETOOTH,
        modifier = modifier,
        trailing = {
            ConsoleBadge(text = stateLabel, tone = stateTone)
        },
    ) {
        if (activeAttack != null) {
            BluetoothLiveMonitor(attack = activeAttack)
        } else {
            BluetoothTargetPreview(selectedDevice = state.selectedBluetoothDevice)
            Spacer(Modifier.height(12.dp))
            BluetoothDeviceList(
                devices = state.bluetoothDevices,
                selectedDevice = state.selectedBluetoothDevice,
                loaded = state.bluetoothLoaded,
                errorMessage = state.bluetoothError,
                enabled = !inputLocked,
                onSelectDevice = onSelectDevice,
            )
            Spacer(Modifier.height(12.dp))
            DurationSelector(
                selectedSeconds = state.bluetoothDurationSeconds,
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
                text = if (state.bluetoothStarting) {
                    ConsoleText.BLUETOOTH_STARTING
                } else {
                    ConsoleText.BLUETOOTH_START
                },
                onClick = onStartAttack,
                enabled = state.canStartBluetoothAttack(),
                tone = TerminalButtonTone.PRIMARY,
                modifier = Modifier.weight(1.15f),
            )
            TerminalButton(
                text = if (state.bluetoothStopping) {
                    ConsoleText.BLUETOOTH_STOPPING
                } else {
                    ConsoleText.BLUETOOTH_STOP
                },
                onClick = onStopAttack,
                enabled = state.canStopBluetoothAttack(),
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
        Spacer(Modifier.height(8.dp))
        Text(
            text = ConsoleText.BLUETOOTH_SCOPE_NOTE,
            style = ConsoleTypography.helper,
            color = ConsolePalette.TextMuted,
        )
    }
}

@Composable
private fun BluetoothTargetPreview(selectedDevice: BluetoothDevice?) {
    Column(
        modifier = Modifier
            .fillMaxWidth()
            .background(ConsolePalette.Field, RoundedCornerShape(16.dp))
            .border(1.dp, ConsolePalette.Border, RoundedCornerShape(16.dp))
            .padding(horizontal = 12.dp, vertical = 11.dp),
    ) {
        if (selectedDevice != null) {
            Text(
                text = ConsoleText.BLUETOOTH_SELECTED_TARGET,
                style = ConsoleTypography.label,
                color = ConsolePalette.Accent,
            )
            Spacer(Modifier.height(4.dp))
            Text(
                text = selectedDevice.name.ifEmpty { ConsoleText.BLUETOOTH_NO_NAME },
                style = ConsoleTypography.valueStrong,
                color = ConsolePalette.TextPrimary,
                maxLines = 2,
                overflow = TextOverflow.Ellipsis,
            )
            Spacer(Modifier.height(6.dp))
            BluetoothMeta(
                label = ConsoleText.BLUETOOTH_ADDRESS_LABEL,
                value = selectedDevice.address,
            )
            BluetoothMeta(
                label = ConsoleText.BLUETOOTH_ADDRESS_TYPE_LABEL,
                value = ConsoleText.bluetoothAddressTypeName(selectedDevice.addressType),
            )
            BluetoothMeta(
                label = ConsoleText.BLUETOOTH_RSSI_LABEL,
                value = ConsoleNumbers.formatSignalStrength(selectedDevice.signalStrengthDbm),
            )
        } else {
            Text(
                text = ConsoleText.BLUETOOTH_NO_TARGET_TITLE,
                style = ConsoleTypography.emptyTitle,
                color = ConsolePalette.TextSecondary,
            )
            Spacer(Modifier.height(3.dp))
            Text(
                text = ConsoleText.BLUETOOTH_NO_TARGET_BODY,
                style = ConsoleTypography.helper,
                color = ConsolePalette.TextMuted,
            )
        }
    }
}

@Composable
private fun BluetoothDeviceList(
    devices: List<BluetoothDevice>,
    selectedDevice: BluetoothDevice?,
    loaded: Boolean,
    errorMessage: String?,
    enabled: Boolean,
    onSelectDevice: (BluetoothDevice) -> Unit,
) {
    Column(modifier = Modifier.fillMaxWidth()) {
        Row(
            modifier = Modifier.fillMaxWidth(),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            Text(
                text = ConsoleText.BLUETOOTH_DEVICE_LIST_LABEL,
                style = ConsoleTypography.label,
                color = ConsolePalette.TextSecondary,
            )
            Spacer(Modifier.width(8.dp))
            Text(
                text = ConsoleText.bluetoothDeviceCount(devices.size),
                style = ConsoleTypography.label,
                color = ConsolePalette.TextMuted,
                modifier = Modifier.weight(1f),
            )
        }
        Spacer(Modifier.height(3.dp))
        Text(
            text = ConsoleText.BLUETOOTH_DEVICE_LIST_HINT,
            style = ConsoleTypography.helper,
            color = ConsolePalette.TextMuted,
        )
        Spacer(Modifier.height(8.dp))
        when {
            devices.isNotEmpty() -> {
                devices.take(BLUETOOTH_DEVICE_DISPLAY_LIMIT).forEach { device ->
                    BluetoothDeviceRow(
                        device = device,
                        selected = selectedDevice != null &&
                            selectedDevice.address == device.address &&
                            selectedDevice.addressType == device.addressType,
                        enabled = enabled,
                        onClick = { onSelectDevice(device) },
                        modifier = Modifier.fillMaxWidth(),
                    )
                    Spacer(Modifier.height(6.dp))
                }
            }
            errorMessage != null && !loaded -> {
                Text(
                    text = errorMessage,
                    style = ConsoleTypography.helper,
                    color = ConsolePalette.Warning,
                )
            }
            else -> {
                Column(
                    modifier = Modifier
                        .fillMaxWidth()
                        .background(ConsolePalette.Field, RoundedCornerShape(16.dp))
                        .border(1.dp, ConsolePalette.Border, RoundedCornerShape(16.dp))
                        .padding(horizontal = 12.dp, vertical = 12.dp),
                ) {
                    Text(
                        text = ConsoleText.BLUETOOTH_DEVICE_EMPTY_TITLE,
                        style = ConsoleTypography.emptyTitle,
                        color = ConsolePalette.TextSecondary,
                    )
                    Spacer(Modifier.height(2.dp))
                    Text(
                        text = ConsoleText.BLUETOOTH_DEVICE_EMPTY_BODY,
                        style = ConsoleTypography.helper,
                        color = ConsolePalette.TextMuted,
                    )
                }
            }
        }
    }
}

@Composable
private fun BluetoothDeviceRow(
    device: BluetoothDevice,
    selected: Boolean,
    enabled: Boolean,
    onClick: () -> Unit,
    modifier: Modifier = Modifier,
) {
    val interactionSource = remember { MutableInteractionSource() }
    val pressed by interactionSource.collectIsPressedAsState()
    val focused by interactionSource.collectIsFocusedAsState()
    val backgroundColor = when {
        selected -> ConsolePalette.AccentSurface
        pressed && enabled -> ConsolePalette.SurfaceRaised
        else -> ConsolePalette.Field
    }
    val borderColor = when {
        selected && enabled -> ConsolePalette.Accent
        selected -> ConsolePalette.AccentDim
        focused && enabled -> ConsolePalette.AccentDim
        enabled -> ConsolePalette.Border
        else -> ConsolePalette.DisabledBorder
    }
    val primaryTextColor = if (enabled || selected) {
        ConsolePalette.TextPrimary
    } else {
        ConsolePalette.TextSecondary
    }
    val secondaryTextColor = if (enabled || selected) {
        ConsolePalette.TextSecondary
    } else {
        ConsolePalette.TextMuted
    }

    Row(
        modifier = modifier
            .background(backgroundColor, RoundedCornerShape(16.dp))
            .border(1.dp, borderColor, RoundedCornerShape(16.dp))
            .selectable(
                selected = selected,
                enabled = enabled,
                role = Role.RadioButton,
                interactionSource = interactionSource,
                indication = null,
                onClick = onClick,
            )
            .padding(horizontal = 10.dp, vertical = 8.dp),
        verticalAlignment = Alignment.Top,
    ) {
        Box(
            modifier = Modifier
                .padding(top = 3.dp)
                .size(18.dp)
                .clip(CircleShape)
                .border(
                    width = 2.dp,
                    color = if (selected) ConsolePalette.Accent else ConsolePalette.BorderStrong,
                    shape = CircleShape,
                ),
            contentAlignment = Alignment.Center,
        ) {
            if (selected) {
                Box(
                    modifier = Modifier
                        .size(8.dp)
                        .clip(CircleShape)
                        .background(ConsolePalette.Accent),
                )
            }
        }
        Spacer(Modifier.width(10.dp))
        Column(modifier = Modifier.weight(1f)) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Text(
                    text = device.name.ifEmpty { ConsoleText.BLUETOOTH_NO_NAME },
                    style = ConsoleTypography.valueStrong,
                    color = primaryTextColor,
                    modifier = Modifier.weight(1f),
                    maxLines = 1,
                    overflow = TextOverflow.Ellipsis,
                )
                Spacer(Modifier.width(8.dp))
                Text(
                    text = ConsoleNumbers.formatSignalStrength(device.signalStrengthDbm),
                    style = ConsoleTypography.bodySmall,
                    color = secondaryTextColor,
                    maxLines = 1,
                )
            }
            Spacer(Modifier.height(2.dp))
            Text(
                text = "${device.address} · ${ConsoleText.bluetoothAddressTypeName(device.addressType)}",
                style = ConsoleTypography.bodySmall,
                color = secondaryTextColor,
                maxLines = 1,
                overflow = TextOverflow.Ellipsis,
            )
        }
    }
}

@Composable
private fun BluetoothLiveMonitor(attack: BluetoothAttackStatus) {
    Column(
        modifier = Modifier
            .fillMaxWidth()
            .background(ConsolePalette.WarningSurface, RoundedCornerShape(16.dp))
            .border(1.dp, ConsolePalette.WarningBorder, RoundedCornerShape(16.dp))
            .padding(horizontal = 12.dp, vertical = 11.dp),
    ) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            Box(
                modifier = Modifier
                    .size(6.dp)
                    .background(ConsolePalette.Warning, RoundedCornerShape(16.dp)),
            )
            Spacer(Modifier.width(7.dp))
            Text(
                text = ConsoleText.BLUETOOTH_ACTIVE_TITLE,
                style = ConsoleTypography.valueStrong,
                color = ConsolePalette.Warning,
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
                    text = ConsoleText.BLUETOOTH_TIME_REMAINING,
                    style = ConsoleTypography.label,
                    color = ConsolePalette.TextSecondary,
                )
                Text(
                    text = ConsoleNumbers.formatCountdown(attack.secondsLeft),
                    style = ConsoleTypography.countdown,
                    color = ConsolePalette.Warning,
                    maxLines = 1,
                )
            }
            Column {
                Text(
                    text = ConsoleText.BLUETOOTH_ATTEMPTS,
                    style = ConsoleTypography.label,
                    color = ConsolePalette.TextSecondary,
                )
                Text(
                    text = attack.attempts.toString(),
                    style = ConsoleTypography.frameCount,
                    color = ConsolePalette.TextPrimary,
                    maxLines = 1,
                )
            }
            Spacer(Modifier.width(14.dp))
            Column {
                Text(
                    text = ConsoleText.BLUETOOTH_CONNECTIONS,
                    style = ConsoleTypography.label,
                    color = ConsolePalette.TextSecondary,
                )
                Text(
                    text = attack.connections.toString(),
                    style = ConsoleTypography.frameCount,
                    color = ConsolePalette.TextPrimary,
                    maxLines = 1,
                )
            }
        }
        Spacer(Modifier.height(10.dp))
        BluetoothMeta(
            label = ConsoleText.BLUETOOTH_SELECTED_TARGET,
            value = attack.targetName.ifEmpty { ConsoleText.BLUETOOTH_NO_NAME },
        )
        BluetoothMeta(
            label = ConsoleText.BLUETOOTH_ADDRESS_LABEL,
            value = attack.targetAddress.ifEmpty { ConsoleText.UNKNOWN_VALUE },
        )
    }
}

@Composable
private fun BluetoothMeta(
    label: String,
    value: String,
    valueColor: Color = ConsolePalette.TextPrimary,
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
            color = valueColor,
        )
    }
}

private fun bluetoothAttackHint(state: ConsoleUiState): Pair<String, Color> {
    val attack = state.bluetoothAttack
    return when {
        state.connectionPhase != ConnectionPhase.ONLINE -> {
            ConsoleText.BLUETOOTH_HINT_OFFLINE to ConsolePalette.TextMuted
        }
        state.bluetoothStarting || state.bluetoothStopping -> {
            ConsoleText.BLUETOOTH_HINT_BUSY to ConsolePalette.Warning
        }
        attack?.active == true -> {
            ConsoleText.BLUETOOTH_HINT_ACTIVE to ConsolePalette.Warning
        }
        state.deviceStatus?.attackActive == true ||
            state.scanInProgress ||
            state.loadingAccessPoints ||
            state.startingAttack ||
            state.stoppingAttack -> {
            ConsoleText.BLUETOOTH_HINT_WIFI_BUSY to ConsolePalette.Warning
        }
        state.selectedBluetoothDevice == null -> {
            ConsoleText.BLUETOOTH_HINT_NO_TARGET to ConsolePalette.TextMuted
        }
        else -> {
            ConsoleText.BLUETOOTH_HINT_IDLE to ConsolePalette.Accent
        }
    }
}
