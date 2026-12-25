package xin.ctkqiang.cyber.console.ui.components

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.interaction.collectIsFocusedAsState
import androidx.compose.foundation.interaction.collectIsPressedAsState
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.unit.dp
import xin.ctkqiang.cyber.console.ui.theme.ConsolePalette
import xin.ctkqiang.cyber.console.ui.theme.ConsoleTypography

@Composable
fun TerminalButton(
    text: String,
    onClick: () -> Unit,
    modifier: Modifier = Modifier,
    enabled: Boolean = true,
    tone: TerminalButtonTone = TerminalButtonTone.SECONDARY,
    compact: Boolean = false,
    textStyle: TextStyle = if (compact) ConsoleTypography.buttonSmall else ConsoleTypography.button,
) {
    val interactionSource = remember { MutableInteractionSource() }
    val pressed by interactionSource.collectIsPressedAsState()
    val focused by interactionSource.collectIsFocusedAsState()
    val backgroundColor = terminalBackgroundColor(tone, enabled, pressed)
    val borderColor = terminalBorderColor(tone, enabled, pressed, focused)
    val contentColor = terminalContentColor(tone, enabled, pressed)

    Box(
        modifier = modifier
            .heightIn(min = 48.dp)
            .background(backgroundColor, RoundedCornerShape(16.dp))
            .border(1.dp, borderColor, RoundedCornerShape(16.dp))
            .clickable(
                interactionSource = interactionSource,
                indication = null,
                enabled = enabled,
                role = Role.Button,
                onClick = onClick,
            )
            .padding(
                horizontal = if (compact) 10.dp else 16.dp,
                vertical = if (compact) 8.dp else 10.dp,
            ),
        contentAlignment = Alignment.Center,
    ) {
        Text(
            text = text,
            style = textStyle,
            color = contentColor,
            textAlign = TextAlign.Center,
            maxLines = 2,
        )
    }
}

private fun terminalBackgroundColor(
    tone: TerminalButtonTone,
    enabled: Boolean,
    pressed: Boolean,
): Color {
    if (!enabled) {
        return ConsolePalette.Surface
    }
    return when (tone) {
        TerminalButtonTone.PRIMARY -> if (pressed) ConsolePalette.AccentDim else ConsolePalette.Accent
        TerminalButtonTone.SECONDARY -> if (pressed) ConsolePalette.AccentSurface else ConsolePalette.SurfaceRaised
        TerminalButtonTone.WARNING -> if (pressed) ConsolePalette.WarningSurface else ConsolePalette.SurfaceRaised
        TerminalButtonTone.DANGER -> if (pressed) ConsolePalette.DangerSurface else ConsolePalette.SurfaceRaised
    }
}

private fun terminalBorderColor(
    tone: TerminalButtonTone,
    enabled: Boolean,
    pressed: Boolean,
    focused: Boolean,
): Color {
    if (!enabled) {
        return ConsolePalette.DisabledBorder
    }
    if (focused) {
        return when (tone) {
            TerminalButtonTone.PRIMARY -> ConsolePalette.TextPrimary
            TerminalButtonTone.SECONDARY -> ConsolePalette.Accent
            TerminalButtonTone.WARNING -> ConsolePalette.Warning
            TerminalButtonTone.DANGER -> ConsolePalette.Danger
        }
    }
    return when (tone) {
        TerminalButtonTone.PRIMARY -> ConsolePalette.Accent
        TerminalButtonTone.SECONDARY -> if (pressed) ConsolePalette.Accent else ConsolePalette.BorderStrong
        TerminalButtonTone.WARNING -> if (pressed) ConsolePalette.Warning else ConsolePalette.WarningBorder
        TerminalButtonTone.DANGER -> if (pressed) ConsolePalette.Danger else ConsolePalette.DangerBorder
    }
}

private fun terminalContentColor(
    tone: TerminalButtonTone,
    enabled: Boolean,
    pressed: Boolean,
): Color {
    if (!enabled) {
        return ConsolePalette.DisabledText
    }
    return when (tone) {
        TerminalButtonTone.PRIMARY -> ConsolePalette.AccentInk
        TerminalButtonTone.SECONDARY -> if (pressed) ConsolePalette.Accent else ConsolePalette.TextPrimary
        TerminalButtonTone.WARNING -> ConsolePalette.Warning
        TerminalButtonTone.DANGER -> ConsolePalette.Danger
    }
}
