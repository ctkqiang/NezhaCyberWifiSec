package xin.ctkqiang.cyber.console.ui.components

import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ColumnScope
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.RowScope
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import xin.ctkqiang.cyber.console.ui.theme.ConsolePalette
import xin.ctkqiang.cyber.console.ui.theme.ConsoleTypography

@Composable
fun ConsolePanelHeader(
    index: String,
    title: String,
    modifier: Modifier = Modifier,
    trailing: (@Composable RowScope.() -> Unit)? = null,
) {
    Column(modifier = modifier.fillMaxWidth()) {
        Row(
            modifier = Modifier
                .fillMaxWidth()
                .padding(start = 14.dp, end = 12.dp, top = 11.dp, bottom = 9.dp),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            Text(
                text = index,
                style = ConsoleTypography.panelIndex,
                color = ConsolePalette.Accent,
            )
            Spacer(Modifier.width(6.dp))
            Text(
                text = "//",
                style = ConsoleTypography.panelIndex,
                color = ConsolePalette.AccentDim,
            )
            Spacer(Modifier.width(7.dp))
            Text(
                text = title,
                style = ConsoleTypography.panelTitle,
                color = ConsolePalette.TextPrimary,
            )
            Spacer(Modifier.weight(1f))
            if (trailing != null) {
                Spacer(Modifier.width(10.dp))
                trailing()
            }
        }
        HorizontalDivider(thickness = 1.dp, color = ConsolePalette.Border)
    }
}

@Composable
fun ConsolePanel(
    index: String,
    title: String,
    modifier: Modifier = Modifier,
    trailing: (@Composable RowScope.() -> Unit)? = null,
    content: @Composable ColumnScope.() -> Unit,
) {
    TerminalPanelFrame(modifier = modifier) {
        Column(modifier = Modifier.fillMaxWidth()) {
            ConsolePanelHeader(
                index = index,
                title = title,
                trailing = trailing,
            )
            Column(
                modifier = Modifier
                    .fillMaxWidth()
                    .padding(horizontal = 14.dp)
                    .padding(top = 12.dp, bottom = 14.dp),
                content = content,
            )
        }
    }
}
