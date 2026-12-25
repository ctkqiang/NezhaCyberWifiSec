package xin.ctkqiang.cyber.console.ui.console

fun ConsoleUiState.canScanAccessPoints(): Boolean {
    val status = deviceStatus ?: return false
    return connectionPhase == ConnectionPhase.ONLINE &&
        !status.attackActive &&
        bluetoothAttack?.active != true &&
        !bluetoothStarting &&
        !bluetoothStopping &&
        !scanInProgress &&
        !loadingAccessPoints &&
        !startingAttack &&
        !stoppingAttack &&
        !restartRequestInFlight &&
        !bootRequestInFlight
}

fun ConsoleUiState.canSelectAccessPoint(): Boolean {
    val status = deviceStatus ?: return false
    return connectionPhase == ConnectionPhase.ONLINE &&
        !status.attackActive &&
        bluetoothAttack?.active != true &&
        !bluetoothStarting &&
        !bluetoothStopping &&
        !scanInProgress &&
        !loadingAccessPoints &&
        !startingAttack &&
        !stoppingAttack &&
        !restartRequestInFlight
}

fun ConsoleUiState.canStartAttack(): Boolean {
    val status = deviceStatus ?: return false
    val target = selectedAccessPoint ?: return false
    val targetStillListed = accessPoints.any { accessPoint ->
        accessPoint.index == target.index &&
            accessPoint.accessPointAddress == target.accessPointAddress
    }
    return connectionPhase == ConnectionPhase.ONLINE &&
        !status.attackActive &&
        bluetoothAttack?.active != true &&
        !bluetoothStarting &&
        !bluetoothStopping &&
        !scanInProgress &&
        !loadingAccessPoints &&
        !startingAttack &&
        !stoppingAttack &&
        !restartRequestInFlight &&
        targetStillListed &&
        clientAddressError == null &&
        status.rawDeauthEnabled &&
        status.activeTransmissionEnabled
}

fun ConsoleUiState.canStopAttack(): Boolean {
    val status = deviceStatus ?: return false
    return connectionPhase == ConnectionPhase.ONLINE &&
        status.attackActive &&
        !startingAttack &&
        !stoppingAttack &&
        !restartRequestInFlight
}

fun ConsoleUiState.canRequestRestart(): Boolean {
    deviceStatus ?: return false
    return connectionPhase == ConnectionPhase.ONLINE &&
        !bluetoothStarting &&
        !bluetoothStopping &&
        !scanInProgress &&
        !loadingAccessPoints &&
        !startingAttack &&
        !stoppingAttack &&
        !restartRequestInFlight
}

fun ConsoleUiState.canRequestBoot(): Boolean {
    deviceStatus ?: return false
    return connectionPhase == ConnectionPhase.ONLINE &&
        !bluetoothStarting &&
        !bluetoothStopping &&
        !scanInProgress &&
        !loadingAccessPoints &&
        !startingAttack &&
        !stoppingAttack &&
        !restartRequestInFlight &&
        !bootRequestInFlight
}

fun ConsoleUiState.isAttackInputLocked(): Boolean {
    val status = deviceStatus
    return startingAttack ||
        stoppingAttack ||
        status?.attackActive == true ||
        restartRequestInFlight
}

fun ConsoleUiState.canSelectBluetoothDevice(): Boolean {
    return connectionPhase == ConnectionPhase.ONLINE &&
        bluetoothAttack?.active != true &&
        !bluetoothStarting &&
        !bluetoothStopping &&
        !restartRequestInFlight
}

fun ConsoleUiState.canStartBluetoothAttack(): Boolean {
    val target = selectedBluetoothDevice ?: return false
    val targetStillListed = bluetoothDevices.any { device ->
        device.address == target.address && device.addressType == target.addressType
    }
    return connectionPhase == ConnectionPhase.ONLINE &&
        targetStillListed &&
        deviceStatus != null &&
        deviceStatus.attackActive != true &&
        !scanInProgress &&
        !loadingAccessPoints &&
        !startingAttack &&
        !stoppingAttack &&
        bluetoothAttack?.active != true &&
        !bluetoothStarting &&
        !bluetoothStopping &&
        !restartRequestInFlight
}

fun ConsoleUiState.canStopBluetoothAttack(): Boolean {
    return connectionPhase == ConnectionPhase.ONLINE &&
        bluetoothAttack?.active == true &&
        !bluetoothStarting &&
        !bluetoothStopping &&
        !restartRequestInFlight
}

fun ConsoleUiState.isBluetoothInputLocked(): Boolean {
    return bluetoothAttack?.active == true ||
        bluetoothStarting ||
        bluetoothStopping ||
        restartRequestInFlight
}
