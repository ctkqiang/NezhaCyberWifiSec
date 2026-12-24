package xin.ctkqiang.cyber.console.ui.console

fun ConsoleUiState.canScanAccessPoints(): Boolean {
    val status = deviceStatus ?: return false
    return connectionPhase == ConnectionPhase.ONLINE &&
        !status.attackActive &&
        !scanInProgress &&
        !loadingAccessPoints &&
        !startingAttack &&
        !stoppingAttack &&
        !restartRequestInFlight
}

fun ConsoleUiState.canSelectAccessPoint(): Boolean {
    val status = deviceStatus ?: return false
    return connectionPhase == ConnectionPhase.ONLINE &&
        !status.attackActive &&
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
        !scanInProgress &&
        !loadingAccessPoints &&
        !startingAttack &&
        !stoppingAttack &&
        !restartRequestInFlight
}

fun ConsoleUiState.isAttackInputLocked(): Boolean {
    val status = deviceStatus
    return startingAttack ||
        stoppingAttack ||
        status?.attackActive == true ||
        restartRequestInFlight
}
