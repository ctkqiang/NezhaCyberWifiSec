package xin.ctkqiang.cyber.console.ui.console

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.selection.selectable
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.StrokeJoin
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.unit.dp
import xin.ctkqiang.cyber.console.ui.theme.ConsolePalette
import xin.ctkqiang.cyber.console.ui.theme.ConsoleTypography

@Composable
fun ConsoleBottomBar(
    selectedTab: ConsoleTab,
    onSelectTab: (ConsoleTab) -> Unit,
    modifier: Modifier = Modifier,
) {
    Column(modifier = modifier.fillMaxWidth().background(ConsolePalette.Surface)) {
        HorizontalDivider(thickness = 1.dp, color = ConsolePalette.Border)
        Row(
            modifier = Modifier
                .fillMaxWidth()
                .padding(horizontal = 12.dp, vertical = 8.dp),
            horizontalArrangement = Arrangement.spacedBy(4.dp),
        ) {
            ConsoleTab.entries.forEach { tab ->
                val selected = tab == selectedTab
                Column(
                    modifier = Modifier
                        .weight(1f)
                        .heightIn(min = 58.dp)
                        .clip(RoundedCornerShape(18.dp))
                        .background(if (selected) ConsolePalette.AccentSurface else Color.Transparent)
                        .selectable(
                            selected = selected,
                            role = Role.Tab,
                            onClick = { onSelectTab(tab) },
                        )
                        .padding(vertical = 8.dp),
                    horizontalAlignment = Alignment.CenterHorizontally,
                    verticalArrangement = Arrangement.Center,
                ) {
                    TabGlyph(
                        tab = tab,
                        color = if (selected) ConsolePalette.Accent else ConsolePalette.TextMuted,
                        modifier = Modifier.size(22.dp),
                    )
                    Spacer(Modifier.size(4.dp))
                    Text(
                        text = tab.label,
                        style = ConsoleTypography.badge,
                        color = if (selected) ConsolePalette.Accent else ConsolePalette.TextMuted,
                    )
                }
            }
        }
    }
}

@Composable
private fun TabGlyph(
    tab: ConsoleTab,
    color: Color,
    modifier: Modifier = Modifier,
) {
    Canvas(modifier = modifier) {
        val width = size.width
        val height = size.height
        val strokeWidth = 2.dp.toPx()
        val stroke = Stroke(
            width = strokeWidth,
            cap = StrokeCap.Round,
            join = StrokeJoin.Round,
        )
        when (tab) {
            ConsoleTab.OVERVIEW -> {
                val tile = Size(width * 0.35f, height * 0.35f)
                val corner = CornerRadius(width * 0.08f, height * 0.08f)
                drawRoundRect(
                    color = color,
                    topLeft = Offset(width * 0.08f, height * 0.08f),
                    size = tile,
                    cornerRadius = corner,
                    style = stroke,
                )
                drawRoundRect(
                    color = color,
                    topLeft = Offset(width * 0.57f, height * 0.08f),
                    size = tile,
                    cornerRadius = corner,
                    style = stroke,
                )
                drawRoundRect(
                    color = color,
                    topLeft = Offset(width * 0.08f, height * 0.57f),
                    size = tile,
                    cornerRadius = corner,
                    style = stroke,
                )
                drawRoundRect(
                    color = color,
                    topLeft = Offset(width * 0.57f, height * 0.57f),
                    size = tile,
                    cornerRadius = corner,
                    style = stroke,
                )
            }
            ConsoleTab.WIFI -> {
                val centerX = width / 2f
                val centerY = height * 0.80f
                for (level in 0..2) {
                    val radius = width * (0.22f + level * 0.16f)
                    drawArc(
                        color = color,
                        startAngle = -138f,
                        sweepAngle = 96f,
                        useCenter = false,
                        topLeft = Offset(centerX - radius, centerY - radius),
                        size = Size(radius * 2f, radius * 2f),
                        style = stroke,
                    )
                }
                drawCircle(
                    color = color,
                    radius = strokeWidth * 0.85f,
                    center = Offset(centerX, centerY),
                )
            }
            ConsoleTab.BLUETOOTH -> {
                val path = Path().apply {
                    moveTo(width * 0.50f, height * 0.03f)
                    lineTo(width * 0.80f, height * 0.27f)
                    lineTo(width * 0.24f, height * 0.73f)
                    moveTo(width * 0.24f, height * 0.28f)
                    lineTo(width * 0.80f, height * 0.74f)
                    lineTo(width * 0.50f, height * 0.97f)
                    moveTo(width * 0.50f, height * 0.03f)
                    lineTo(width * 0.50f, height * 0.97f)
                }
                drawPath(path = path, color = color, style = stroke)
            }
            ConsoleTab.LOGS -> {
                for (level in 0..2) {
                    val y = height * (0.25f + level * 0.25f)
                    drawCircle(
                        color = color,
                        radius = strokeWidth * 0.65f,
                        center = Offset(width * 0.13f, y),
                    )
                    drawLine(
                        color = color,
                        start = Offset(width * 0.30f, y),
                        end = Offset(width * 0.92f, y),
                        strokeWidth = strokeWidth,
                        cap = StrokeCap.Round,
                    )
                }
            }
        }
    }
}
