package xin.ctkqiang.cyber.console.ui.console

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.layout.widthIn
import androidx.compose.ui.graphics.RectangleShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.semantics.clearAndSetSemantics
import androidx.compose.ui.unit.dp
import xin.ctkqiang.cyber.console.core.constants.ConsoleText
import xin.ctkqiang.cyber.console.ui.components.BlinkingCursor
import xin.ctkqiang.cyber.console.ui.components.ConsoleBadge
import xin.ctkqiang.cyber.console.ui.theme.ConsolePalette
import xin.ctkqiang.cyber.console.ui.theme.ConsoleTypography

@Composable
fun ConsoleTopBar(
    connectionPhase: ConnectionPhase,
    modifier: Modifier = Modifier,
) {
    BoxWithConstraints(
        modifier = modifier
            .fillMaxWidth()
            .background(ConsolePalette.Surface),
    ) {
        val horizontalPadding = if (maxWidth >= 600.dp) 24.dp else 16.dp
        Box(
            modifier = Modifier.fillMaxWidth(),
            contentAlignment = Alignment.Center,
        ) {
            Row(
                modifier = Modifier
                    .widthIn(max = 1280.dp)
                    .fillMaxWidth()
                    .padding(horizontal = horizontalPadding, vertical = 10.dp),
                verticalAlignment = Alignment.CenterVertically,
            ) {
                BrandMark()
                Spacer(Modifier.width(12.dp))
                Column(modifier = Modifier.weight(1f)) {
                    Row(verticalAlignment = Alignment.Bottom) {
                        Text(
                            text = ConsoleText.BRAND,
                            style = ConsoleTypography.brand,
                            color = ConsolePalette.TextPrimary,
                        )
                        Spacer(Modifier.width(4.dp))
                        BlinkingCursor(modifier = Modifier.padding(bottom = 3.dp))
                    }
                    Text(
                        text = ConsoleText.CONSOLE_SUBTITLE,
                        style = ConsoleTypography.brandSubtitle,
                        color = ConsolePalette.TextMuted,
                    )
                }
                Spacer(Modifier.width(10.dp))
                ConsoleBadge(
                    text = connectionPhaseLabel(connectionPhase),
                    tone = connectionPhaseTone(connectionPhase),
                )
            }
        }
    }
}

@Composable
private fun BrandMark() {
    Box(
        modifier = Modifier
            .size(40.dp)
            .background(ConsolePalette.SurfaceRaised, RectangleShape)
            .border(1.dp, ConsolePalette.BorderStrong, RectangleShape)
            .clearAndSetSemantics { },
        contentAlignment = Alignment.Center,
    ) {
        Text(
            text = ConsoleText.BRAND_MARK,
            style = ConsoleTypography.brandMark,
            color = ConsolePalette.Accent,
        )
        Box(
            modifier = Modifier
                .align(Alignment.TopEnd)
                .padding(4.dp)
                .size(4.dp)
                .background(ConsolePalette.Warning, RectangleShape),
        )
    }
}
