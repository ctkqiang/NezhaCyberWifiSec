package xin.ctkqiang.cyber.console.ui.console

import android.app.Application
import android.os.Build
import android.os.SystemClock
import android.util.Log
import androidx.lifecycle.AndroidViewModel
import androidx.lifecycle.viewModelScope
import xin.ctkqiang.cyber.console.core.constants.ConsoleText
import xin.ctkqiang.cyber.console.core.constants.DeviceContract
import xin.ctkqiang.cyber.console.core.constants.DiagnosticTags
import xin.ctkqiang.cyber.console.core.diagnostics.DiagnosticRecorder
import xin.ctkqiang.cyber.console.core.format.DeviceMessageNormalizer
import xin.ctkqiang.cyber.console.core.format.HardwareAddressValidator
import xin.ctkqiang.cyber.console.data.model.AccessPoint
import xin.ctkqiang.cyber.console.data.model.BluetoothDevice
import xin.ctkqiang.cyber.console.data.model.DeviceStatus
import xin.ctkqiang.cyber.console.data.model.LogLine
import xin.ctkqiang.cyber.console.data.network.WirelessLinkManager
import xin.ctkqiang.cyber.console.data.network.WirelessLinkPhase
import xin.ctkqiang.cyber.console.data.repository.DeviceRepository
import xin.ctkqiang.cyber.console.ui.theme.ConsoleTone
import kotlinx.coroutines.CancellationException
import kotlinx.coroutines.Job
import kotlinx.coroutines.channels.Channel
import kotlinx.coroutines.delay
import kotlinx.coroutines.flow.Flow
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.collect
import kotlinx.coroutines.flow.receiveAsFlow
import kotlinx.coroutines.flow.update
import kotlinx.coroutines.isActive
import kotlinx.coroutines.launch
import kotlinx.coroutines.sync.Mutex
import kotlinx.coroutines.sync.withLock

class ConsoleViewModel(application: Application) : AndroidViewModel(application) {
    private val repository = DeviceRepository()
    private val wirelessLinkManager = WirelessLinkManager(application)
    private val _screenState = MutableStateFlow(ConsoleUiState())
    val screenState: StateFlow<ConsoleUiState> = _screenState.asStateFlow()
    private val _events = Channel<ConsoleEvent>(Channel.BUFFERED)
    val events: Flow<ConsoleEvent> = _events.receiveAsFlow()
    private val statusRequestMutex = Mutex()
    private var pollingJob: Job? = null
    private var recoveryJob: Job? = null
    private var connectionAttemptJob: Job? = null
    private var connectionRequestTimeoutJob: Job? = null
    private var commandJob: Job? = null
    private var accessPointLoadJob: Job? = null
    private var bluetoothPollingJob: Job? = null
    private var bluetoothCommandJob: Job? = null
    private var consecutiveStatusFailures: Int = 0
    private var automaticRecoveryAttempts: Int = 0
    private var hasEverBeenOnline: Boolean = false
    private var isRestartInProgress: Boolean = false
    private var permissionRequestInFlight: Boolean = false
    private var lastHandledWirelessSequence: Long = 0L
    private var scanRequestInFlight: Boolean = false
    private var scanObservedScanning: Boolean = false
    private var scanStartedAtMillis: Long = 0L
    private var logSequence: Long = 0L

    init {
        DiagnosticRecorder.initialize(application)
        observeLogStreams()
        observeWirelessSignals()
        beginInitialConnection()
    }

    fun updateClientAddress(rawValue: String) {
        if (_screenState.value.isAttackInputLocked()) {
            return
        }
        val sanitizedValue = HardwareAddressValidator.sanitizeInput(rawValue)
        val validationError = if (
            sanitizedValue.isNotEmpty() &&
            !HardwareAddressValidator.isValidAddress(sanitizedValue)
        ) {
            ConsoleText.INVALID_CLIENT_ADDRESS
        } else {
            null
        }
        _screenState.update { state ->
            state.copy(
                clientAddressInput = sanitizedValue,
                clientAddressError = validationError,
            )
        }
    }

    fun selectDuration(seconds: Int) {
        if (seconds !in DeviceContract.DURATION_OPTIONS_SECONDS) {
            return
        }
        if (_screenState.value.isAttackInputLocked()) {
            return
        }
        _screenState.update { state -> state.copy(durationSeconds = seconds) }
    }

    fun selectAccessPoint(accessPoint: AccessPoint) {
        val state = _screenState.value
        if (!state.canSelectAccessPoint()) {
            return
        }
        val currentAccessPoint = state.accessPoints.firstOrNull { candidate ->
            candidate.index == accessPoint.index &&
                candidate.accessPointAddress == accessPoint.accessPointAddress
        } ?: return
        _screenState.update { currentState ->
            currentState.copy(selectedAccessPoint = currentAccessPoint)
        }
    }

    fun scanAccessPoints() {
        val state = _screenState.value
        if (!state.canScanAccessPoints()) {
            return
        }
        commandJob?.cancel()
        scanRequestInFlight = true
        scanObservedScanning = false
        scanStartedAtMillis = SystemClock.elapsedRealtime()
        _screenState.update { it.copy(scanInProgress = true) }
        setNoticeText(ConsoleText.SCAN_REQUEST_SENT, ConsoleTone.NEUTRAL)
        commandJob = viewModelScope.launch {
            try {
                val action = repository.requestScan()
                scanRequestInFlight = false
                if (_screenState.value.connectionPhase != ConnectionPhase.ONLINE) {
                    return@launch
                }
                if (action.succeeded) {
                    if (!scanObservedScanning) {
                        scanStartedAtMillis = SystemClock.elapsedRealtime()
                    }
                    setNoticeText(
                        normalizedMessageOrFallback(action.message, ConsoleText.SCAN_REQUEST_ACCEPTED),
                        ConsoleTone.NEUTRAL,
                    )
                    synchronizeAfterCommand()
                } else {
                    _screenState.update { it.copy(scanInProgress = false) }
                    setNoticeText(
                        normalizedMessageOrFallback(action.message, ConsoleText.SCAN_REJECTED),
                        ConsoleTone.DANGER,
                    )
                    synchronizeAfterCommand()
                }
            } catch (exception: CancellationException) {
                throw exception
            } catch (exception: Exception) {
                scanRequestInFlight = false
                if (_screenState.value.connectionPhase == ConnectionPhase.ONLINE) {
                    _screenState.update { it.copy(scanInProgress = false) }
                }
                setNoticeText(ConsoleText.SCAN_REQUEST_FAILED, ConsoleTone.DANGER)
                synchronizeAfterCommand()
            }
        }
    }

    fun startAttack() {
        val state = _screenState.value
        if (!state.canStartAttack()) {
            return
        }
        val accessPoint = state.selectedAccessPoint ?: return
        val deviceStatus = state.deviceStatus ?: return
        val clientAddress = state.clientAddressInput.trim()
        if (clientAddress.isNotEmpty() && !HardwareAddressValidator.isValidAddress(clientAddress)) {
            _screenState.update { it.copy(clientAddressError = ConsoleText.INVALID_CLIENT_ADDRESS) }
            return
        }
        if (!deviceStatus.rawDeauthEnabled || !deviceStatus.activeTransmissionEnabled) {
            setNoticeText(ConsoleText.HINT_CAPABILITY_BLOCKED, ConsoleTone.DANGER)
            return
        }
        commandJob?.cancel()
        _screenState.update { it.copy(startingAttack = true) }
        setNoticeText(ConsoleText.START_REQUEST_SENT, ConsoleTone.NEUTRAL)
        commandJob = viewModelScope.launch {
            try {
                val action = repository.startAttack(
                    accessPointIndex = accessPoint.index,
                    clientHardwareAddress = clientAddress,
                    durationSeconds = state.durationSeconds,
                )
                if (_screenState.value.connectionPhase != ConnectionPhase.ONLINE) {
                    _screenState.update { it.copy(startingAttack = false) }
                    return@launch
                }
                if (action.succeeded) {
                    setNoticeText(
                        normalizedMessageOrFallback(action.message, ConsoleText.START_ACCEPTED),
                        ConsoleTone.ACCENT,
                    )
                    synchronizeAfterCommand()
                    _screenState.update { it.copy(startingAttack = false) }
                } else {
                    _screenState.update { it.copy(startingAttack = false) }
                    setNoticeText(
                        normalizedMessageOrFallback(action.message, ConsoleText.START_REJECTED),
                        ConsoleTone.DANGER,
                    )
                    synchronizeAfterCommand()
                }
            } catch (exception: CancellationException) {
                throw exception
            } catch (exception: Exception) {
                _screenState.update { it.copy(startingAttack = false) }
                if (_screenState.value.connectionPhase == ConnectionPhase.ONLINE) {
                    setNoticeText(ConsoleText.START_REQUEST_UNREACHABLE, ConsoleTone.DANGER)
                    synchronizeAfterCommand()
                }
            }
        }
    }

    fun stopAttack() {
        val state = _screenState.value
        if (!state.canStopAttack()) {
            return
        }
        commandJob?.cancel()
        _screenState.update { it.copy(stoppingAttack = true) }
        setNoticeText(ConsoleText.STOP_REQUEST_SENT, ConsoleTone.NEUTRAL)
        commandJob = viewModelScope.launch {
            try {
                val action = repository.stopAttack()
                if (_screenState.value.connectionPhase != ConnectionPhase.ONLINE) {
                    _screenState.update { it.copy(stoppingAttack = false) }
                    return@launch
                }
                if (action.succeeded) {
                    setNoticeText(
                        normalizedMessageOrFallback(action.message, ConsoleText.STOP_ACCEPTED),
                        ConsoleTone.NEUTRAL,
                    )
                    synchronizeAfterCommand()
                    _screenState.update { it.copy(stoppingAttack = false) }
                } else {
                    _screenState.update { it.copy(stoppingAttack = false) }
                    setNoticeText(
                        normalizedMessageOrFallback(action.message, ConsoleText.STOP_REJECTED),
                        ConsoleTone.DANGER,
                    )
                    synchronizeAfterCommand()
                }
            } catch (exception: CancellationException) {
                throw exception
            } catch (exception: Exception) {
                _screenState.update { it.copy(stoppingAttack = false) }
                if (_screenState.value.connectionPhase == ConnectionPhase.ONLINE) {
                    setNoticeText(ConsoleText.STOP_REQUEST_UNREACHABLE, ConsoleTone.DANGER)
                    synchronizeAfterCommand()
                }
            }
        }
    }

    fun selectBluetoothDevice(device: BluetoothDevice) {
        val state = _screenState.value
        if (!state.canSelectBluetoothDevice()) {
            return
        }
        val currentDevice = state.bluetoothDevices.firstOrNull { candidate ->
            candidate.address == device.address && candidate.addressType == device.addressType
        } ?: return
        _screenState.update { currentState ->
            currentState.copy(selectedBluetoothDevice = currentDevice)
        }
    }

    fun selectBluetoothDuration(seconds: Int) {
        if (seconds !in DeviceContract.DURATION_OPTIONS_SECONDS) {
            return
        }
        if (_screenState.value.isBluetoothInputLocked()) {
            return
        }
        _screenState.update { state -> state.copy(bluetoothDurationSeconds = seconds) }
    }

    fun startBluetoothAttack() {
        val state = _screenState.value
        if (!state.canStartBluetoothAttack()) {
            return
        }
        val target = state.selectedBluetoothDevice ?: return
        bluetoothCommandJob?.cancel()
        _screenState.update { it.copy(bluetoothStarting = true, bluetoothError = null) }
        setNoticeText(ConsoleText.BLUETOOTH_START_REQUEST_SENT, ConsoleTone.NEUTRAL)
        bluetoothCommandJob = viewModelScope.launch {
            try {
                val action = repository.startBluetoothAttack(
                    targetAddress = target.address,
                    targetAddressType = target.addressType,
                    durationSeconds = state.bluetoothDurationSeconds,
                )
                if (_screenState.value.connectionPhase != ConnectionPhase.ONLINE) {
                    _screenState.update { it.copy(bluetoothStarting = false) }
                    return@launch
                }
                _screenState.update { it.copy(bluetoothStarting = false) }
                if (action.succeeded) {
                    setNoticeText(
                        normalizedMessageOrFallback(
                            action.message,
                            ConsoleText.BLUETOOTH_START_ACCEPTED,
                        ),
                        ConsoleTone.ACCENT,
                    )
                } else {
                    setNoticeText(
                        normalizedMessageOrFallback(
                            action.message,
                            ConsoleText.BLUETOOTH_START_REJECTED,
                        ),
                        ConsoleTone.DANGER,
                    )
                }
                refreshBluetoothSnapshotOnce()
            } catch (exception: CancellationException) {
                throw exception
            } catch (exception: Exception) {
                _screenState.update { it.copy(bluetoothStarting = false) }
                if (_screenState.value.connectionPhase == ConnectionPhase.ONLINE) {
                    setNoticeText(ConsoleText.BLUETOOTH_START_UNREACHABLE, ConsoleTone.DANGER)
                    refreshBluetoothSnapshotOnce()
                }
            }
        }
    }

    fun stopBluetoothAttack() {
        val state = _screenState.value
        if (!state.canStopBluetoothAttack()) {
            return
        }
        bluetoothCommandJob?.cancel()
        _screenState.update { it.copy(bluetoothStopping = true) }
        setNoticeText(ConsoleText.BLUETOOTH_STOP_REQUEST_SENT, ConsoleTone.NEUTRAL)
        bluetoothCommandJob = viewModelScope.launch {
            try {
                val action = repository.stopBluetoothAttack()
                if (_screenState.value.connectionPhase != ConnectionPhase.ONLINE) {
                    _screenState.update { it.copy(bluetoothStopping = false) }
                    return@launch
                }
                _screenState.update { it.copy(bluetoothStopping = false) }
                if (action.succeeded) {
                    setNoticeText(
                        normalizedMessageOrFallback(
                            action.message,
                            ConsoleText.BLUETOOTH_STOP_ACCEPTED,
                        ),
                        ConsoleTone.NEUTRAL,
                    )
                } else {
                    setNoticeText(
                        normalizedMessageOrFallback(
                            action.message,
                            ConsoleText.BLUETOOTH_STOP_REJECTED,
                        ),
                        ConsoleTone.DANGER,
                    )
                }
                refreshBluetoothSnapshotOnce()
            } catch (exception: CancellationException) {
                throw exception
            } catch (exception: Exception) {
                _screenState.update { it.copy(bluetoothStopping = false) }
                if (_screenState.value.connectionPhase == ConnectionPhase.ONLINE) {
                    setNoticeText(ConsoleText.BLUETOOTH_STOP_UNREACHABLE, ConsoleTone.DANGER)
                }
            }
        }
    }

    fun requestRestart() {
        val state = _screenState.value
        if (state.restartDialogVisible || !state.canRequestRestart()) {
            return
        }
        _screenState.update { it.copy(restartDialogVisible = true) }
    }

    fun dismissRestartDialog() {
        _screenState.update { it.copy(restartDialogVisible = false) }
    }

    fun confirmRestart() {
        val state = _screenState.value
        if (!state.restartDialogVisible) {
            return
        }
        if (!state.canRequestRestart()) {
            _screenState.update { it.copy(restartDialogVisible = false) }
            return
        }
        _screenState.update {
            it.copy(
                restartDialogVisible = false,
                bootDialogVisible = false,
                bootRequestInFlight = false,
                restartRequestInFlight = true,
            )
        }
        setNoticeText(ConsoleText.RESTART_REQUEST_IN_FLIGHT, ConsoleTone.NEUTRAL)
        commandJob?.cancel()
        commandJob = viewModelScope.launch {
            try {
                val action = repository.restartDevice()
                if (_screenState.value.connectionPhase != ConnectionPhase.ONLINE) {
                    _screenState.update { it.copy(restartRequestInFlight = false) }
                    return@launch
                }
                if (!action.succeeded) {
                    _screenState.update { it.copy(restartRequestInFlight = false) }
                    setNoticeText(
                        normalizedMessageOrFallback(action.message, ConsoleText.RESTART_REJECTED),
                        ConsoleTone.DANGER,
                    )
                    return@launch
                }
                beginRestartRecovery()
            } catch (exception: CancellationException) {
                throw exception
            } catch (exception: Exception) {
                _screenState.update { it.copy(restartRequestInFlight = false) }
                if (_screenState.value.connectionPhase == ConnectionPhase.ONLINE) {
                    setNoticeText(ConsoleText.RESTART_REQUEST_FAILED, ConsoleTone.DANGER)
                    synchronizeAfterCommand()
                }
            }
        }
    }

    fun requestBoot() {
        val state = _screenState.value
        if (state.bootDialogVisible || !state.canRequestBoot()) {
            return
        }
        _screenState.update { it.copy(bootDialogVisible = true) }
    }

    fun dismissBootDialog() {
        _screenState.update { it.copy(bootDialogVisible = false) }
    }

    fun confirmBoot() {
        val state = _screenState.value
        if (!state.bootDialogVisible) {
            return
        }
        if (!state.canRequestBoot()) {
            _screenState.update { it.copy(bootDialogVisible = false) }
            return
        }
        _screenState.update {
            it.copy(
                bootDialogVisible = false,
                bootRequestInFlight = true,
            )
        }
        setNoticeText(ConsoleText.BOOT_REQUEST_IN_FLIGHT, ConsoleTone.WARNING)
        commandJob?.cancel()
        commandJob = viewModelScope.launch {
            try {
                val action = repository.bootDevice()
                if (_screenState.value.connectionPhase != ConnectionPhase.ONLINE) {
                    _screenState.update { it.copy(bootRequestInFlight = false) }
                    return@launch
                }
                if (!action.succeeded) {
                    _screenState.update { it.copy(bootRequestInFlight = false) }
                    setNoticeText(
                        normalizedMessageOrFallback(action.message, ConsoleText.BOOT_REJECTED),
                        ConsoleTone.DANGER,
                    )
                    return@launch
                }
                commandJob = null
                moveToUnavailable(
                    note = ConsoleText.BOOTLOADER_NOTE,
                    phase = ConnectionPhase.BOOTLOADER,
                    notice = ConsoleNotice(ConsoleText.BOOT_COMMAND_ACCEPTED_NOTICE, ConsoleTone.WARNING),
                )
            } catch (exception: CancellationException) {
                throw exception
            } catch (exception: Exception) {
                _screenState.update { it.copy(bootRequestInFlight = false) }
                if (_screenState.value.connectionPhase == ConnectionPhase.ONLINE) {
                    setNoticeText(ConsoleText.BOOT_REQUEST_FAILED, ConsoleTone.DANGER)
                    synchronizeAfterCommand()
                }
            }
        }
    }

    fun retryConnection() {
        val state = _screenState.value
        if (permissionRequestInFlight) {
            return
        }
        if (
            state.connectionPhase == ConnectionPhase.ONLINE ||
            state.connectionPhase == ConnectionPhase.PROBING ||
            state.connectionPhase == ConnectionPhase.AWAITING_PERMISSION
        ) {
            return
        }
        if (
            state.connectionPhase == ConnectionPhase.PERMISSION_DENIED &&
            !wirelessLinkManager.hasRequiredPermissions()
        ) {
            automaticRecoveryAttempts = 0
            requestWifiNetworkOrPermission()
            return
        }
        val keepRestarting = state.connectionPhase == ConnectionPhase.RESTARTING && isRestartInProgress
        if (!keepRestarting) {
            isRestartInProgress = false
        }
        if (state.connectionPhase == ConnectionPhase.BOOTLOADER) {
            automaticRecoveryAttempts = 0
        }
        val nextPhase = when {
            keepRestarting -> ConnectionPhase.RESTARTING
            hasEverBeenOnline -> ConnectionPhase.RECOVERING
            else -> ConnectionPhase.PROBING
        }
        val nextNote = when {
            keepRestarting -> ConsoleText.RESTARTING_NOTE
            hasEverBeenOnline -> ConsoleText.RETRYING_RECOVERY
            else -> ConsoleText.RETRYING_CONNECTION
        }
        beginConnectionAttempt(nextPhase, nextNote)
    }

    fun onHostResumed() {
        val state = _screenState.value
        if (
            state.connectionPhase == ConnectionPhase.BOOTLOADER &&
            !permissionRequestInFlight
        ) {
            retryConnection()
            return
        }
        if (
            state.connectionPhase == ConnectionPhase.PERMISSION_DENIED &&
            !permissionRequestInFlight &&
            wirelessLinkManager.hasRequiredPermissions()
        ) {
            retryConnection()
        }
    }

    fun onPermissionResult(granted: Boolean) {
        permissionRequestInFlight = false
        val state = _screenState.value
        if (state.connectionPhase != ConnectionPhase.AWAITING_PERMISSION) {
            return
        }
        if (granted) {
            if (!wirelessLinkManager.hasRequiredPermissions()) {
                requestWifiNetworkOrPermission()
                return
            }
            connectionAttemptJob?.cancel()
            connectionAttemptJob = viewModelScope.launch {
                requestWifiNetworkOrPermission()
            }
            return
        }
        stopPolling()
        connectionRequestTimeoutJob?.cancel()
        connectionRequestTimeoutJob = null
        connectionAttemptJob?.cancel()
        connectionAttemptJob = null
        recoveryJob?.cancel()
        recoveryJob = null
        commandJob?.cancel()
        commandJob = null
        accessPointLoadJob?.cancel()
        accessPointLoadJob = null
        wirelessLinkManager.releaseCurrentConnection()
        resetScanTracking()
        isRestartInProgress = false
        automaticRecoveryAttempts = 0
        _screenState.update { currentState ->
            currentState.copy(
                connectionPhase = ConnectionPhase.PERMISSION_DENIED,
                connectionNote = ConsoleText.permissionDenied(permissionDisplayName()),
                deviceStatus = null,
                scanInProgress = false,
                loadingAccessPoints = false,
                startingAttack = false,
                stoppingAttack = false,
                bluetoothStarting = false,
                bluetoothStopping = false,
                bluetoothError = null,
                restartRequestInFlight = false,
                restartDialogVisible = false,
                bootDialogVisible = false,
                bootRequestInFlight = false,
                notice = null,
            )
        }
        repository.stopLogStream()
    }

    fun openSystemSettings() {
        _events.trySend(ConsoleEvent.OpenApplicationSettings)
    }

    fun pauseLogFollow() {
        _screenState.update { state ->
            if (!state.logFollowEnabled) {
                state
            } else {
                state.copy(
                    logFollowEnabled = false,
                    unreadLogLineCount = 0,
                )
            }
        }
    }

    fun resumeLogFollow() {
        _screenState.update { state ->
            state.copy(
                logFollowEnabled = true,
                unreadLogLineCount = 0,
            )
        }
    }

    fun clearLogs() {
        _screenState.update { state ->
            state.copy(
                logs = emptyList(),
                unreadLogLineCount = 0,
                logFollowEnabled = true,
                logsCleared = true,
            )
        }
    }

    override fun onCleared() {
        pollingJob?.cancel()
        recoveryJob?.cancel()
        connectionAttemptJob?.cancel()
        connectionRequestTimeoutJob?.cancel()
        commandJob?.cancel()
        accessPointLoadJob?.cancel()
        wirelessLinkManager.releaseCurrentConnection()
        repository.close()
        super.onCleared()
    }

    private fun observeLogStreams() {
        viewModelScope.launch {
            repository.logConnectionState.collect { streamState ->
                _screenState.update { it.copy(logStreamState = streamState) }
            }
        }
        viewModelScope.launch {
            repository.receivedLogLines.collect { lines ->
                appendLogLines(lines)
            }
        }
    }

    private fun observeWirelessSignals() {
        viewModelScope.launch {
            wirelessLinkManager.signal.collect { signal ->
                if (signal.sequence <= lastHandledWirelessSequence) {
                    return@collect
                }
                lastHandledWirelessSequence = signal.sequence
                when (signal.phase) {
                    WirelessLinkPhase.AVAILABLE -> handleWirelessAvailable()
                    WirelessLinkPhase.LOST -> handleWirelessLost()
                    WirelessLinkPhase.UNAVAILABLE, WirelessLinkPhase.FAILED -> handleWirelessUnavailable()
                    WirelessLinkPhase.IDLE, WirelessLinkPhase.REQUESTING -> Unit
                }
            }
        }
    }

    private fun beginInitialConnection() {
        beginConnectionAttempt(
            phase = ConnectionPhase.PROBING,
            note = ConsoleText.PROBING_CONNECTION,
        )
    }

    private fun beginConnectionAttempt(phase: ConnectionPhase, note: String) {
        automaticRecoveryAttempts = 0
        permissionRequestInFlight = false
        stopPolling()
        connectionRequestTimeoutJob?.cancel()
        connectionRequestTimeoutJob = null
        recoveryJob?.cancel()
        recoveryJob = null
        connectionAttemptJob?.cancel()
        connectionAttemptJob = null
        commandJob?.cancel()
        commandJob = null
        bluetoothCommandJob?.cancel()
        bluetoothCommandJob = null
        accessPointLoadJob?.cancel()
        accessPointLoadJob = null
        wirelessLinkManager.releaseCurrentConnection()
        resetScanTracking()
        _screenState.update { state ->
            state.copy(
                connectionPhase = phase,
                connectionNote = note,
                deviceStatus = null,
                scanInProgress = false,
                loadingAccessPoints = false,
                startingAttack = false,
                stoppingAttack = false,
                bluetoothDevices = emptyList(),
                selectedBluetoothDevice = null,
                bluetoothAttack = null,
                bluetoothLoaded = false,
                bluetoothError = null,
                bluetoothStarting = false,
                bluetoothStopping = false,
                restartRequestInFlight = false,
                restartDialogVisible = false,
                bootDialogVisible = false,
                bootRequestInFlight = false,
                notice = null,
            )
        }
        connectionAttemptJob = viewModelScope.launch {
            if (refreshStatusOnce(DeviceContract.PROBE_TIMEOUT_MILLISECONDS)) {
                becomeOnline(reused = true, recovered = hasEverBeenOnline)
                return@launch
            }
            requestWifiNetworkOrPermission()
        }
    }

    private fun requestWifiNetworkOrPermission() {
        val missingPermissions = wirelessLinkManager.missingPermissionNames()
        if (missingPermissions.isNotEmpty()) {
            permissionRequestInFlight = true
            _screenState.update { state ->
                state.copy(
                    connectionPhase = ConnectionPhase.AWAITING_PERMISSION,
                    connectionNote = ConsoleText.permissionRequired(permissionDisplayName()),
                )
            }
            connectionRequestTimeoutJob?.cancel()
            connectionRequestTimeoutJob = null
            _events.trySend(ConsoleEvent.RequestWifiPermission(missingPermissions))
            return
        }
        val restarting = isRestartInProgress
        _screenState.update { state ->
            state.copy(
                connectionPhase = if (restarting) ConnectionPhase.RESTARTING else ConnectionPhase.CONNECTING,
                connectionNote = if (restarting) {
                    ConsoleText.RESTART_WAITING_FOR_NETWORK
                } else {
                    ConsoleText.WAITING_FOR_NETWORK
                },
            )
        }
        if (wirelessLinkManager.bindExistingDeviceNetwork()) {
            scheduleConnectionRequestTimeout()
            return
        }
        wirelessLinkManager.requestDeviceNetwork()
        scheduleConnectionRequestTimeout()
    }

    private fun handleWirelessAvailable() {
        val state = _screenState.value
        if (
            state.connectionPhase != ConnectionPhase.CONNECTING &&
            state.connectionPhase != ConnectionPhase.RESTARTING
        ) {
            return
        }
        connectionRequestTimeoutJob?.cancel()
        connectionRequestTimeoutJob = null
        val restarting = isRestartInProgress || state.connectionPhase == ConnectionPhase.RESTARTING
        _screenState.update { currentState ->
            currentState.copy(
                connectionPhase = if (restarting) ConnectionPhase.RESTARTING else ConnectionPhase.CONNECTING,
                connectionNote = if (restarting) {
                    ConsoleText.VERIFYING_RESTARTED_CONNECTION
                } else {
                    ConsoleText.VERIFYING_CONNECTION
                },
            )
        }
        connectionAttemptJob?.cancel()
        connectionAttemptJob = viewModelScope.launch {
            if (verifyDeviceConnection()) {
                becomeOnline(reused = false, recovered = hasEverBeenOnline)
            } else {
                moveToUnavailable(ConsoleText.DEVICE_NOT_RESPONDING_NOTE)
            }
        }
    }

    private fun handleWirelessLost() {
        val phase = _screenState.value.connectionPhase
        if (
            phase == ConnectionPhase.PROBING ||
            phase == ConnectionPhase.AWAITING_PERMISSION ||
            phase == ConnectionPhase.PERMISSION_DENIED ||
            phase == ConnectionPhase.UNAVAILABLE ||
            phase == ConnectionPhase.BOOTLOADER
        ) {
            return
        }
        startRecovery()
    }

    private fun handleWirelessUnavailable() {
        if (_screenState.value.connectionPhase == ConnectionPhase.BOOTLOADER) {
            return
        }
        moveToUnavailable(ConsoleText.UNAVAILABLE_NOTE)
    }

    private suspend fun verifyDeviceConnection(): Boolean {
        Log.i(DiagnosticTags.CONSOLE, "开始验证设备 HTTP 链路")
        repeat(DeviceContract.VERIFY_ATTEMPTS) { attempt ->
            if (refreshStatusOnce(DeviceContract.VERIFY_TIMEOUT_MILLISECONDS)) {
                Log.i(DiagnosticTags.CONSOLE, "设备 HTTP 链路验证成功")
                consecutiveStatusFailures = 0
                return true
            }
            Log.w(
                DiagnosticTags.CONSOLE,
                "设备 HTTP 链路验证失败，尝试 ${attempt + 1}/${DeviceContract.VERIFY_ATTEMPTS}",
            )
            if (attempt < DeviceContract.VERIFY_ATTEMPTS - 1) {
                delay(DeviceContract.VERIFY_RETRY_DELAY_MILLISECONDS)
            }
        }
        Log.w(DiagnosticTags.CONSOLE, "设备 HTTP 链路验证全部失败")
        return false
    }

    private fun becomeOnline(reused: Boolean, recovered: Boolean) {
        Log.i(DiagnosticTags.CONSOLE, "设备已上线，reused=$reused，recovered=$recovered")
        val restartCompleted = isRestartInProgress
        isRestartInProgress = false
        automaticRecoveryAttempts = 0
        consecutiveStatusFailures = 0
        permissionRequestInFlight = false
        hasEverBeenOnline = true
        val readyNote = when {
            restartCompleted -> ConsoleText.LINK_READY_AFTER_RESTART
            recovered -> ConsoleText.LINK_READY_RECOVERED
            reused -> ConsoleText.LINK_READY_REUSED
            else -> ConsoleText.LINK_READY_NEW
        }
        _screenState.update { state ->
            state.copy(
                connectionPhase = ConnectionPhase.ONLINE,
                connectionNote = readyNote,
                startingAttack = false,
                stoppingAttack = false,
                bluetoothStarting = false,
                bluetoothStopping = false,
                bluetoothError = null,
                restartRequestInFlight = false,
                restartDialogVisible = false,
                bootDialogVisible = false,
                bootRequestInFlight = false,
                notice = when {
                    restartCompleted -> ConsoleNotice(ConsoleText.RESTART_COMPLETED_NOTICE, ConsoleTone.ACCENT)
                    recovered -> ConsoleNotice(ConsoleText.LINK_READY_RECOVERED, ConsoleTone.ACCENT)
                    else -> state.notice
                },
            )
        }
        startPolling()
        repository.startLogStream()
        if (!_screenState.value.scanInProgress) {
            scanAccessPoints()
        }
    }

    private fun startRecovery(initialDelayMilliseconds: Long = DeviceContract.RECOVERY_DELAY_MILLISECONDS) {
        Log.i(DiagnosticTags.CONSOLE, "进入链路恢复，delay=$initialDelayMilliseconds")
        if (automaticRecoveryAttempts >= DeviceContract.MAX_AUTOMATIC_RECOVERY_ATTEMPTS) {
            moveToUnavailable(ConsoleText.RECOVERY_EXHAUSTED_NOTE)
            return
        }
        automaticRecoveryAttempts += 1
        stopPolling()
        connectionRequestTimeoutJob?.cancel()
        connectionRequestTimeoutJob = null
        connectionAttemptJob?.cancel()
        connectionAttemptJob = null
        commandJob?.cancel()
        commandJob = null
        bluetoothCommandJob?.cancel()
        bluetoothCommandJob = null
        accessPointLoadJob?.cancel()
        accessPointLoadJob = null
        recoveryJob?.cancel()
        wirelessLinkManager.releaseCurrentConnection()
        resetScanTracking()
        val restarting = isRestartInProgress
        _screenState.update { state ->
            state.copy(
                connectionPhase = if (restarting) ConnectionPhase.RESTARTING else ConnectionPhase.RECOVERING,
                connectionNote = if (restarting) ConsoleText.RESTARTING_NOTE else ConsoleText.RECOVERY_NOTE,
                deviceStatus = null,
                scanInProgress = false,
                loadingAccessPoints = false,
                startingAttack = false,
                stoppingAttack = false,
                bluetoothDevices = emptyList(),
                selectedBluetoothDevice = null,
                bluetoothAttack = null,
                bluetoothLoaded = false,
                bluetoothError = null,
                bluetoothStarting = false,
                bluetoothStopping = false,
                restartRequestInFlight = false,
                restartDialogVisible = false,
                bootDialogVisible = false,
                bootRequestInFlight = false,
                notice = if (restarting) state.notice else null,
            )
        }
        val recoveryAttempt = automaticRecoveryAttempts
        recoveryJob = viewModelScope.launch {
            delay(initialDelayMilliseconds)
            if (recoveryAttempt != automaticRecoveryAttempts) {
                return@launch
            }
            if (_screenState.value.connectionPhase == ConnectionPhase.ONLINE) {
                return@launch
            }
            if (refreshStatusOnce(DeviceContract.PROBE_TIMEOUT_MILLISECONDS)) {
                becomeOnline(reused = true, recovered = hasEverBeenOnline)
                return@launch
            }
            if (recoveryAttempt != automaticRecoveryAttempts) {
                return@launch
            }
            requestWifiNetworkOrPermission()
        }
    }

    private fun handleConnectionLost() {
        if (_screenState.value.connectionPhase != ConnectionPhase.ONLINE) {
            return
        }
        startRecovery()
    }

    private fun moveToUnavailable(
        note: String,
        phase: ConnectionPhase = ConnectionPhase.UNAVAILABLE,
        notice: ConsoleNotice? = null,
    ) {
        Log.w(DiagnosticTags.CONSOLE, "进入设备未接入状态：$note")
        isRestartInProgress = false
        automaticRecoveryAttempts = 0
        permissionRequestInFlight = false
        stopPolling()
        connectionRequestTimeoutJob?.cancel()
        connectionRequestTimeoutJob = null
        connectionAttemptJob?.cancel()
        connectionAttemptJob = null
        commandJob?.cancel()
        commandJob = null
        accessPointLoadJob?.cancel()
        accessPointLoadJob = null
        recoveryJob?.cancel()
        recoveryJob = null
        wirelessLinkManager.releaseCurrentConnection()
        resetScanTracking()
        _screenState.update { state ->
            state.copy(
                connectionPhase = phase,
                connectionNote = note,
                deviceStatus = null,
                scanInProgress = false,
                loadingAccessPoints = false,
                startingAttack = false,
                stoppingAttack = false,
                bluetoothDevices = emptyList(),
                selectedBluetoothDevice = null,
                bluetoothAttack = null,
                bluetoothLoaded = false,
                bluetoothError = null,
                bluetoothStarting = false,
                bluetoothStopping = false,
                restartRequestInFlight = false,
                restartDialogVisible = false,
                bootDialogVisible = false,
                bootRequestInFlight = false,
                notice = notice,
            )
        }
        repository.stopLogStream()
    }

    private fun beginRestartRecovery() {
        isRestartInProgress = true
        automaticRecoveryAttempts = 0
        commandJob = null
        resetScanTracking()
        _screenState.update { state ->
            state.copy(
                accessPoints = emptyList(),
                selectedAccessPoint = null,
                accessPointsLoaded = false,
                loadingAccessPoints = false,
                scanInProgress = false,
                startingAttack = false,
                stoppingAttack = false,
                restartRequestInFlight = false,
                restartDialogVisible = false,
                bootDialogVisible = false,
                bootRequestInFlight = false,
                notice = ConsoleNotice(ConsoleText.RESTART_COMMAND_ACCEPTED_NOTICE, ConsoleTone.WARNING),
            )
        }
        startRecovery(DeviceContract.RESTART_RECOVERY_DELAY_MILLISECONDS)
    }

    private fun startPolling() {
        pollingJob?.cancel()
        pollingJob = viewModelScope.launch {
            while (isActive && _screenState.value.connectionPhase == ConnectionPhase.ONLINE) {
                if (refreshStatusOnce(DeviceContract.STATUS_TIMEOUT_MILLISECONDS)) {
                    consecutiveStatusFailures = 0
                } else {
                    consecutiveStatusFailures += 1
                    if (consecutiveStatusFailures >= DeviceContract.STATUS_FAILURE_THRESHOLD) {
                        handleConnectionLost()
                        return@launch
                    }
                }
                delay(DeviceContract.STATUS_POLL_INTERVAL_MILLISECONDS)
            }
        }
        startBluetoothPolling()
    }

    private fun stopPolling() {
        pollingJob?.cancel()
        pollingJob = null
        bluetoothPollingJob?.cancel()
        bluetoothPollingJob = null
    }

    private fun startBluetoothPolling() {
        bluetoothPollingJob?.cancel()
        bluetoothPollingJob = viewModelScope.launch {
            while (isActive && _screenState.value.connectionPhase == ConnectionPhase.ONLINE) {
                refreshBluetoothSnapshotOnce()
                delay(DeviceContract.BLUETOOTH_POLL_INTERVAL_MILLISECONDS)
            }
        }
    }

    private suspend fun refreshBluetoothSnapshotOnce() {
        if (_screenState.value.connectionPhase != ConnectionPhase.ONLINE) {
            return
        }
        val snapshot = try {
            repository.fetchBluetoothSnapshot()
        } catch (exception: CancellationException) {
            throw exception
        } catch (exception: Exception) {
            if (_screenState.value.connectionPhase == ConnectionPhase.ONLINE) {
                _screenState.update { state ->
                    if (state.bluetoothLoaded) {
                        state
                    } else {
                        state.copy(bluetoothError = ConsoleText.BLUETOOTH_LIST_UNAVAILABLE)
                    }
                }
            }
            return
        }
        if (_screenState.value.connectionPhase != ConnectionPhase.ONLINE) {
            return
        }
        val previousState = _screenState.value
        val previousAttack = previousState.bluetoothAttack
        val currentSelection = previousState.selectedBluetoothDevice
        val candidateSelection = currentSelection ?: snapshot.devices.firstOrNull { device ->
            device.address == snapshot.attack.targetAddress &&
                device.addressType == snapshot.attack.targetAddressType
        }
        val matchedSelection = candidateSelection?.let { previous ->
            snapshot.devices.firstOrNull { device ->
                device.address == previous.address && device.addressType == previous.addressType
            }
        }
        val selectionLost = currentSelection != null && matchedSelection == null
        _screenState.update { state ->
            state.copy(
                bluetoothDevices = snapshot.devices,
                selectedBluetoothDevice = matchedSelection,
                bluetoothAttack = snapshot.attack,
                bluetoothLoaded = true,
                bluetoothError = null,
            )
        }
        if (selectionLost) {
            setNoticeText(ConsoleText.BLUETOOTH_TARGET_LOST, ConsoleTone.WARNING)
        }
        if (previousAttack?.active == true && !snapshot.attack.active) {
            setNoticeText(
                ConsoleText.bluetoothAttackEnded(
                    snapshot.attack.attempts,
                    snapshot.attack.connections,
                ),
                ConsoleTone.ACCENT,
            )
        }
    }

    private suspend fun synchronizeAfterCommand(): Boolean {
        if (_screenState.value.connectionPhase != ConnectionPhase.ONLINE) {
            return false
        }
        return if (refreshStatusOnce(DeviceContract.STATUS_TIMEOUT_MILLISECONDS)) {
            consecutiveStatusFailures = 0
            true
        } else {
            consecutiveStatusFailures += 1
            if (consecutiveStatusFailures >= DeviceContract.STATUS_FAILURE_THRESHOLD) {
                handleConnectionLost()
            }
            false
        }
    }

    private suspend fun refreshStatusOnce(timeoutMilliseconds: Long): Boolean {
        return statusRequestMutex.withLock {
            val status = try {
                repository.fetchStatus(timeoutMilliseconds)
            } catch (exception: CancellationException) {
                throw exception
            } catch (exception: Exception) {
                DiagnosticRecorder.record(
                    DiagnosticTags.CONSOLE,
                    "状态请求失败 timeout=$timeoutMilliseconds",
                    exception,
                )
                return@withLock false
            }
            applyDeviceStatus(status)
            true
        }
    }

    private fun applyDeviceStatus(status: DeviceStatus) {
        val previousStatus = _screenState.value.deviceStatus
        var scanActive = _screenState.value.scanInProgress
        val now = SystemClock.elapsedRealtime()
        if (status.scanning) {
            if (!scanActive) {
                scanActive = true
                scanObservedScanning = true
                scanStartedAtMillis = now
            } else {
                scanObservedScanning = true
            }
        }
        var scanCompleted = false
        if (!status.scanning && scanActive) {
            val graceElapsed = now - scanStartedAtMillis >= DeviceContract.SCAN_GRACE_PERIOD_MILLISECONDS
            if (!scanRequestInFlight && (scanObservedScanning || graceElapsed)) {
                scanCompleted = true
            }
        }
        _screenState.update { state ->
            state.copy(
                deviceStatus = status,
                scanInProgress = if (scanCompleted) false else scanActive,
            )
        }
        if (previousStatus?.attackActive == true && !status.attackActive) {
            setNoticeText(
                ConsoleText.attackEnded(status.attackFramesSent, status.attackFramesFailed),
                ConsoleTone.ACCENT,
            )
        }
        if (scanCompleted) {
            finishScan(status)
        }
    }

    private fun finishScan(completedStatus: DeviceStatus) {
        resetScanTracking()
        val previousSelection = _screenState.value.selectedAccessPoint
        if (ConsoleText.indicatesScanFailure(completedStatus.message)) {
            _screenState.update { it.copy(scanInProgress = false) }
            setNoticeText(
                normalizedMessageOrFallback(completedStatus.message, ConsoleText.SCAN_FAILED),
                ConsoleTone.DANGER,
            )
            return
        }
        _screenState.update { state ->
            state.copy(
                scanInProgress = false,
                loadingAccessPoints = true,
                accessPoints = emptyList(),
                selectedAccessPoint = null,
                accessPointsLoaded = false,
            )
        }
        refreshAccessPoints(afterScan = true, previousSelection = previousSelection)
    }

    private fun refreshAccessPoints(
        afterScan: Boolean,
        previousSelection: AccessPoint? = null,
    ) {
        accessPointLoadJob?.cancel()
        _screenState.update { it.copy(loadingAccessPoints = true) }
        accessPointLoadJob = viewModelScope.launch {
            val accessPoints = try {
                repository.fetchAccessPoints()
            } catch (exception: CancellationException) {
                throw exception
            } catch (exception: Exception) {
                _screenState.update { it.copy(loadingAccessPoints = false) }
                if (_screenState.value.connectionPhase == ConnectionPhase.ONLINE) {
                    setNoticeText(ConsoleText.ACCESS_POINTS_LOAD_FAILED, ConsoleTone.DANGER)
                }
                return@launch
            }
            val stateBefore = _screenState.value
            val selectionCandidate = if (afterScan) previousSelection else stateBefore.selectedAccessPoint
            val matchedSelection = selectionCandidate?.let { previous ->
                accessPoints.firstOrNull { candidate ->
                    candidate.accessPointAddress.equals(previous.accessPointAddress, ignoreCase = true)
                }
            }
            val selectionLost = selectionCandidate != null && matchedSelection == null
            _screenState.update { state ->
                state.copy(
                    accessPoints = accessPoints,
                    selectedAccessPoint = matchedSelection,
                    accessPointsLoaded = true,
                    loadingAccessPoints = false,
                )
            }
            if (afterScan) {
                val notice = when {
                    selectionLost -> ConsoleNotice(
                        ConsoleText.scanCompletedSelectionLost(accessPoints.size),
                        ConsoleTone.WARNING,
                    )
                    accessPoints.isEmpty() -> ConsoleNotice(
                        ConsoleText.SCAN_COMPLETED_EMPTY,
                        ConsoleTone.NEUTRAL,
                    )
                    else -> ConsoleNotice(
                        ConsoleText.scanCompleted(accessPoints.size),
                        ConsoleTone.ACCENT,
                    )
                }
                _screenState.update { it.copy(notice = notice) }
            } else if (selectionLost) {
                setNoticeText(ConsoleText.TARGET_LOST_AFTER_SYNC, ConsoleTone.WARNING)
            }
        }
    }

    private fun appendLogLines(lines: List<String>) {
        if (lines.isEmpty()) {
            return
        }
        val appendedLines = lines.map { text ->
            logSequence += 1
            LogLine(sequence = logSequence, text = text)
        }
        _screenState.update { state ->
            val combined = state.logs + appendedLines
            val limited = if (combined.size > DeviceContract.LOG_MAX_LINE_COUNT) {
                combined.takeLast(DeviceContract.LOG_MAX_LINE_COUNT)
            } else {
                combined
            }
            state.copy(
                logs = limited,
                logsCleared = false,
                unreadLogLineCount = if (state.logFollowEnabled) {
                    0
                } else {
                    state.unreadLogLineCount + appendedLines.size
                },
            )
        }
    }

    private fun resetScanTracking() {
        scanRequestInFlight = false
        scanObservedScanning = false
        scanStartedAtMillis = 0L
    }

    private fun scheduleConnectionRequestTimeout() {
        connectionRequestTimeoutJob?.cancel()
        connectionRequestTimeoutJob = viewModelScope.launch {
            delay(DeviceContract.CONNECTION_REQUEST_TIMEOUT_MILLISECONDS)
            val phase = _screenState.value.connectionPhase
            if (phase == ConnectionPhase.CONNECTING || phase == ConnectionPhase.RESTARTING) {
                Log.w(DiagnosticTags.CONSOLE, "等待系统确认无线网络超时")
                connectionRequestTimeoutJob = null
                moveToUnavailable(ConsoleText.CONNECTION_TIMEOUT_NOTE)
            }
        }
    }

    private fun permissionDisplayName(): String {
        return if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
            ConsoleText.NEARBY_AND_LOCATION_PERMISSION_NAME
        } else {
            ConsoleText.LOCATION_PERMISSION_NAME
        }
    }

    private fun normalizedMessageOrFallback(message: String, fallback: String): String {
        val normalized = DeviceMessageNormalizer.normalize(message)
        return normalized.ifBlank { fallback }
    }

    private fun setNoticeText(message: String, tone: ConsoleTone) {
        _screenState.update { state ->
            state.copy(notice = ConsoleNotice(message = message, tone = tone))
        }
    }
}
