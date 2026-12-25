package xin.ctkqiang.cyber.console.data.network

import android.util.Log
import xin.ctkqiang.cyber.console.core.constants.ConsoleText
import xin.ctkqiang.cyber.console.core.constants.DeviceContract
import xin.ctkqiang.cyber.console.core.constants.DiagnosticTags
import xin.ctkqiang.cyber.console.core.diagnostics.DiagnosticRecorder
import kotlinx.coroutines.suspendCancellableCoroutine
import okhttp3.Call
import okhttp3.Callback
import okhttp3.OkHttpClient
import okhttp3.Request
import okhttp3.RequestBody.Companion.toRequestBody
import okhttp3.Response
import org.json.JSONObject
import java.io.IOException
import java.util.concurrent.TimeUnit
import kotlin.coroutines.resume
import kotlin.coroutines.resumeWithException

class DeviceServiceClient(
    private val baseAddress: String = DeviceContract.serviceBaseAddress,
) {
    private val networkClient: OkHttpClient = OkHttpClient.Builder()
        .connectTimeout(DeviceContract.CONNECT_TIMEOUT_MILLISECONDS, TimeUnit.MILLISECONDS)
        .readTimeout(DeviceContract.READ_TIMEOUT_MILLISECONDS, TimeUnit.MILLISECONDS)
        .writeTimeout(DeviceContract.WRITE_TIMEOUT_MILLISECONDS, TimeUnit.MILLISECONDS)
        .callTimeout(DeviceContract.CALL_TIMEOUT_MILLISECONDS, TimeUnit.MILLISECONDS)
        .retryOnConnectionFailure(true)
        .socketFactory(DeviceSocketFactory)
        .build()

    suspend fun get(path: String, timeoutMilliseconds: Long): String {
        val request = Request.Builder()
            .url(baseAddress + path)
            .get()
            .header("Accept", "application/json")
            .header("Cache-Control", "no-cache")
            .build()
        return execute(request, timeoutMilliseconds)
    }

    suspend fun post(path: String, timeoutMilliseconds: Long): String {
        val request = Request.Builder()
            .url(baseAddress + path)
            .post(ByteArray(0).toRequestBody(null))
            .header("Accept", "application/json")
            .header("Cache-Control", "no-cache")
            .build()
        return execute(request, timeoutMilliseconds)
    }

    private suspend fun execute(request: Request, timeoutMilliseconds: Long): String {
        val call = networkClient.newCall(request)
        call.timeout().timeout(timeoutMilliseconds, TimeUnit.MILLISECONDS)
        return suspendCancellableCoroutine { continuation ->
            continuation.invokeOnCancellation { call.cancel() }
            call.enqueue(object : Callback {
                override fun onFailure(call: Call, exception: IOException) {
                    Log.w(
                        DiagnosticTags.SERVICE,
                        "设备请求失败：${request.url.encodedPath}，超时=${timeoutMilliseconds}ms",
                        exception,
                    )
                    DiagnosticRecorder.record(
                        DiagnosticTags.SERVICE,
                        "请求失败 path=${request.url.encodedPath} timeout=$timeoutMilliseconds",
                        exception,
                    )
                    if (continuation.isActive) {
                        continuation.resumeWithException(
                            DeviceRequestException(ConsoleText.ERROR_DEVICE_UNREACHABLE, exception),
                        )
                    }
                }

                override fun onResponse(call: Call, response: Response) {
                    try {
                        response.use { received ->
                            val payload = received.body?.string().orEmpty()
                            if (received.isSuccessful) {
                                if (continuation.isActive) {
                                    continuation.resume(payload)
                                }
                            } else {
                                val errorMessage = extractErrorMessage(payload)
                                    ?: ConsoleText.errorHttp(received.code)
                                if (continuation.isActive) {
                                    continuation.resumeWithException(DeviceRequestException(errorMessage))
                                }
                            }
                        }
                    } catch (exception: IOException) {
                        if (continuation.isActive) {
                            continuation.resumeWithException(
                                DeviceRequestException(ConsoleText.ERROR_DEVICE_UNREACHABLE, exception),
                            )
                        }
                    } catch (exception: RuntimeException) {
                        if (continuation.isActive) {
                            continuation.resumeWithException(
                                DeviceRequestException(ConsoleText.ERROR_INVALID_RESPONSE, exception),
                            )
                        }
                    }
                }
            })
        }
    }

    private fun extractErrorMessage(payload: String): String? {
        return try {
            val root = JSONObject(payload)
            val message = if (root.isNull("message")) "" else root.optString("message", "")
            message.trim().takeIf { it.isNotEmpty() }
        } catch (_: Exception) {
            null
        }
    }
}
