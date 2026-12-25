package xin.ctkqiang.cyber.console.data.repository

import xin.ctkqiang.cyber.console.core.constants.ConsoleText
import xin.ctkqiang.cyber.console.core.constants.DeviceContract
import xin.ctkqiang.cyber.console.data.model.AccessPoint
import xin.ctkqiang.cyber.console.data.model.BluetoothSnapshot
import xin.ctkqiang.cyber.console.data.model.DeviceAction
import xin.ctkqiang.cyber.console.data.model.DeviceStatus
import xin.ctkqiang.cyber.console.data.model.LogStreamState
import xin.ctkqiang.cyber.console.data.network.DeviceRequestException
import xin.ctkqiang.cyber.console.data.network.DeviceResponseParser
import xin.ctkqiang.cyber.console.data.network.DeviceServiceClient
import xin.ctkqiang.cyber.console.data.network.LogStreamClient
import kotlinx.coroutines.flow.SharedFlow
import kotlinx.coroutines.flow.StateFlow

class DeviceRepository(
    private val serviceClient: DeviceServiceClient = DeviceServiceClient(),
    private val logStreamClient: LogStreamClient = LogStreamClient(),
) {
    val logConnectionState: StateFlow<LogStreamState> = logStreamClient.connectionState
    val receivedLogLines: SharedFlow<List<String>> = logStreamClient.receivedLines

    suspend fun fetchStatus(
        timeoutMilliseconds: Long = DeviceContract.STATUS_TIMEOUT_MILLISECONDS,
    ): DeviceStatus {
        return parseStatus(
            serviceClient.get(DeviceContract.STATUS_PATH, timeoutMilliseconds),
        )
    }

    suspend fun fetchAccessPoints(): List<AccessPoint> {
        return parseAccessPoints(
            serviceClient.get(
                DeviceContract.ACCESS_POINTS_PATH,
                DeviceContract.ACCESS_POINTS_TIMEOUT_MILLISECONDS,
            ),
        )
    }

    suspend fun requestScan(): DeviceAction {
        return parseAction(
            serviceClient.get(DeviceContract.SCAN_PATH, DeviceContract.ACTION_TIMEOUT_MILLISECONDS),
        )
    }

    suspend fun startAttack(
        accessPointIndex: Int,
        clientHardwareAddress: String,
        durationSeconds: Int,
    ): DeviceAction {
        val path = buildString {
            append(DeviceContract.START_PATH)
            append("?index=")
            append(accessPointIndex)
            append("&station=")
            append(clientHardwareAddress)
            append("&seconds=")
            append(durationSeconds)
        }
        return parseAction(serviceClient.get(path, DeviceContract.ACTION_TIMEOUT_MILLISECONDS))
    }

    suspend fun stopAttack(): DeviceAction {
        return parseAction(
            serviceClient.get(DeviceContract.STOP_PATH, DeviceContract.ACTION_TIMEOUT_MILLISECONDS),
        )
    }

    suspend fun fetchBluetoothSnapshot(): BluetoothSnapshot {
        val payload = serviceClient.get(
            DeviceContract.BLUETOOTH_PATH,
            DeviceContract.BLUETOOTH_TIMEOUT_MILLISECONDS,
        )
        return try {
            DeviceResponseParser.parseBluetoothSnapshot(payload)
        } catch (exception: Exception) {
            throw DeviceRequestException(ConsoleText.ERROR_INVALID_RESPONSE, exception)
        }
    }

    suspend fun startBluetoothAttack(
        targetAddress: String,
        targetAddressType: Int,
        durationSeconds: Int,
    ): DeviceAction {
        val path = buildString {
            append(DeviceContract.BLUETOOTH_START_PATH)
            append("?address=")
            append(targetAddress)
            append("&type=")
            append(targetAddressType)
            append("&seconds=")
            append(durationSeconds)
        }
        return parseAction(serviceClient.get(path, DeviceContract.ACTION_TIMEOUT_MILLISECONDS))
    }

    suspend fun stopBluetoothAttack(): DeviceAction {
        return parseAction(
            serviceClient.get(
                DeviceContract.BLUETOOTH_STOP_PATH,
                DeviceContract.ACTION_TIMEOUT_MILLISECONDS,
            ),
        )
    }

    suspend fun restartDevice(): DeviceAction {
        return parseAction(
            serviceClient.post(DeviceContract.RESTART_PATH, DeviceContract.ACTION_TIMEOUT_MILLISECONDS),
        )
    }

    suspend fun bootDevice(): DeviceAction {
        return parseAction(
            serviceClient.post(DeviceContract.BOOT_PATH, DeviceContract.ACTION_TIMEOUT_MILLISECONDS),
        )
    }

    fun startLogStream() {
        logStreamClient.start()
    }

    fun stopLogStream() {
        logStreamClient.stop()
    }

    fun close() {
        logStreamClient.stop()
    }

    private fun parseStatus(payload: String): DeviceStatus {
        return try {
            DeviceResponseParser.parseStatus(payload)
        } catch (exception: Exception) {
            throw DeviceRequestException(ConsoleText.ERROR_INVALID_RESPONSE, exception)
        }
    }

    private fun parseAccessPoints(payload: String): List<AccessPoint> {
        return try {
            DeviceResponseParser.parseAccessPoints(payload)
        } catch (exception: Exception) {
            throw DeviceRequestException(ConsoleText.ERROR_INVALID_RESPONSE, exception)
        }
    }

    private fun parseAction(payload: String): DeviceAction {
        return try {
            DeviceResponseParser.parseAction(payload)
        } catch (exception: Exception) {
            throw DeviceRequestException(ConsoleText.ERROR_INVALID_RESPONSE, exception)
        }
    }
}
