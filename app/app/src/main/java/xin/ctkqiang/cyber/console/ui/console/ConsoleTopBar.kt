package xin.ctkqiang.cyber.console.ui.console

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import xin.ctkqiang.cyber.console.core.constants.ConsoleText
import xin.ctkqiang.cyber.console.ui.theme.ConsolePalette
import xin.ctkqiang.cyber.console.ui.theme.ConsoleTypography

@Composable
fun ConsoleTopBar(
    connectionPhase: ConnectionPhase,
    modifier: Modifier = Modifier,
) {
    Column(modifier = modifier.fillMaxWidth().background(ConsolePalette.Surface)) {
        Row(
            modifier = Modifier
                .fillMaxWidth()
                .padding(horizontal = 20.dp, vertical = 12.dp),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            BrandMark()
            Spacer(Modifier.width(12.dp))
            Column(modifier = Modifier.weight(1f)) {
                Text(
                    text = ConsoleText.BRAND,
                    style = ConsoleTypography.brand,
                    color = ConsolePalette.TextPrimary,
                )
                Text(
                    text = ConsoleText.CONSOLE_SUBTITLE,
                    style = ConsoleTypography.brandSubtitle,
                    color = ConsolePalette.TextMuted,
                )
            }
            Spacer(Modifier.width(10.dp))
            ConnectionStatusPill(connectionPhase = connectionPhase)
        }
        HorizontalDivider(
            thickness = 1.dp,
            color = ConsolePalette.Border,
        )
    }
}

@Composable
private fun BrandMark() {
    Box(
        modifier = Modifier
            .size(42.dp)
            .clip(RoundedCornerShape(14.dp))
            .background(
                Brush.linearGradient(
                    colors = listOf(ConsolePalette.Accent, ConsolePalette.AccentDim),
                ),
            ),
        contentAlignment = Alignment.Center,
    ) {
        Text(
            text = "N",
            style = ConsoleTypography.brandMark,
            color = ConsolePalette.AccentInk,
            fontWeight = FontWeight.ExtraBold,
        )
    }
}

@Composable
private fun ConnectionStatusPill(connectionPhase: ConnectionPhase) {
    val foreground: Color
    val background: Color
    val border: Color
    when (connectionPhase) {
        ConnectionPhase.ONLINE -> {
            foreground = ConsolePalette.Success
            background = ConsolePalette.SuccessSurface
            border = ConsolePalette.SuccessBorder
        }
        ConnectionPhase.PERMISSION_DENIED,
        ConnectionPhase.UNAVAILABLE,
        ConnectionPhase.BOOTLOADER,
        -> {
            foreground = ConsolePalette.Danger
            background = ConsolePalette.DangerSurface
            border = ConsolePalette.DangerBorder
        }
        else -> {
            foreground = ConsolePalette.Warning
            background = ConsolePalette.WarningSurface
            border = ConsolePalette.WarningBorder
        }
    }
    val shape = RoundedCornerShape(50)
    Row(
        modifier = Modifier
            .clip(shape)
            .background(background)
            .border(1.dp, border, shape)
            .padding(horizontal = 12.dp, vertical = 7.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Box(
            modifier = Modifier
                .size(7.dp)
                .clip(CircleShape)
                .background(foreground),
        )
        Spacer(Modifier.width(6.dp))
        Text(
            text = connectionPhaseLabel(connectionPhase),
            style = ConsoleTypography.badge,
            color = foreground,
        )
    }
}
