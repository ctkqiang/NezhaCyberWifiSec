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
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.selection.selectable
import androidx.compose.foundation.selection.selectableGroup
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.unit.dp
import xin.ctkqiang.cyber.console.core.constants.ConsoleText
import xin.ctkqiang.cyber.console.core.constants.DeviceContract
import xin.ctkqiang.cyber.console.ui.theme.ConsolePalette
import xin.ctkqiang.cyber.console.ui.theme.ConsoleTypography

@Composable
fun DurationSelector(
    selectedSeconds: Int,
    onSelect: (Int) -> Unit,
    modifier: Modifier = Modifier,
    enabled: Boolean = true,
) {
    Column(modifier = modifier) {
        Text(
            text = ConsoleText.DURATION,
            style = ConsoleTypography.label,
            color = if (enabled) ConsolePalette.TextSecondary else ConsolePalette.DisabledText,
        )
        Spacer(Modifier.height(6.dp))
        Row(
            modifier = Modifier
                .fillMaxWidth()
                .selectableGroup(),
            horizontalArrangement = Arrangement.spacedBy(6.dp),
        ) {
            DeviceContract.DURATION_OPTIONS_SECONDS.forEach { seconds ->
                DurationOption(
                    seconds = seconds,
                    selected = seconds == selectedSeconds,
                    enabled = enabled,
                    onClick = { onSelect(seconds) },
                    modifier = Modifier.weight(1f),
                )
            }
        }
    }
}

@Composable
private fun DurationOption(
    seconds: Int,
    selected: Boolean,
    enabled: Boolean,
    onClick: () -> Unit,
    modifier: Modifier = Modifier,
) {
    val interactionSource = remember { MutableInteractionSource() }
    val pressed by interactionSource.collectIsPressedAsState()
    val focused by interactionSource.collectIsFocusedAsState()
    val backgroundColor = when {
        selected && enabled -> ConsolePalette.Accent
        selected -> ConsolePalette.AccentSurface
        pressed && enabled -> ConsolePalette.AccentSurface
        else -> ConsolePalette.SurfaceRaised
    }
    val borderColor = when {
        selected && enabled -> ConsolePalette.Accent
        selected -> ConsolePalette.AccentDim
        focused && enabled -> ConsolePalette.Accent
        else -> if (enabled) ConsolePalette.BorderStrong else ConsolePalette.DisabledBorder
    }
    val textColor = when {
        selected && enabled -> ConsolePalette.AccentInk
        selected -> ConsolePalette.AccentDim
        enabled -> ConsolePalette.TextSecondary
        else -> ConsolePalette.DisabledText
    }
    Box(
        modifier = modifier
            .heightIn(min = 48.dp)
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
            .padding(horizontal = 4.dp, vertical = 10.dp),
        contentAlignment = Alignment.Center,
    ) {
        Text(
            text = ConsoleText.durationLabel(seconds),
            style = ConsoleTypography.duration,
            color = textColor,
            textAlign = TextAlign.Center,
            maxLines = 1,
        )
    }
}
