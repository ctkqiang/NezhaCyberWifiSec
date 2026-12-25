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
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.layout.widthIn
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.text.style.TextAlign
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
    DeviceActionConfirmDialog(
        visible = visible,
        title = ConsoleText.RESTART_DIALOG_TITLE,
        body = ConsoleText.RESTART_DIALOG_BODY,
        confirmLabel = ConsoleText.RESTART_DIALOG_CONFIRM,
        onConfirm = onConfirm,
        onDismiss = onDismiss,
    )
}

@Composable
fun BootConfirmDialog(
    visible: Boolean,
    onConfirm: () -> Unit,
    onDismiss: () -> Unit,
) {
    DeviceActionConfirmDialog(
        visible = visible,
        title = ConsoleText.BOOT_DIALOG_TITLE,
        body = ConsoleText.BOOT_DIALOG_BODY,
        confirmLabel = ConsoleText.BOOT_DIALOG_CONFIRM,
        onConfirm = onConfirm,
        onDismiss = onDismiss,
    )
}

@Composable
private fun DeviceActionConfirmDialog(
    visible: Boolean,
    title: String,
    body: String,
    confirmLabel: String,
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
                    .widthIn(max = 440.dp)
                    .fillMaxWidth()
                    .background(ConsolePalette.Surface, RoundedCornerShape(24.dp))
                    .border(1.dp, ConsolePalette.WarningBorder, RoundedCornerShape(24.dp))
                    .padding(22.dp),
            ) {
                Box(
                    modifier = Modifier
                        .size(40.dp)
                        .background(ConsolePalette.WarningSurface, RoundedCornerShape(14.dp)),
                    contentAlignment = Alignment.Center,
                ) {
                    Text(
                        text = "!",
                        style = ConsoleTypography.panelTitle,
                        color = ConsolePalette.Warning,
                        textAlign = TextAlign.Center,
                    )
                }
                Spacer(Modifier.size(16.dp))
                Text(
                    text = title,
                    style = ConsoleTypography.panelTitle,
                    color = ConsolePalette.TextPrimary,
                )
                Spacer(Modifier.size(8.dp))
                Text(
                    text = body,
                    style = ConsoleTypography.body,
                    color = ConsolePalette.TextSecondary,
                )
                Spacer(Modifier.size(22.dp))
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
                        text = confirmLabel,
                        onClick = onConfirm,
                        tone = TerminalButtonTone.WARNING,
                    )
                }
            }
        }
    }
}
