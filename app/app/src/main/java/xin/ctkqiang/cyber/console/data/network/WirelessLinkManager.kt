package xin.ctkqiang.cyber.console.data.network

import android.Manifest
import android.content.Context
import android.content.pm.PackageManager
import android.net.ConnectivityManager
import android.net.Network
import android.net.NetworkCapabilities
import android.net.NetworkRequest
import android.net.wifi.WifiNetworkSpecifier
import android.net.wifi.WifiInfo
import android.os.Build
import android.os.Handler
import android.os.Looper
import android.util.Log
import androidx.core.content.ContextCompat
import xin.ctkqiang.cyber.console.core.constants.DeviceContract
import xin.ctkqiang.cyber.console.core.constants.DiagnosticTags
import xin.ctkqiang.cyber.console.core.diagnostics.DiagnosticRecorder
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow

class WirelessLinkManager(context: Context) {
    private val applicationContext = context.applicationContext
    private val connectivityManager =
        applicationContext.getSystemService(ConnectivityManager::class.java)
    private val mainHandler = Handler(Looper.getMainLooper())
    private val _signal = MutableStateFlow(WirelessLinkSignal())
    val signal: StateFlow<WirelessLinkSignal> = _signal.asStateFlow()
    private var networkCallback: ConnectivityManager.NetworkCallback? = null
    private var boundNetwork: Network? = null
    private var sequence: Long = 0L
    private var generation: Long = 0L

    fun requiredPermissionNames(): List<String> {
        return if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
            listOf(
                Manifest.permission.NEARBY_WIFI_DEVICES,
                Manifest.permission.ACCESS_FINE_LOCATION,
            )
        } else {
            listOf(Manifest.permission.ACCESS_FINE_LOCATION)
        }
    }

    fun missingPermissionNames(): List<String> {
        return requiredPermissionNames().filter { permission ->
            ContextCompat.checkSelfPermission(applicationContext, permission) !=
                PackageManager.PERMISSION_GRANTED
        }
    }

    fun hasRequiredPermissions(): Boolean = missingPermissionNames().isEmpty()

    fun requestDeviceNetwork() {
        releaseCurrentConnection()
        val requestGeneration = generation + 1
        generation = requestGeneration
        Log.i(DiagnosticTags.LINK, "开始请求 NezhaCyber 无线网络，generation=$requestGeneration")
        DiagnosticRecorder.record(DiagnosticTags.LINK, "requestDeviceNetwork generation=$requestGeneration")
        val callback = object : ConnectivityManager.NetworkCallback() {
            override fun onAvailable(network: Network) {
                mainHandler.post {
                    if (generation != requestGeneration) {
                        Log.i(DiagnosticTags.LINK, "忽略过期 onAvailable，generation=$requestGeneration")
                        return@post
                    }
                    val bound = connectivityManager.bindProcessToNetwork(network)
                    Log.i(DiagnosticTags.LINK, "onAvailable，bindProcessToNetwork=$bound")
                    DiagnosticRecorder.record(DiagnosticTags.LINK, "onAvailable bindProcessToNetwork=$bound")
                    if (!bound) {
                        releaseCurrentConnection()
                        publish(WirelessLinkPhase.FAILED)
                        return@post
                    }
                    DeviceSocketFactory.bind(network)
                    boundNetwork = network
                    publish(WirelessLinkPhase.AVAILABLE)
                }
            }

            override fun onLost(network: Network) {
                mainHandler.post {
                    if (generation != requestGeneration) {
                        return@post
                    }
                    Log.i(DiagnosticTags.LINK, "onLost，已绑定网络=${boundNetwork == network}")
                    DiagnosticRecorder.record(DiagnosticTags.LINK, "onLost bound=${boundNetwork == network}")
                    if (boundNetwork == network) {
                        connectivityManager.bindProcessToNetwork(null)
                        DeviceSocketFactory.bind(null)
                        boundNetwork = null
                    }
                    val registeredCallback = networkCallback
                    networkCallback = null
                    generation += 1
                    if (registeredCallback != null) {
                        runCatching { connectivityManager.unregisterNetworkCallback(registeredCallback) }
                    }
                    publish(WirelessLinkPhase.LOST)
                }
            }

            override fun onUnavailable() {
                mainHandler.post {
                    if (generation != requestGeneration) {
                        return@post
                    }
                    Log.w(DiagnosticTags.LINK, "onUnavailable，系统未能完成无线接入")
                    DiagnosticRecorder.record(DiagnosticTags.LINK, "onUnavailable")
                    val registeredCallback = networkCallback
                    networkCallback = null
                    generation += 1
                    if (registeredCallback != null) {
                        runCatching { connectivityManager.unregisterNetworkCallback(registeredCallback) }
                    }
                    if (boundNetwork != null) {
                        connectivityManager.bindProcessToNetwork(null)
                        DeviceSocketFactory.bind(null)
                        boundNetwork = null
                    }
                    publish(WirelessLinkPhase.UNAVAILABLE)
                }
            }
        }
        networkCallback = callback
        val specifier = WifiNetworkSpecifier.Builder()
            .setSsid(DeviceContract.NETWORK_NAME)
            .build()
        val request = NetworkRequest.Builder()
            .addTransportType(NetworkCapabilities.TRANSPORT_WIFI)
            .removeCapability(NetworkCapabilities.NET_CAPABILITY_INTERNET)
            .setNetworkSpecifier(specifier)
            .build()
        try {
            connectivityManager.requestNetwork(request, callback)
            Log.i(DiagnosticTags.LINK, "requestNetwork 已提交")
            DiagnosticRecorder.record(DiagnosticTags.LINK, "requestNetwork submitted")
            publish(WirelessLinkPhase.REQUESTING)
        } catch (exception: SecurityException) {
            Log.e(DiagnosticTags.LINK, "requestNetwork 权限不足", exception)
            DiagnosticRecorder.record(DiagnosticTags.LINK, "requestNetwork SecurityException", exception)
            releaseCurrentConnection()
            publish(WirelessLinkPhase.FAILED)
        } catch (exception: IllegalArgumentException) {
            Log.e(DiagnosticTags.LINK, "requestNetwork 参数无效", exception)
            DiagnosticRecorder.record(DiagnosticTags.LINK, "requestNetwork IllegalArgumentException", exception)
            releaseCurrentConnection()
            publish(WirelessLinkPhase.FAILED)
        }
    }

    fun bindExistingDeviceNetwork(): Boolean {
        val existingNetwork = connectivityManager.allNetworks.firstOrNull { network ->
            val capabilities = connectivityManager.getNetworkCapabilities(network)
                ?: return@firstOrNull false
            if (!capabilities.hasTransport(NetworkCapabilities.TRANSPORT_WIFI)) {
                return@firstOrNull false
            }
            val wifiInfo = capabilities.transportInfo as? WifiInfo
                ?: return@firstOrNull false
            wifiInfo.ssid?.trim('"') == DeviceContract.NETWORK_NAME
        } ?: return false

        releaseCurrentConnection()
        generation += 1
        val bound = connectivityManager.bindProcessToNetwork(existingNetwork)
        Log.i(DiagnosticTags.LINK, "发现已连接的 NezhaCyber，直接绑定=$bound")
        DiagnosticRecorder.record(DiagnosticTags.LINK, "bindExistingDeviceNetwork bound=$bound")
        if (!bound) {
            return false
        }
        DeviceSocketFactory.bind(existingNetwork)
        boundNetwork = existingNetwork
        publish(WirelessLinkPhase.AVAILABLE)
        return true
    }

    fun releaseCurrentConnection() {
        generation += 1
        val registeredCallback = networkCallback
        networkCallback = null
        if (registeredCallback != null) {
            runCatching { connectivityManager.unregisterNetworkCallback(registeredCallback) }
        }
        if (boundNetwork != null) {
            connectivityManager.bindProcessToNetwork(null)
            DeviceSocketFactory.bind(null)
            boundNetwork = null
        }
    }

    private fun publish(phase: WirelessLinkPhase) {
        sequence += 1
        _signal.value = WirelessLinkSignal(sequence = sequence, phase = phase)
    }
}
