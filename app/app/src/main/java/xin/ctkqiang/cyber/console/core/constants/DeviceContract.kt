package xin.ctkqiang.cyber.console.core.constants

object DeviceContract {
    const val DEVICE_ADDRESS = "192.168.4.1"
    const val NETWORK_NAME = "NezhaCyber"
    const val SERVICE_SCHEME = "http"
    const val LOG_STREAM_SCHEME = "ws"
    const val STATUS_PATH = "/api/status"
    const val ACCESS_POINTS_PATH = "/api/aps"
    const val SCAN_PATH = "/api/scan"
    const val START_PATH = "/api/start"
    const val STOP_PATH = "/api/stop"
    const val RESTART_PATH = "/api/restart"
    const val LOG_STREAM_PATH = "/ws/logs"
    const val DEFAULT_DURATION_SECONDS = 15
    val DURATION_OPTIONS_SECONDS: List<Int> = listOf(5, 15, 30, 60)
    const val STATUS_POLL_INTERVAL_MILLISECONDS = 700L
    const val SCAN_GRACE_PERIOD_MILLISECONDS = 2_500L
    const val PROBE_TIMEOUT_MILLISECONDS = 1_800L
    const val VERIFY_TIMEOUT_MILLISECONDS = 2_200L
    const val STATUS_TIMEOUT_MILLISECONDS = 5_000L
    const val ACCESS_POINTS_TIMEOUT_MILLISECONDS = 5_000L
    const val ACTION_TIMEOUT_MILLISECONDS = 8_000L
    const val CONNECT_TIMEOUT_MILLISECONDS = 2_500L
    const val READ_TIMEOUT_MILLISECONDS = 8_000L
    const val WRITE_TIMEOUT_MILLISECONDS = 4_000L
    const val CALL_TIMEOUT_MILLISECONDS = 10_000L
    const val VERIFY_ATTEMPTS = 3
    const val VERIFY_RETRY_DELAY_MILLISECONDS = 300L
    const val STATUS_FAILURE_THRESHOLD = 2
    const val RECOVERY_DELAY_MILLISECONDS = 800L
    const val RESTART_RECOVERY_DELAY_MILLISECONDS = 2_400L
    const val CONNECTION_REQUEST_TIMEOUT_MILLISECONDS = 45_000L
    const val MAX_AUTOMATIC_RECOVERY_ATTEMPTS = 3
    const val LOG_RECONNECT_BASE_DELAY_MILLISECONDS = 1_000L
    const val LOG_RECONNECT_MAX_DELAY_MILLISECONDS = 8_000L
    const val LOG_RECONNECT_BACKOFF_FACTOR = 2
    const val LOG_MAX_LINE_COUNT = 2_000
    const val LOG_STREAM_CONNECT_TIMEOUT_MILLISECONDS = 3_500L
    const val LOG_STREAM_NORMAL_CLOSURE_CODE = 1000
    val serviceBaseAddress: String = "$SERVICE_SCHEME://$DEVICE_ADDRESS"
    val logStreamAddress: String = "$LOG_STREAM_SCHEME://$DEVICE_ADDRESS$LOG_STREAM_PATH"
}
