package xin.ctkqiang.cyber.console.ui.components

import androidx.compose.foundation.interaction.collectIsDraggedAsState
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.lazy.rememberLazyListState
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.derivedStateOf
import androidx.compose.runtime.getValue
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.unit.dp
import xin.ctkqiang.cyber.console.core.constants.ConsoleText
import xin.ctkqiang.cyber.console.core.constants.DeviceContract
import xin.ctkqiang.cyber.console.core.format.ConsoleNumbers
import xin.ctkqiang.cyber.console.core.format.LogLineClassifier
import xin.ctkqiang.cyber.console.core.format.LogSeverity
import xin.ctkqiang.cyber.console.data.model.LogLine
import xin.ctkqiang.cyber.console.data.model.LogStreamState
import xin.ctkqiang.cyber.console.ui.theme.ConsolePalette
import xin.ctkqiang.cyber.console.ui.theme.ConsoleTone
import xin.ctkqiang.cyber.console.ui.theme.ConsoleTypography

@Composable
fun LogConsole(
    logs: List<LogLine>,
    streamState: LogStreamState,
    followEnabled: Boolean,
    unreadLineCount: Int,
    logsCleared: Boolean,
    onPauseFollow: () -> Unit,
    onResumeFollow: () -> Unit,
    onClearLogs: () -> Unit,
    modifier: Modifier = Modifier,
) {
    val listState = rememberLazyListState()
    val isDragged by listState.interactionSource.collectIsDraggedAsState()
    val atBottom by remember {
        derivedStateOf {
            val layoutInfo = listState.layoutInfo
            val lastVisible = layoutInfo.visibleItemsInfo.lastOrNull()
            lastVisible != null &&
                layoutInfo.totalItemsCount > 0 &&
                lastVisible.index == layoutInfo.totalItemsCount - 1 &&
                lastVisible.offset + lastVisible.size <= layoutInfo.viewportEndOffset + 2
        }
    }
    val lastSequence = logs.lastOrNull()?.sequence ?: 0L

    LaunchedEffect(isDragged, atBottom, followEnabled) {
        if (isDragged && !atBottom && followEnabled) {
            onPauseFollow()
        }
    }
    LaunchedEffect(lastSequence, followEnabled, isDragged) {
        if (followEnabled && !isDragged && logs.isNotEmpty()) {
            listState.scrollToItem(logs.lastIndex)
        }
    }

    TerminalPanelFrame(modifier = modifier) {
        Column(modifier = Modifier.fillMaxSize()) {
            ConsolePanelHeader(
                index = ConsoleText.PANEL_INDEX_LOG,
                title = ConsoleText.PANEL_TITLE_LOG,
                trailing = {
                    TerminalButton(
                        text = if (followEnabled) ConsoleText.LOG_FOLLOW else ConsoleText.LOG_RESUME,
                        onClick = if (followEnabled) onPauseFollow else onResumeFollow,
                        enabled = logs.isNotEmpty() || !followEnabled,
                        tone = if (followEnabled) TerminalButtonTone.SECONDARY else TerminalButtonTone.PRIMARY,
                        compact = true,
                    )
                    Spacer(Modifier.width(6.dp))
                    TerminalButton(
                        text = ConsoleText.LOG_CLEAR,
                        onClick = onClearLogs,
                        enabled = logs.isNotEmpty(),
                        tone = TerminalButtonTone.SECONDARY,
                        compact = true,
                    )
                },
            )
            Row(
                modifier = Modifier
                    .fillMaxWidth()
                    .padding(horizontal = 14.dp, vertical = 8.dp),
                verticalAlignment = Alignment.CenterVertically,
            ) {
                ConsoleBadge(
                    text = "${ConsoleText.LOG_STREAM_LABEL} ${logStreamStateLabel(streamState)}",
                    tone = logStreamStateTone(streamState),
                )
                Spacer(Modifier.width(10.dp))
                Text(
                    text = ConsoleText.logLineCapacity(logs.size, DeviceContract.LOG_MAX_LINE_COUNT),
                    style = ConsoleTypography.helper,
                    color = ConsolePalette.TextMuted,
                    modifier = Modifier.weight(1f),
                )
                if (!followEnabled) {
                    Text(
                        text = if (unreadLineCount > 0) {
                            "${ConsoleText.LOG_PAUSED_BADGE} · ${ConsoleText.logUnread(unreadLineCount)}"
                        } else {
                            ConsoleText.LOG_PAUSED_BADGE
                        },
                        style = ConsoleTypography.helper,
                        color = ConsolePalette.Warning,
                        maxLines = 1,
                    )
                }
            }
            Box(
                modifier = Modifier
                    .fillMaxWidth()
                    .weight(1f),
            ) {
                if (logs.isEmpty()) {
                    LogEmptyState(
                        message = logEmptyMessage(streamState, logsCleared),
                    )
                } else {
                    LazyColumn(
                        state = listState,
                        modifier = Modifier.fillMaxSize(),
                        contentPadding = PaddingValues(horizontal = 10.dp, vertical = 4.dp),
                    ) {
                        items(
                            items = logs,
                            key = { line -> line.sequence },
                        ) { line ->
                            LogLineRow(line = line)
                        }
                    }
                }
            }
        }
    }
}

@Composable
private fun LogLineRow(line: LogLine) {
    val severity = remember(line.text) { LogLineClassifier.classify(line.text) }
    val textColor = when (severity) {
        LogSeverity.ERROR -> ConsolePalette.Danger
        LogSeverity.WARNING -> ConsolePalette.Warning
        LogSeverity.DEBUG -> ConsolePalette.TextMuted
        LogSeverity.NORMAL, LogSeverity.INFO -> ConsolePalette.TextPrimary
    }
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .padding(vertical = 1.dp),
        verticalAlignment = Alignment.Top,
    ) {
        Text(
            text = ConsoleNumbers.formatLineNumber(line.sequence),
            style = ConsoleTypography.logGutter,
            color = ConsolePalette.TextMuted,
            modifier = Modifier
                .width(34.dp)
                .padding(top = 1.dp),
        )
        Spacer(Modifier.width(8.dp))
        Text(
            text = line.text,
            style = ConsoleTypography.logLine,
            color = textColor,
        )
    }
}

@Composable
private fun LogEmptyState(message: String) {
    Box(
        modifier = Modifier
            .fillMaxSize()
            .padding(horizontal = 20.dp, vertical = 16.dp),
        contentAlignment = Alignment.Center,
    ) {
        Column(horizontalAlignment = Alignment.CenterHorizontally) {
            Text(
                text = "> _",
                style = ConsoleTypography.body,
                color = ConsolePalette.AccentDim,
            )
            Spacer(Modifier.height(6.dp))
            Text(
                text = message,
                style = ConsoleTypography.bodySmall,
                color = ConsolePalette.TextSecondary,
                textAlign = TextAlign.Center,
            )
        }
    }
}

private fun logStreamStateLabel(streamState: LogStreamState): String {
    return when (streamState) {
        LogStreamState.DISCONNECTED -> ConsoleText.LOG_STATE_DISCONNECTED
        LogStreamState.CONNECTING -> ConsoleText.LOG_STATE_CONNECTING
        LogStreamState.CONNECTED -> ConsoleText.LOG_STATE_CONNECTED
        LogStreamState.RECONNECTING -> ConsoleText.LOG_STATE_RECONNECTING
    }
}

private fun logStreamStateTone(streamState: LogStreamState): ConsoleTone {
    return when (streamState) {
        LogStreamState.CONNECTED -> ConsoleTone.ACCENT
        LogStreamState.CONNECTING, LogStreamState.RECONNECTING -> ConsoleTone.WARNING
        LogStreamState.DISCONNECTED -> ConsoleTone.NEUTRAL
    }
}

private fun logEmptyMessage(streamState: LogStreamState, logsCleared: Boolean): String {
    if (logsCleared && streamState == LogStreamState.CONNECTED) {
        return ConsoleText.LOG_EMPTY_CLEARED
    }
    return when (streamState) {
        LogStreamState.DISCONNECTED -> ConsoleText.LOG_EMPTY_DISCONNECTED
        LogStreamState.CONNECTING -> ConsoleText.LOG_EMPTY_CONNECTING
        LogStreamState.CONNECTED -> ConsoleText.LOG_EMPTY_CONNECTED
        LogStreamState.RECONNECTING -> ConsoleText.LOG_EMPTY_RECONNECTING
    }
}
