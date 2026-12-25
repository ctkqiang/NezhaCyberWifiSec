package xin.ctkqiang.cyber.console.ui.components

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
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.selection.selectable
import androidx.compose.foundation.shape.RoundedCornerShape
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
    val shape = RoundedCornerShape(2.dp)
    val backgroundColor = when {
        selected -> ConsolePalette.AccentSurface
        pressed && enabled -> ConsolePalette.SurfaceRaised
        else -> ConsolePalette.Field
    }
    val borderColor = when {
        selected -> ConsolePalette.AccentDim
        focused && enabled -> ConsolePalette.AccentDim
        enabled -> ConsolePalette.Border
        else -> ConsolePalette.DisabledBorder
    }
    val primaryTextColor = if (enabled || selected) ConsolePalette.TextPrimary else ConsolePalette.TextSecondary
    val secondaryTextColor = if (enabled || selected) ConsolePalette.TextSecondary else ConsolePalette.TextMuted
    val displayName = accessPoint.networkName.ifEmpty { ConsoleText.HIDDEN_NETWORK }

    Row(
        modifier = modifier
            .fillMaxWidth()
            .background(backgroundColor, shape)
            .border(1.dp, borderColor, shape)
            .selectable(
                selected = selected,
                enabled = enabled,
                role = Role.RadioButton,
                interactionSource = interactionSource,
                indication = null,
                onClick = onClick,
            )
            .padding(horizontal = 9.dp, vertical = 9.dp),
        verticalAlignment = Alignment.Top,
    ) {
        Text(
            text = if (selected) "▸" else " ",
            style = ConsoleTypography.valueStrong,
            color = ConsolePalette.Accent,
            modifier = Modifier.width(15.dp),
        )
        Column(modifier = Modifier.weight(1f)) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Text(
                    text = displayName,
                    style = ConsoleTypography.valueStrong,
                    color = primaryTextColor,
                    modifier = Modifier.weight(1f, fill = false),
                    maxLines = 1,
                    overflow = TextOverflow.Ellipsis,
                )
                Spacer(Modifier.width(8.dp))
                Text(
                    text = if (accessPoint.secure) "已加密" else "开放",
                    style = ConsoleTypography.label,
                    color = if (accessPoint.secure) ConsolePalette.Success else ConsolePalette.Warning,
                    maxLines = 1,
                )
            }
            Spacer(Modifier.height(3.dp))
            Row(
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.spacedBy(12.dp),
            ) {
                Text(
                    text = accessPoint.accessPointAddress.ifEmpty { ConsoleText.UNKNOWN_VALUE },
                    style = ConsoleTypography.bodySmall,
                    color = secondaryTextColor,
                    maxLines = 1,
                )
                Text(
                    text = "CH ${ConsoleNumbers.formatChannel(accessPoint.channel)}",
                    style = ConsoleTypography.bodySmall,
                    color = secondaryTextColor,
                    maxLines = 1,
                )
            }
            Spacer(Modifier.height(5.dp))
            Row(
                verticalAlignment = Alignment.CenterVertically,
            ) {
                Text(
                    text = ConsoleText.SIGNAL_STRENGTH,
                    style = ConsoleTypography.label,
                    color = ConsolePalette.TextMuted,
                )
                Spacer(Modifier.width(6.dp))
                SignalMeter(
                    signalStrengthDbm = accessPoint.signalStrengthDbm,
                    active = enabled || selected,
                )
                Spacer(Modifier.width(6.dp))
                Text(
                    text = ConsoleNumbers.formatSignalStrength(accessPoint.signalStrengthDbm),
                    style = ConsoleTypography.bodySmall,
                    color = secondaryTextColor,
                )
            }
        }
    }
}

@Composable
private fun SignalMeter(
    signalStrengthDbm: Int?,
    active: Boolean,
) {
    val activeBars = signalBarCount(signalStrengthDbm)
    val activeColor = if (active) ConsolePalette.Accent else ConsolePalette.TextMuted
    Row(
        modifier = Modifier.height(11.dp),
        verticalAlignment = Alignment.Bottom,
        horizontalArrangement = Arrangement.spacedBy(2.dp),
    ) {
        repeat(4) { barIndex ->
            Box(
                modifier = Modifier
                    .width(3.dp)
                    .height((3 + barIndex * 2).dp)
                    .background(
                        if (barIndex < activeBars) activeColor else ConsolePalette.Border,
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
