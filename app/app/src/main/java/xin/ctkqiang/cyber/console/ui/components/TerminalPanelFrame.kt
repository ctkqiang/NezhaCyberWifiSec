package xin.ctkqiang.cyber.console.ui.components

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxScope
import androidx.compose.ui.graphics.RectangleShape
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.unit.dp
import xin.ctkqiang.cyber.console.ui.theme.ConsolePalette

@Composable
fun TerminalPanelFrame(
    modifier: Modifier = Modifier,
    content: @Composable BoxScope.() -> Unit,
) {
    Box(
        modifier = modifier
            .background(ConsolePalette.Surface, RectangleShape)
            .border(1.dp, ConsolePalette.Border, RectangleShape),
    ) {
        content()
        Canvas(Modifier.matchParentSize()) {
            val inset = 1.dp.toPx()
            val tickLength = 8.dp.toPx()
            val strokeWidth = 1.5.dp.toPx()
            val tickColor = ConsolePalette.AccentDim.copy(alpha = 0.55f)
            val right = size.width - inset
            val bottom = size.height - inset
            drawLine(tickColor, Offset(inset, inset), Offset(inset + tickLength, inset), strokeWidth)
            drawLine(tickColor, Offset(inset, inset), Offset(inset, inset + tickLength), strokeWidth)
            drawLine(tickColor, Offset(right, inset), Offset(right - tickLength, inset), strokeWidth)
            drawLine(tickColor, Offset(right, inset), Offset(right, inset + tickLength), strokeWidth)
            drawLine(tickColor, Offset(inset, bottom), Offset(inset + tickLength, bottom), strokeWidth)
            drawLine(tickColor, Offset(inset, bottom), Offset(inset, bottom - tickLength), strokeWidth)
            drawLine(tickColor, Offset(right, bottom), Offset(right - tickLength, bottom), strokeWidth)
            drawLine(tickColor, Offset(right, bottom), Offset(right, bottom - tickLength), strokeWidth)
        }
    }
}
