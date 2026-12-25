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
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.selection.selectable
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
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
    val shape = RoundedCornerShape(16.dp)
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
    val primaryTextColor = if (enabled || selected) ConsolePalette.TextPrimary else ConsolePalette.TextSecondary
    val secondaryTextColor = if (enabled || selected) ConsolePalette.TextSecondary else ConsolePalette.TextMuted
    val displayName = accessPoint.networkName.ifEmpty { ConsoleText.HIDDEN_NETWORK }

    Row(
        modifier = modifier
            .fillMaxWidth()
            .clip(shape)
            .background(backgroundColor)
            .border(1.dp, borderColor, shape)
            .selectable(
                selected = selected,
                enabled = enabled,
                role = Role.RadioButton,
                interactionSource = interactionSource,
                indication = null,
                onClick = onClick,
            )
            .padding(horizontal = 14.dp, vertical = 12.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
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
                SecurityTag(
                    secure = accessPoint.secure,
                    enabled = enabled || selected,
                )
            }
            Spacer(Modifier.height(4.dp))
            Text(
                text = accessPoint.accessPointAddress.ifEmpty { ConsoleText.UNKNOWN_VALUE },
                style = ConsoleTypography.bodySmall,
                color = secondaryTextColor,
                maxLines = 1,
                overflow = TextOverflow.Ellipsis,
            )
            Spacer(Modifier.height(7.dp))
            Row(
                horizontalArrangement = Arrangement.spacedBy(14.dp),
                verticalAlignment = Alignment.CenterVertically,
            ) {
                MetaText(
                    label = ConsoleText.CHANNEL,
                    value = ConsoleNumbers.formatChannel(accessPoint.channel),
                    color = secondaryTextColor,
                )
                SignalMeta(
                    signalStrengthDbm = accessPoint.signalStrengthDbm,
                    color = secondaryTextColor,
                    active = enabled || selected,
                )
            }
        }
        Spacer(Modifier.width(12.dp))
        SelectionIndicator(selected = selected, enabled = enabled)
    }
}

@Composable
private fun MetaText(
    label: String,
    value: String,
    color: Color,
) {
    Row(verticalAlignment = Alignment.CenterVertically) {
        Text(
            text = label,
            style = ConsoleTypography.label,
            color = ConsolePalette.TextMuted,
        )
        Spacer(Modifier.width(6.dp))
        Text(
            text = value,
            style = ConsoleTypography.bodySmall,
            color = color,
        )
    }
}

@Composable
private fun SignalMeta(
    signalStrengthDbm: Int?,
    color: Color,
    active: Boolean,
) {
    Row(verticalAlignment = Alignment.CenterVertically) {
        Text(
            text = ConsoleText.SIGNAL_STRENGTH,
            style = ConsoleTypography.label,
            color = ConsolePalette.TextMuted,
        )
        Spacer(Modifier.width(6.dp))
        SignalMeter(
            signalStrengthDbm = signalStrengthDbm,
            active = active,
        )
        Spacer(Modifier.width(5.dp))
        Text(
            text = ConsoleNumbers.formatSignalStrength(signalStrengthDbm),
            style = ConsoleTypography.bodySmall,
            color = color,
        )
    }
}

@Composable
private fun SecurityTag(
    secure: Boolean,
    enabled: Boolean,
) {
    val color = when {
        !enabled -> ConsolePalette.TextMuted
        secure -> ConsolePalette.Success
        else -> ConsolePalette.Warning
    }
    val background = when {
        !enabled -> ConsolePalette.SurfaceRaised
        secure -> ConsolePalette.SuccessSurface
        else -> ConsolePalette.WarningSurface
    }
    val border = when {
        !enabled -> ConsolePalette.DisabledBorder
        secure -> ConsolePalette.SuccessBorder
        else -> ConsolePalette.WarningBorder
    }
    val shape = RoundedCornerShape(50)
    Box(
        modifier = Modifier
            .background(background, shape)
            .border(1.dp, border, shape)
            .padding(horizontal = 7.dp, vertical = 3.dp),
    ) {
        Text(
            text = if (secure) ConsoleText.SECURITY_ENCRYPTED else ConsoleText.SECURITY_OPEN,
            style = ConsoleTypography.badge,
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
    val activeColor = if (active) ConsolePalette.Accent else ConsolePalette.TextMuted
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
                    .clip(RoundedCornerShape(50))
                    .background(
                        if (barIndex < activeBars) activeColor else ConsolePalette.Border,
                    ),
            )
        }
    }
}

@Composable
private fun SelectionIndicator(
    selected: Boolean,
    enabled: Boolean,
) {
    Box(
        modifier = Modifier
            .size(24.dp)
            .clip(CircleShape)
            .border(
                width = 2.dp,
                color = when {
                    selected -> ConsolePalette.Accent
                    enabled -> ConsolePalette.BorderStrong
                    else -> ConsolePalette.DisabledBorder
                },
                shape = CircleShape,
            ),
        contentAlignment = Alignment.Center,
    ) {
        if (selected) {
            Box(
                modifier = Modifier
                    .size(11.dp)
                    .clip(CircleShape)
                    .background(ConsolePalette.Accent),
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
