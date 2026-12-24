package xin.ctkqiang.cyber.console.ui.console

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.layout.widthIn
import androidx.compose.ui.graphics.RectangleShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import androidx.compose.ui.window.Dialog
import androidx.compose.ui.window.DialogProperties
import xin.ctkqiang.cyber.console.core.constants.ConsoleText
import xin.ctkqiang.cyber.console.ui.components.TerminalButton
import xin.ctkqiang.cyber.console.ui.components.TerminalButtonTone
import xin.ctkqiang.cyber.console.ui.theme.ConsolePalette
import xin.ctkqiang.cyber.console.ui.theme.ConsoleTypography

@Composable
fun RestartConfirmDialog(
    visible: Boolean,
    onConfirm: () -> Unit,
    onDismiss: () -> Unit,
) {
    if (!visible) {
        return
    }
    Dialog(
        onDismissRequest = onDismiss,
        properties = DialogProperties(
            dismissOnBackPress = true,
            dismissOnClickOutside = true,
            usePlatformDefaultWidth = false,
        ),
    ) {
        Box(
            modifier = Modifier
                .fillMaxSize()
                .padding(horizontal = 20.dp, vertical = 24.dp),
            contentAlignment = Alignment.Center,
        ) {
            Column(
                modifier = Modifier
                    .widthIn(max = 480.dp)
                    .fillMaxWidth()
                    .background(ConsolePalette.Surface, RectangleShape)
                    .border(1.dp, ConsolePalette.WarningBorder, RectangleShape)
                    .padding(18.dp),
            ) {
                Row(verticalAlignment = Alignment.CenterVertically) {
                    Box(
                        modifier = Modifier
                            .size(6.dp)
                            .background(ConsolePalette.Warning, RectangleShape),
                    )
                    Spacer(Modifier.width(8.dp))
                    Text(
                        text = ConsoleText.RESTART_DIALOG_TITLE,
                        style = ConsoleTypography.panelTitle,
                        color = ConsolePalette.Warning,
                        modifier = Modifier.weight(1f),
                    )
                    Text(
                        text = "[ ! ]",
                        style = ConsoleTypography.panelIndex,
                        color = ConsolePalette.Warning,
                    )
                }
                Spacer(Modifier.height(12.dp))
                Text(
                    text = ConsoleText.RESTART_DIALOG_BODY,
                    style = ConsoleTypography.body,
                    color = ConsolePalette.TextSecondary,
                )
                Spacer(Modifier.height(18.dp))
                Row(
                    modifier = Modifier.fillMaxWidth(),
                    horizontalArrangement = Arrangement.End,
                    verticalAlignment = Alignment.CenterVertically,
                ) {
                    TerminalButton(
                        text = ConsoleText.CANCEL,
                        onClick = onDismiss,
                        tone = TerminalButtonTone.SECONDARY,
                    )
                    Spacer(Modifier.width(8.dp))
                    TerminalButton(
                        text = ConsoleText.RESTART_DIALOG_CONFIRM,
                        onClick = onConfirm,
                        tone = TerminalButtonTone.DANGER,
                    )
                }
            }
        }
    }
}
