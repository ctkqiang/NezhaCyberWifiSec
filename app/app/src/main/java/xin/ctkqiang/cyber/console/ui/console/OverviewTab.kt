package xin.ctkqiang.cyber.console.ui.console

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import xin.ctkqiang.cyber.console.core.constants.ConsoleText
import xin.ctkqiang.cyber.console.ui.components.ConsolePanel
import xin.ctkqiang.cyber.console.ui.theme.ConsolePalette
import xin.ctkqiang.cyber.console.ui.theme.ConsoleTypography

@Composable
fun OverviewTab(
    state: ConsoleUiState,
    onRetryConnection: () -> Unit,
    onOpenSystemSettings: () -> Unit,
    onRequestRestart: () -> Unit,
    onRequestBoot: () -> Unit,
    modifier: Modifier = Modifier,
) {
    Column(
        modifier = modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(horizontal = 14.dp)
            .padding(top = 12.dp, bottom = 24.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp),
    ) {
        ConnectionPanel(
            state = state,
            onRetryConnection = onRetryConnection,
            onOpenSystemSettings = onOpenSystemSettings,
            onRequestRestart = onRequestRestart,
            onRequestBoot = onRequestBoot,
            modifier = Modifier.fillMaxWidth(),
        )
        OverviewSnapshot(state = state)
        Text(
            text = "// ${ConsoleText.OVERVIEW_SCOPE_NOTE}",
            style = ConsoleTypography.footer,
            color = ConsolePalette.Footer,
            modifier = Modifier.padding(horizontal = 2.dp),
        )
    }
}

@Composable
private fun OverviewSnapshot(state: ConsoleUiState) {
    ConsolePanel(
        index = "00",
        title = "会话快照",
        modifier = Modifier.fillMaxWidth(),
    ) {
        Row(
            modifier = Modifier.fillMaxWidth(),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            SnapshotCell(
                label = ConsoleText.OVERVIEW_ACCESS_POINTS,
                value = if (state.accessPointsLoaded || state.deviceStatus != null) {
                    state.accessPoints.size.toString()
                } else {
                    ConsoleText.UNKNOWN_VALUE
                },
                modifier = Modifier.weight(1f),
            )
            SnapshotDivider()
            SnapshotCell(
                label = ConsoleText.OVERVIEW_BLUETOOTH,
                value = if (state.bluetoothLoaded) {
                    state.bluetoothDevices.size.toString()
                } else {
                    ConsoleText.UNKNOWN_VALUE
                },
                modifier = Modifier.weight(1f),
            )
            SnapshotDivider()
            SnapshotCell(
                label = ConsoleText.OVERVIEW_LOG_LINES,
                value = state.logs.size.toString(),
                modifier = Modifier.weight(1f),
            )
        }
    }
}

@Composable
private fun SnapshotCell(
    label: String,
    value: String,
    modifier: Modifier = Modifier,
) {
    Column(modifier = modifier) {
        Text(
            text = label,
            style = ConsoleTypography.label,
            color = ConsolePalette.TextMuted,
        )
        Spacer(Modifier.height(2.dp))
        Text(
            text = value,
            style = ConsoleTypography.frameCount,
            color = ConsolePalette.TextPrimary,
        )
    }
}

@Composable
private fun SnapshotDivider() {
    Box(
        modifier = Modifier
            .padding(horizontal = 12.dp)
            .width(1.dp)
            .height(30.dp)
            .background(ConsolePalette.Border),
    )
}
