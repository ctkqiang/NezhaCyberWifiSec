package xin.ctkqiang.cyber.console.ui.console

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.drawscope.Stroke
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
                .padding(horizontal = 16.dp, vertical = 10.dp),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            ReticleGlyph(modifier = Modifier.size(30.dp))
            Spacer(Modifier.width(11.dp))
            Column(modifier = Modifier.weight(1f)) {
                Row(verticalAlignment = Alignment.Bottom) {
                    Text(
                        text = ConsoleText.BRAND,
                        style = ConsoleTypography.brand,
                        color = ConsolePalette.TextPrimary,
                    )
                    Spacer(Modifier.width(3.dp))
                    Text(
                        text = "//",
                        style = ConsoleTypography.brand,
                        color = ConsolePalette.Accent,
                    )
                }
                Text(
                    text = ConsoleText.CONSOLE_SUBTITLE,
                    style = ConsoleTypography.brandSubtitle,
                    color = ConsolePalette.TextMuted,
                )
            }
            Spacer(Modifier.width(8.dp))
            ConnectionIndicator(connectionPhase = connectionPhase)
        }
        HorizontalDivider(thickness = 1.dp, color = ConsolePalette.Border)
    }
}

@Composable
private fun ReticleGlyph(modifier: Modifier = Modifier) {
    Canvas(modifier = modifier) {
        val center = Offset(size.width / 2f, size.height / 2f)
        val radius = size.minDimension * 0.32f
        val color = ConsolePalette.Accent
        val stroke = 1.5.dp.toPx()
        drawCircle(
            color = color,
            radius = radius,
            center = center,
            style = Stroke(width = stroke),
        )
        drawLine(
            color = color,
            start = Offset(center.x - size.width * 0.46f, center.y),
            end = Offset(center.x - radius - 3.dp.toPx(), center.y),
            strokeWidth = stroke,
        )
        drawLine(
            color = color,
            start = Offset(center.x + radius + 3.dp.toPx(), center.y),
            end = Offset(center.x + size.width * 0.46f, center.y),
            strokeWidth = stroke,
        )
        drawLine(
            color = color,
            start = Offset(center.x, center.y - size.height * 0.46f),
            end = Offset(center.x, center.y - radius - 3.dp.toPx()),
            strokeWidth = stroke,
        )
        drawLine(
            color = color,
            start = Offset(center.x, center.y + radius + 3.dp.toPx()),
            end = Offset(center.x, center.y + size.height * 0.46f),
            strokeWidth = stroke,
        )
        drawCircle(color = color, radius = 1.8.dp.toPx(), center = center)
    }
}

@Composable
private fun ConnectionIndicator(connectionPhase: ConnectionPhase) {
    val color: Color = when (connectionPhase) {
        ConnectionPhase.ONLINE -> ConsolePalette.Success
        ConnectionPhase.PERMISSION_DENIED,
        ConnectionPhase.UNAVAILABLE,
        ConnectionPhase.BOOTLOADER,
        -> ConsolePalette.Danger
        else -> ConsolePalette.Warning
    }
    Row(verticalAlignment = Alignment.CenterVertically) {
        Box(
            modifier = Modifier
                .size(7.dp)
                .background(color),
        )
        Spacer(Modifier.width(6.dp))
        Text(
            text = connectionPhaseLabel(connectionPhase),
            style = ConsoleTypography.badge,
            color = color,
        )
    }
}
