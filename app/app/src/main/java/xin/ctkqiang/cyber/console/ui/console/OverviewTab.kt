package xin.ctkqiang.cyber.console.ui.console

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import xin.ctkqiang.cyber.console.core.constants.ConsoleText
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
            .padding(horizontal = 16.dp)
            .padding(top = 14.dp, bottom = 24.dp),
        verticalArrangement = Arrangement.spacedBy(14.dp),
    ) {
        ConnectionPanel(
            state = state,
            onRetryConnection = onRetryConnection,
            onOpenSystemSettings = onOpenSystemSettings,
            onRequestRestart = onRequestRestart,
            onRequestBoot = onRequestBoot,
            modifier = Modifier.fillMaxWidth(),
        )
        OverviewSummary(state = state)
        OverviewScopeNote()
    }
}

@Composable
private fun OverviewSummary(state: ConsoleUiState) {
    Row(
        modifier = Modifier.fillMaxWidth(),
        horizontalArrangement = Arrangement.spacedBy(10.dp),
    ) {
        OverviewStat(
            label = ConsoleText.OVERVIEW_ACCESS_POINTS,
            value = if (state.accessPointsLoaded || state.deviceStatus != null) {
                state.accessPoints.size.toString()
            } else {
                ConsoleText.UNKNOWN_VALUE
            },
            modifier = Modifier.weight(1f),
        )
        OverviewStat(
            label = ConsoleText.OVERVIEW_BLUETOOTH,
            value = if (state.bluetoothLoaded) {
                state.bluetoothDevices.size.toString()
            } else {
                ConsoleText.UNKNOWN_VALUE
            },
            modifier = Modifier.weight(1f),
        )
        OverviewStat(
            label = ConsoleText.OVERVIEW_LOG_LINES,
            value = state.logs.size.toString(),
            modifier = Modifier.weight(1f),
        )
    }
}

@Composable
private fun OverviewStat(
    label: String,
    value: String,
    modifier: Modifier = Modifier,
) {
    Column(
        modifier = modifier
            .background(ConsolePalette.Surface, RoundedCornerShape(18.dp))
            .border(1.dp, ConsolePalette.Border, RoundedCornerShape(18.dp))
            .padding(horizontal = 14.dp, vertical = 14.dp),
    ) {
        Text(
            text = value,
            style = ConsoleTypography.panelTitle.copy(fontSize = 26.sp, lineHeight = 30.sp),
            color = ConsolePalette.TextPrimary,
        )
        Spacer(Modifier.size(2.dp))
        Text(
            text = label,
            style = ConsoleTypography.label,
            color = ConsolePalette.TextMuted,
            maxLines = 1,
        )
    }
}

@Composable
private fun OverviewScopeNote() {
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .background(ConsolePalette.Surface, RoundedCornerShape(18.dp))
            .border(1.dp, ConsolePalette.Border, RoundedCornerShape(18.dp))
            .padding(horizontal = 16.dp, vertical = 14.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Spacer(
            modifier = Modifier
                .size(7.dp)
                .background(ConsolePalette.Warning, RoundedCornerShape(50)),
        )
        Spacer(Modifier.size(10.dp))
        Text(
            text = ConsoleText.OVERVIEW_SCOPE_NOTE,
            style = ConsoleTypography.helper,
            color = ConsolePalette.TextMuted,
            modifier = Modifier.weight(1f),
        )
    }
}
