package xin.ctkqiang.cyber.console.ui.console

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.WindowInsets
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.ime
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.safeDrawing
import androidx.compose.foundation.layout.widthIn
import androidx.compose.foundation.layout.windowInsetsPadding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.unit.dp
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import xin.ctkqiang.cyber.console.core.constants.ConsoleText
import xin.ctkqiang.cyber.console.ui.components.ConsoleNoticeBar
import xin.ctkqiang.cyber.console.ui.components.LogConsole
import xin.ctkqiang.cyber.console.ui.components.ScanlinesOverlay
import xin.ctkqiang.cyber.console.ui.theme.ConsolePalette
import xin.ctkqiang.cyber.console.ui.theme.ConsoleTypography

@Composable
fun ConsoleScreen(viewModel: ConsoleViewModel) {
    val state by viewModel.screenState.collectAsStateWithLifecycle()
    val density = LocalDensity.current
    val isKeyboardVisible = WindowInsets.ime.getBottom(density) > 0

    Box(
        modifier = Modifier
            .fillMaxSize()
            .background(ConsolePalette.Background),
    ) {
        Column(
            modifier = Modifier
                .fillMaxSize()
                .windowInsetsPadding(WindowInsets.safeDrawing),
        ) {
            ConsoleTopBar(connectionPhase = state.connectionPhase)
            Box(
                modifier = Modifier
                    .fillMaxWidth()
                    .height(1.dp)
                    .background(ConsolePalette.Border),
            )
            BoxWithConstraints(
                modifier = Modifier
                    .fillMaxWidth()
                    .weight(1f),
            ) {
                val useWideLayout = maxWidth >= 960.dp || (maxWidth >= 700.dp && maxWidth > maxHeight)
                val horizontalPadding = if (maxWidth >= 600.dp) 24.dp else 16.dp
                val logPanelHeight = (maxHeight * 0.34f).coerceIn(210.dp, 340.dp)

                Column(modifier = Modifier.fillMaxSize()) {
                    val notice = state.notice
                    if (notice != null) {
                        Box(
                            modifier = Modifier.fillMaxWidth(),
                            contentAlignment = Alignment.Center,
                        ) {
                            ConsoleNoticeBar(
                                notice = notice,
                                modifier = Modifier
                                    .widthIn(max = 1280.dp)
                                    .fillMaxWidth()
                                    .padding(horizontal = horizontalPadding)
                                    .padding(top = 8.dp),
                            )
                        }
                    }
                    if (useWideLayout) {
                        Row(
                            modifier = Modifier
                                .widthIn(max = 1280.dp)
                                .fillMaxWidth()
                                .weight(1f)
                                .align(Alignment.CenterHorizontally)
                                .padding(horizontal = horizontalPadding, vertical = 14.dp),
                            horizontalArrangement = Arrangement.spacedBy(16.dp),
                        ) {
                            Column(
                                modifier = Modifier
                                    .weight(0.56f)
                                    .fillMaxHeight()
                                    .verticalScroll(rememberScrollState()),
                                verticalArrangement = Arrangement.spacedBy(14.dp),
                            ) {
                                ConsolePanels(
                                    state = state,
                                    viewModel = viewModel,
                                )
                                ConsoleFooter()
                            }
                            LogConsole(
                                logs = state.logs,
                                streamState = state.logStreamState,
                                followEnabled = state.logFollowEnabled,
                                unreadLineCount = state.unreadLogLineCount,
                                logsCleared = state.logsCleared,
                                onPauseFollow = viewModel::pauseLogFollow,
                                onResumeFollow = viewModel::resumeLogFollow,
                                onClearLogs = viewModel::clearLogs,
                                modifier = Modifier
                                    .weight(0.44f)
                                    .fillMaxHeight(),
                            )
                        }
                    } else {
                        Column(modifier = Modifier.fillMaxSize()) {
                            Column(
                                modifier = Modifier
                                    .weight(1f)
                                    .fillMaxWidth()
                                    .verticalScroll(rememberScrollState())
                                    .padding(horizontal = horizontalPadding, vertical = 12.dp),
                                verticalArrangement = Arrangement.spacedBy(14.dp),
                            ) {
                                ConsolePanels(
                                    state = state,
                                    viewModel = viewModel,
                                )
                                ConsoleFooter()
                            }
                            if (!isKeyboardVisible) {
                                LogConsole(
                                    logs = state.logs,
                                    streamState = state.logStreamState,
                                    followEnabled = state.logFollowEnabled,
                                    unreadLineCount = state.unreadLogLineCount,
                                    logsCleared = state.logsCleared,
                                    onPauseFollow = viewModel::pauseLogFollow,
                                    onResumeFollow = viewModel::resumeLogFollow,
                                    onClearLogs = viewModel::clearLogs,
                                    modifier = Modifier
                                        .fillMaxWidth()
                                        .height(logPanelHeight)
                                        .padding(horizontal = horizontalPadding)
                                        .padding(top = 2.dp, bottom = 8.dp),
                                )
                            }
                        }
                    }
                }
            }
        }
        ScanlinesOverlay(modifier = Modifier.matchParentSize())
    }

    RestartConfirmDialog(
        visible = state.restartDialogVisible,
        onConfirm = viewModel::confirmRestart,
        onDismiss = viewModel::dismissRestartDialog,
    )
}

@Composable
private fun ConsolePanels(
    state: ConsoleUiState,
    viewModel: ConsoleViewModel,
) {
    ConnectionPanel(
        state = state,
        onRetryConnection = viewModel::retryConnection,
        onOpenSystemSettings = viewModel::openSystemSettings,
        onRequestRestart = viewModel::requestRestart,
        modifier = Modifier.fillMaxWidth(),
    )
    AccessPointPanel(
        state = state,
        onScanClick = viewModel::scanAccessPoints,
        onSelectAccessPoint = viewModel::selectAccessPoint,
        modifier = Modifier.fillMaxWidth(),
    )
    AttackControlPanel(
        state = state,
        onClientAddressChange = viewModel::updateClientAddress,
        onDurationSelect = viewModel::selectDuration,
        onStartAttack = viewModel::startAttack,
        onStopAttack = viewModel::stopAttack,
        modifier = Modifier.fillMaxWidth(),
    )
}

@Composable
private fun ConsoleFooter() {
    Column(
        modifier = Modifier
            .fillMaxWidth()
            .padding(top = 2.dp, bottom = 4.dp),
        horizontalAlignment = Alignment.CenterHorizontally,
    ) {
        Text(
            text = "-- ${ConsoleText.FOOTER} --",
            style = ConsoleTypography.footer,
            color = ConsolePalette.Footer,
            textAlign = TextAlign.Center,
        )
    }
}
