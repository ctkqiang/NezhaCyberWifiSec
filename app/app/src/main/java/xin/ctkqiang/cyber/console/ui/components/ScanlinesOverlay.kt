package xin.ctkqiang.cyber.console.ui.components

import androidx.compose.foundation.Canvas
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.unit.dp
import xin.ctkqiang.cyber.console.ui.theme.ConsolePalette

@Composable
fun ScanlinesOverlay(modifier: Modifier = Modifier) {
    Canvas(modifier = modifier) {
        val lineSpacing = 4.dp.toPx()
        val lineThickness = 1.dp.toPx()
        var position = 0f
        while (position < size.height) {
            drawRect(
                color = ConsolePalette.Scanline,
                topLeft = Offset(0f, position),
                size = Size(size.width, lineThickness),
            )
            position += lineSpacing
        }
    }
}
