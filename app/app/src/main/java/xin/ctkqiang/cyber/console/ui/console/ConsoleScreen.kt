package xin.ctkqiang.cyber.console.ui.console

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.WindowInsets
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.safeDrawing
import androidx.compose.foundation.layout.widthIn
import androidx.compose.foundation.layout.windowInsetsPadding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.unit.dp
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import xin.ctkqiang.cyber.console.ui.components.ConsoleNoticeBar
import xin.ctkqiang.cyber.console.ui.components.LogConsole
import xin.ctkqiang.cyber.console.ui.theme.ConsolePalette

@Composable
fun ConsoleScreen(
    viewModel: ConsoleViewModel,
    initialTabIndex: Int = ConsoleTab.OVERVIEW.ordinal,
) {
    val state by viewModel.screenState.collectAsStateWithLifecycle()
    var selectedTabIndex by rememberSaveable { mutableIntStateOf(initialTabIndex) }
    val selectedTab = ConsoleTab.entries[selectedTabIndex.coerceIn(0, ConsoleTab.entries.lastIndex)]
    val notice = state.notice

    Box(
        modifier = Modifier
            .fillMaxSize()
            .background(
                Brush.verticalGradient(
                    colors = listOf(ConsolePalette.BackgroundTop, ConsolePalette.Background),
                ),
            ),
    ) {
        Column(
            modifier = Modifier
                .fillMaxSize()
                .windowInsetsPadding(WindowInsets.safeDrawing),
        ) {
            ConsoleTopBar(connectionPhase = state.connectionPhase)
            if (notice != null) {
                Box(
                    modifier = Modifier.fillMaxWidth().padding(top = 10.dp),
                    contentAlignment = Alignment.Center,
                ) {
                    ConsoleNoticeBar(
                        notice = notice,
                        modifier = Modifier
                            .widthIn(max = 760.dp)
                            .fillMaxWidth()
                            .padding(horizontal = 16.dp),
                    )
                }
            }
            Box(
                modifier = Modifier.fillMaxWidth().weight(1f),
                contentAlignment = Alignment.TopCenter,
            ) {
                Box(modifier = Modifier.widthIn(max = 760.dp).fillMaxSize()) {
                    when (selectedTab) {
                        ConsoleTab.OVERVIEW -> OverviewTab(
                            state = state,
                            onRetryConnection = viewModel::retryConnection,
                            onOpenSystemSettings = viewModel::openSystemSettings,
                            onRequestRestart = viewModel::requestRestart,
                            onRequestBoot = viewModel::requestBoot,
                        )
                        ConsoleTab.WIFI -> WifiTab(
                            state = state,
                            viewModel = viewModel,
                        )
                        ConsoleTab.BLUETOOTH -> BluetoothTab(
                            state = state,
                            viewModel = viewModel,
                        )
                        ConsoleTab.LOGS -> LogsTab(
                            state = state,
                            viewModel = viewModel,
                        )
                    }
                }
            }
            ConsoleBottomBar(
                selectedTab = selectedTab,
                onSelectTab = { tab -> selectedTabIndex = tab.ordinal },
            )
        }
    }

    RestartConfirmDialog(
        visible = state.restartDialogVisible,
        onConfirm = viewModel::confirmRestart,
        onDismiss = viewModel::dismissRestartDialog,
    )
    BootConfirmDialog(
        visible = state.bootDialogVisible,
        onConfirm = viewModel::confirmBoot,
        onDismiss = viewModel::dismissBootDialog,
    )
}

@Composable
private fun WifiTab(
    state: ConsoleUiState,
    viewModel: ConsoleViewModel,
) {
    Column(
        modifier = Modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(horizontal = 16.dp)
            .padding(top = 14.dp, bottom = 24.dp),
        verticalArrangement = Arrangement.spacedBy(14.dp),
    ) {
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
}

@Composable
private fun BluetoothTab(
    state: ConsoleUiState,
    viewModel: ConsoleViewModel,
) {
    Column(
        modifier = Modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(horizontal = 16.dp)
            .padding(top = 14.dp, bottom = 24.dp),
    ) {
        BluetoothAttackPanel(
            state = state,
            onSelectDevice = viewModel::selectBluetoothDevice,
            onDurationSelect = viewModel::selectBluetoothDuration,
            onStartAttack = viewModel::startBluetoothAttack,
            onStopAttack = viewModel::stopBluetoothAttack,
            modifier = Modifier.fillMaxWidth(),
        )
    }
}

@Composable
private fun LogsTab(
    state: ConsoleUiState,
    viewModel: ConsoleViewModel,
) {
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
            .fillMaxSize()
            .padding(horizontal = 16.dp)
            .padding(top = 14.dp, bottom = 12.dp),
    )
}
