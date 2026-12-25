package xin.ctkqiang.cyber.console.ui.components

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import xin.ctkqiang.cyber.console.ui.theme.ConsolePalette
import xin.ctkqiang.cyber.console.ui.theme.ConsoleTone
import xin.ctkqiang.cyber.console.ui.theme.ConsoleTypography

@Composable
fun ConsoleBadge(
    text: String,
    tone: ConsoleTone,
    modifier: Modifier = Modifier,
) {
    val foreground = badgeForeground(tone)
    val background = badgeBackground(tone)
    val border = badgeBorder(tone)
    Box(
        modifier = modifier
            .background(background, RoundedCornerShape(2.dp))
            .border(1.dp, border, RoundedCornerShape(2.dp))
            .padding(horizontal = 7.dp, vertical = 3.dp),
    ) {
        Text(
            text = "[ $text ]",
            style = ConsoleTypography.badge,
            color = foreground,
        )
    }
}

private fun badgeForeground(tone: ConsoleTone): Color {
    return when (tone) {
        ConsoleTone.NEUTRAL -> ConsolePalette.TextSecondary
        ConsoleTone.ACCENT -> ConsolePalette.Accent
        ConsoleTone.WARNING -> ConsolePalette.Warning
        ConsoleTone.DANGER -> ConsolePalette.Danger
    }
}

private fun badgeBackground(tone: ConsoleTone): Color {
    return when (tone) {
        ConsoleTone.NEUTRAL -> ConsolePalette.SurfaceRaised
        ConsoleTone.ACCENT -> ConsolePalette.AccentSurface
        ConsoleTone.WARNING -> ConsolePalette.WarningSurface
        ConsoleTone.DANGER -> ConsolePalette.DangerSurface
    }
}

private fun badgeBorder(tone: ConsoleTone): Color {
    return when (tone) {
        ConsoleTone.NEUTRAL -> ConsolePalette.Border
        ConsoleTone.ACCENT -> ConsolePalette.AccentDim
        ConsoleTone.WARNING -> ConsolePalette.WarningBorder
        ConsoleTone.DANGER -> ConsolePalette.DangerBorder
    }
}
