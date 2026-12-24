package xin.ctkqiang.cyber.console.ui.components

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.interaction.collectIsFocusedAsState
import androidx.compose.foundation.interaction.collectIsPressedAsState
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
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.selection.selectable
import androidx.compose.ui.graphics.RectangleShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import xin.ctkqiang.cyber.console.core.constants.ConsoleText
import xin.ctkqiang.cyber.console.core.format.ConsoleNumbers
import xin.ctkqiang.cyber.console.data.model.AccessPoint
import xin.ctkqiang.cyber.console.ui.theme.ConsolePalette
import xin.ctkqiang.cyber.console.ui.theme.ConsoleTypography

@OptIn(ExperimentalLayoutApi::class)
@Composable
fun AccessPointRow(
    accessPoint: AccessPoint,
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
    val primaryTextColor = when {
        selected || enabled -> ConsolePalette.TextPrimary
        else -> ConsolePalette.TextSecondary
    }
    val secondaryTextColor = when {
        selected || enabled -> ConsolePalette.TextSecondary
        else -> ConsolePalette.TextMuted
    }
    val displayName = accessPoint.networkName.ifEmpty { ConsoleText.HIDDEN_NETWORK }

    Column(
        modifier = modifier
            .fillMaxWidth()
            .background(backgroundColor, RectangleShape)
            .border(1.dp, borderColor, RectangleShape)
            .selectable(
                selected = selected,
                enabled = enabled,
                role = Role.RadioButton,
                interactionSource = interactionSource,
                indication = null,
                onClick = onClick,
            )
            .padding(horizontal = 12.dp, vertical = 10.dp),
    ) {
        Row(verticalAlignment = Alignment.Top) {
            Column(modifier = Modifier.width(24.dp)) {
                Text(
                    text = if (selected) ">" else " ",
                    style = ConsoleTypography.valueStrong,
                    color = ConsolePalette.Accent,
                )
                Spacer(Modifier.height(2.dp))
                Text(
                    text = ConsoleNumbers.formatAccessPointNumber(accessPoint.index),
                    style = ConsoleTypography.logGutter,
                    color = if (selected) ConsolePalette.Accent else ConsolePalette.TextMuted,
                )
            }
            Spacer(Modifier.width(8.dp))
            Column(modifier = Modifier.weight(1f)) {
                Row(verticalAlignment = Alignment.CenterVertically) {
                    Text(
                        text = ConsoleText.NETWORK_NAME,
                        style = ConsoleTypography.label,
                        color = ConsolePalette.TextMuted,
                    )
                    Spacer(Modifier.width(8.dp))
                    Text(
                        text = displayName,
                        style = ConsoleTypography.valueStrong,
                        color = primaryTextColor,
                        modifier = Modifier.weight(1f),
                        maxLines = 2,
                        overflow = TextOverflow.Ellipsis,
                    )
                    Spacer(Modifier.width(8.dp))
                    SecurityTag(
                        secure = accessPoint.secure,
                        enabled = enabled,
                    )
                }
                Spacer(Modifier.height(6.dp))
                FlowRow(
                    horizontalArrangement = Arrangement.spacedBy(12.dp),
                    verticalArrangement = Arrangement.spacedBy(3.dp),
                ) {
                    AccessPointMeta(
                        label = ConsoleText.ACCESS_POINT_ADDRESS,
                        value = accessPoint.accessPointAddress.ifEmpty { ConsoleText.UNKNOWN_VALUE },
                        valueColor = secondaryTextColor,
                    )
                    AccessPointMeta(
                        label = ConsoleText.CHANNEL,
                        value = ConsoleNumbers.formatChannel(accessPoint.channel),
                        valueColor = secondaryTextColor,
                    )
                    AccessPointMeta(
                        label = ConsoleText.SIGNAL_STRENGTH,
                        value = ConsoleNumbers.formatSignalStrength(accessPoint.signalStrengthDbm),
                        valueColor = secondaryTextColor,
                        leading = {
                            SignalMeter(
                                signalStrengthDbm = accessPoint.signalStrengthDbm,
                                active = enabled || selected,
                            )
                        },
                    )
                }
            }
        }
    }
}

@Composable
private fun AccessPointMeta(
    label: String,
    value: String,
    valueColor: Color,
    leading: (@Composable () -> Unit)? = null,
) {
    Row(verticalAlignment = Alignment.CenterVertically) {
        Text(
            text = label,
            style = ConsoleTypography.label,
            color = ConsolePalette.TextMuted,
        )
        Spacer(Modifier.width(5.dp))
        if (leading != null) {
            leading()
            Spacer(Modifier.width(4.dp))
        }
        Text(
            text = value,
            style = ConsoleTypography.bodySmall,
            color = valueColor,
        )
    }
}

@Composable
private fun SecurityTag(
    secure: Boolean,
    enabled: Boolean,
) {
    val color = when {
        !enabled && secure -> ConsolePalette.AccentDim
        !enabled -> ConsolePalette.TextMuted
        secure -> ConsolePalette.Accent
        else -> ConsolePalette.Warning
    }
    val borderColor = when {
        !enabled -> ConsolePalette.DisabledBorder
        secure -> ConsolePalette.AccentDim
        else -> ConsolePalette.WarningBorder
    }
    Box(
        modifier = Modifier
            .background(
                if (secure) ConsolePalette.SurfaceRaised else ConsolePalette.WarningSurface,
                RectangleShape,
            )
            .border(1.dp, borderColor, RectangleShape)
            .padding(horizontal = 6.dp, vertical = 2.dp),
    ) {
        Text(
            text = if (secure) ConsoleText.SECURITY_ENCRYPTED else ConsoleText.SECURITY_OPEN,
            style = ConsoleTypography.label,
            color = color,
            maxLines = 1,
        )
    }
}

@Composable
private fun SignalMeter(
    signalStrengthDbm: Int?,
    active: Boolean,
) {
    val activeBars = signalBarCount(signalStrengthDbm)
    val activeColor = if (active) ConsolePalette.AccentDim else ConsolePalette.TextMuted
    Row(
        modifier = Modifier.height(12.dp),
        verticalAlignment = Alignment.Bottom,
        horizontalArrangement = Arrangement.spacedBy(2.dp),
    ) {
        repeat(4) { barIndex ->
            Box(
                modifier = Modifier
                    .width(3.dp)
                    .height((4 + barIndex * 2).dp)
                    .background(
                        if (barIndex < activeBars) activeColor else ConsolePalette.Border,
                        RectangleShape,
                    ),
            )
        }
    }
}

private fun signalBarCount(signalStrengthDbm: Int?): Int {
    return when {
        signalStrengthDbm == null -> 0
        signalStrengthDbm >= -50 -> 4
        signalStrengthDbm >= -65 -> 3
        signalStrengthDbm >= -78 -> 2
        else -> 1
    }
}
