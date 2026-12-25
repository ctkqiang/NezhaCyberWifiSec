package xin.ctkqiang.cyber.console.data.network

import xin.ctkqiang.cyber.console.core.constants.DeviceContract
import xin.ctkqiang.cyber.console.data.model.LogStreamState
import kotlinx.coroutines.CompletableDeferred
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.channels.BufferOverflow
import kotlinx.coroutines.currentCoroutineContext
import kotlinx.coroutines.delay
import kotlinx.coroutines.flow.MutableSharedFlow
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.SharedFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asSharedFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.isActive
import kotlinx.coroutines.launch
import okhttp3.OkHttpClient
import okhttp3.Request
import okhttp3.Response
import okhttp3.WebSocket
import okhttp3.WebSocketListener
import java.util.concurrent.TimeUnit
import java.util.concurrent.atomic.AtomicBoolean
import kotlin.math.min

class LogStreamClient(
    streamAddress: String = DeviceContract.logStreamAddress,
) {
    private val networkClient: OkHttpClient = OkHttpClient.Builder()
        .connectTimeout(DeviceContract.LOG_STREAM_CONNECT_TIMEOUT_MILLISECONDS, TimeUnit.MILLISECONDS)
        .readTimeout(0, TimeUnit.MILLISECONDS)
        .writeTimeout(0, TimeUnit.MILLISECONDS)
        .callTimeout(0, TimeUnit.MILLISECONDS)
        .retryOnConnectionFailure(false)
        .socketFactory(DeviceSocketFactory)
        .build()
    private val streamRequest: Request = Request.Builder().url(streamAddress).build()
    private val streamScope = CoroutineScope(SupervisorJob() + Dispatchers.IO)
    private val _connectionState = MutableStateFlow(LogStreamState.DISCONNECTED)
    val connectionState: StateFlow<LogStreamState> = _connectionState.asStateFlow()
    private val _receivedLines = MutableSharedFlow<List<String>>(
        extraBufferCapacity = 64,
        onBufferOverflow = BufferOverflow.DROP_OLDEST,
    )
    val receivedLines: SharedFlow<List<String>> = _receivedLines.asSharedFlow()
    private var streamJob: Job? = null
    private var activeSocket: WebSocket? = null
    @Volatile
    private var generation: Long = 0L

    @Synchronized
    fun start() {
        if (streamJob?.isActive == true) {
            return
        }
        generation += 1
        val streamGeneration = generation
        _connectionState.value = LogStreamState.CONNECTING
        streamJob = streamScope.launch { runStreamLoop(streamGeneration) }
    }

    @Synchronized
    fun stop() {
        generation += 1
        streamJob?.cancel()
        streamJob = null
        activeSocket?.cancel()
        activeSocket = null
        _connectionState.value = LogStreamState.DISCONNECTED
    }

    private suspend fun runStreamLoop(streamGeneration: Long) {
        var failureAttempt = 0
        while (currentCoroutineContext().isActive && streamGeneration == generation) {
            val awaitingState = if (failureAttempt == 0) {
                LogStreamState.CONNECTING
            } else {
                LogStreamState.RECONNECTING
            }
            publishState(awaitingState, streamGeneration)
            val wasConnected = connectOnce(streamGeneration)
            if (!currentCoroutineContext().isActive || streamGeneration != generation) {
                return
            }
            if (wasConnected) {
                failureAttempt = 0
            }
            failureAttempt += 1
            publishState(LogStreamState.RECONNECTING, streamGeneration)
            delay(backoffDelayMilliseconds(failureAttempt))
        }
    }

    private suspend fun connectOnce(streamGeneration: Long): Boolean {
        val termination = CompletableDeferred<Boolean>()
        val opened = AtomicBoolean(false)
        val listener = object : WebSocketListener() {
            override fun onOpen(webSocket: WebSocket, response: Response) {
                opened.set(true)
                publishState(LogStreamState.CONNECTED, streamGeneration)
            }

            override fun onMessage(webSocket: WebSocket, text: String) {
                if (streamGeneration != generation) {
                    return
                }
                val lines = splitLogLines(text)
                if (lines.isNotEmpty()) {
                    _receivedLines.tryEmit(lines)
                }
            }

            override fun onClosing(webSocket: WebSocket, code: Int, reason: String) {
                webSocket.close(DeviceContract.LOG_STREAM_NORMAL_CLOSURE_CODE, null)
            }

            override fun onClosed(webSocket: WebSocket, code: Int, reason: String) {
                termination.complete(opened.get())
            }

            override fun onFailure(webSocket: WebSocket, throwable: Throwable, response: Response?) {
                termination.complete(opened.get())
            }
        }
        val socket = networkClient.newWebSocket(streamRequest, listener)
        activeSocket = socket
        return try {
            termination.await()
        } finally {
            if (activeSocket === socket) {
                activeSocket = null
            }
            socket.cancel()
        }
    }

    @Synchronized
    private fun publishState(state: LogStreamState, streamGeneration: Long) {
        if (streamGeneration != generation) {
            return
        }
        _connectionState.value = state
    }

    private fun splitLogLines(text: String): List<String> {
        return text.split('\n')
            .map { line -> line.removeSuffix("\r") }
            .filter { line -> line.isNotEmpty() }
    }

    private fun backoffDelayMilliseconds(attempt: Int): Long {
        var delay = DeviceContract.LOG_RECONNECT_BASE_DELAY_MILLISECONDS
        val exponent = (attempt - 1).coerceAtLeast(0)
        repeat(min(exponent, 8)) {
            delay = (delay * DeviceContract.LOG_RECONNECT_BACKOFF_FACTOR)
                .coerceAtMost(DeviceContract.LOG_RECONNECT_MAX_DELAY_MILLISECONDS)
        }
        return delay.coerceAtMost(DeviceContract.LOG_RECONNECT_MAX_DELAY_MILLISECONDS)
    }
}
