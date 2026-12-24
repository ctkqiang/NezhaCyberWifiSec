package xin.ctkqiang.cyber.console.data.network

import android.Manifest
import android.content.Context
import android.content.pm.PackageManager
import android.net.ConnectivityManager
import android.net.Network
import android.net.NetworkCapabilities
import android.net.NetworkRequest
import android.net.wifi.WifiNetworkSpecifier
import android.os.Build
import android.os.Handler
import android.os.Looper
import androidx.core.content.ContextCompat
import xin.ctkqiang.cyber.console.core.constants.DeviceContract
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
            listOf(Manifest.permission.NEARBY_WIFI_DEVICES)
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
        val callback = object : ConnectivityManager.NetworkCallback() {
            override fun onAvailable(network: Network) {
                mainHandler.post {
                    if (generation != requestGeneration) {
                        return@post
                    }
                    val bound = connectivityManager.bindProcessToNetwork(network)
                    if (!bound) {
                        releaseCurrentConnection()
                        publish(WirelessLinkPhase.FAILED)
                        return@post
                    }
                    boundNetwork = network
                    publish(WirelessLinkPhase.AVAILABLE)
                }
            }

            override fun onLost(network: Network) {
                mainHandler.post {
                    if (generation != requestGeneration) {
                        return@post
                    }
                    if (boundNetwork == network) {
                        connectivityManager.bindProcessToNetwork(null)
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
                    val registeredCallback = networkCallback
                    networkCallback = null
                    generation += 1
                    if (registeredCallback != null) {
                        runCatching { connectivityManager.unregisterNetworkCallback(registeredCallback) }
                    }
                    if (boundNetwork != null) {
                        connectivityManager.bindProcessToNetwork(null)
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
            publish(WirelessLinkPhase.REQUESTING)
        } catch (exception: SecurityException) {
            releaseCurrentConnection()
            publish(WirelessLinkPhase.FAILED)
        } catch (exception: IllegalArgumentException) {
            releaseCurrentConnection()
            publish(WirelessLinkPhase.FAILED)
        }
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
            boundNetwork = null
        }
    }

    private fun publish(phase: WirelessLinkPhase) {
        sequence += 1
        _signal.value = WirelessLinkSignal(sequence = sequence, phase = phase)
    }
}
