package xin.ctkqiang.cyber.console.ui.components

import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.semantics.clearAndSetSemantics
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.unit.sp
import xin.ctkqiang.cyber.console.ui.theme.ConsolePalette
import kotlinx.coroutines.delay

@Composable
fun BlinkingCursor(
    modifier: Modifier = Modifier,
    color: Color = ConsolePalette.Accent,
    textStyle: TextStyle = TextStyle(fontSize = 18.sp, lineHeight = 22.sp),
) {
    var visible by remember { mutableStateOf(true) }
    LaunchedEffect(Unit) {
        while (true) {
            delay(620L)
            visible = !visible
        }
    }
    Text(
        text = "▌",
        modifier = modifier.clearAndSetSemantics { },
        style = textStyle,
        color = color.copy(alpha = if (visible) 0.95f else 0.12f),
    )
}
