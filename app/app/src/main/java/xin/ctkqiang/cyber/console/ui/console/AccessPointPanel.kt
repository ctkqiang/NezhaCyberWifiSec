package xin.ctkqiang.cyber.console.ui.console

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.lazy.rememberLazyListState
import androidx.compose.ui.graphics.RectangleShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.unit.dp
import xin.ctkqiang.cyber.console.core.constants.ConsoleText
import xin.ctkqiang.cyber.console.data.model.AccessPoint
import xin.ctkqiang.cyber.console.ui.components.AccessPointRow
import xin.ctkqiang.cyber.console.ui.components.ConsolePanel
import xin.ctkqiang.cyber.console.ui.components.TerminalButton
import xin.ctkqiang.cyber.console.ui.components.TerminalButtonTone
import xin.ctkqiang.cyber.console.ui.theme.ConsolePalette
import xin.ctkqiang.cyber.console.ui.theme.ConsoleTypography

@Composable
fun AccessPointPanel(
    state: ConsoleUiState,
    onScanClick: () -> Unit,
    onSelectAccessPoint: (AccessPoint) -> Unit,
    modifier: Modifier = Modifier,
) {
    val listState = rememberLazyListState()
    val scanHint = scanHintText(state)
    val scanHintColor = if (
        state.scanInProgress ||
        state.loadingAccessPoints ||
        (state.connectionPhase == ConnectionPhase.ONLINE && state.deviceStatus?.attackActive == true)
    ) {
        ConsolePalette.Warning
    } else {
        ConsolePalette.TextMuted
    }
    val scanButtonText = when {
        state.loadingAccessPoints -> ConsoleText.SCAN_READING_RESULTS
        state.scanInProgress -> ConsoleText.SCAN_BUSY
        else -> ConsoleText.SCAN_IDLE
    }
    val selectionEnabled = state.canSelectAccessPoint()

    ConsolePanel(
        index = ConsoleText.PANEL_INDEX_ACCESS_POINTS,
        title = ConsoleText.PANEL_TITLE_ACCESS_POINTS,
        modifier = modifier,
        trailing = {
            Text(
                text = ConsoleText.accessPointCountShort(state.accessPoints.size),
                style = ConsoleTypography.helper,
                color = ConsolePalette.TextMuted,
            )
        },
    ) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            TerminalButton(
                text = scanButtonText,
                onClick = onScanClick,
                enabled = state.canScanAccessPoints(),
                tone = TerminalButtonTone.PRIMARY,
            )
            Spacer(Modifier.width(12.dp))
            Text(
                text = scanHint,
                style = ConsoleTypography.helper,
                color = scanHintColor,
                modifier = Modifier.weight(1f),
            )
        }
        if (state.accessPoints.isNotEmpty()) {
            Spacer(Modifier.height(10.dp))
            if (!selectionEnabled) {
                Text(
                    text = ConsoleText.SELECTION_LOCKED_HINT,
                    style = ConsoleTypography.helper,
                    color = ConsolePalette.Warning,
                )
                Spacer(Modifier.height(6.dp))
            }
            LazyColumn(
                state = listState,
                modifier = Modifier
                    .fillMaxWidth()
                    .heightIn(max = 360.dp),
                verticalArrangement = Arrangement.spacedBy(6.dp),
            ) {
                items(
                    items = state.accessPoints,
                    key = { accessPoint -> "${accessPoint.index}:${accessPoint.accessPointAddress}" },
                ) { accessPoint ->
                    val selected = state.selectedAccessPoint?.let { target ->
                        target.index == accessPoint.index &&
                            target.accessPointAddress == accessPoint.accessPointAddress
                    } == true
                    AccessPointRow(
                        accessPoint = accessPoint,
                        selected = selected,
                        enabled = selectionEnabled,
                        onClick = { onSelectAccessPoint(accessPoint) },
                    )
                }
            }
            if (state.accessPoints.size > 4) {
                Spacer(Modifier.height(6.dp))
                Text(
                    text = ConsoleText.ACCESS_POINT_SCROLL_HINT,
                    style = ConsoleTypography.helper,
                    color = ConsolePalette.TextMuted,
                )
            }
        } else {
            Spacer(Modifier.height(10.dp))
            AccessPointEmptyState(
                title = emptyListTitle(state),
                body = emptyListBody(state),
            )
        }
    }
}

@Composable
private fun AccessPointEmptyState(
    title: String,
    body: String,
) {
    Box(
        modifier = Modifier
            .fillMaxWidth()
            .background(ConsolePalette.Field, RectangleShape)
            .border(1.dp, ConsolePalette.Border, RectangleShape)
            .padding(horizontal = 14.dp, vertical = 20.dp),
        contentAlignment = Alignment.Center,
    ) {
        Column(horizontalAlignment = Alignment.CenterHorizontally) {
            Text(
                text = "> $title",
                style = ConsoleTypography.emptyTitle,
                color = ConsolePalette.TextPrimary,
                textAlign = TextAlign.Center,
            )
            Spacer(Modifier.heightIn(min = 4.dp))
            Text(
                text = body,
                style = ConsoleTypography.emptyBody,
                color = ConsolePalette.TextSecondary,
                textAlign = TextAlign.Center,
            )
        }
    }
}

private fun scanHintText(state: ConsoleUiState): String {
    val status = state.deviceStatus
    return when {
        state.connectionPhase != ConnectionPhase.ONLINE -> ConsoleText.EMPTY_LIST_WAITING_BODY
        state.loadingAccessPoints -> ConsoleText.READING_ACCESS_POINTS
        state.scanInProgress -> ConsoleText.SCANNING_NOTE
        status?.attackActive == true -> ConsoleText.SCAN_HINT_ATTACK_ACTIVE
        state.startingAttack || state.stoppingAttack || state.restartRequestInFlight -> ConsoleText.SCAN_HINT_BUSY
        state.accessPointsLoaded && state.accessPoints.isNotEmpty() -> ConsoleText.accessPointCount(state.accessPoints.size)
        state.accessPointsLoaded -> ConsoleText.SCAN_HINT_REFRESH
        else -> ConsoleText.SCAN_HINT_IDLE
    }
}

private fun emptyListTitle(state: ConsoleUiState): String {
    return when {
        state.connectionPhase != ConnectionPhase.ONLINE -> ConsoleText.EMPTY_LIST_WAITING_TITLE
        state.loadingAccessPoints -> ConsoleText.EMPTY_LIST_LOADING_TITLE
        state.scanInProgress -> ConsoleText.EMPTY_LIST_SCANNING_TITLE
        state.accessPointsLoaded -> ConsoleText.EMPTY_LIST_NONE_TITLE
        else -> ConsoleText.EMPTY_LIST_TITLE
    }
}

private fun emptyListBody(state: ConsoleUiState): String {
    return when {
        state.connectionPhase != ConnectionPhase.ONLINE -> ConsoleText.EMPTY_LIST_WAITING_BODY
        state.loadingAccessPoints -> ConsoleText.EMPTY_LIST_LOADING_BODY
        state.scanInProgress -> ConsoleText.EMPTY_LIST_SCANNING_BODY
        state.accessPointsLoaded -> ConsoleText.EMPTY_LIST_NONE_BODY
        else -> ConsoleText.EMPTY_LIST_NOT_SCANNED
    }
}
