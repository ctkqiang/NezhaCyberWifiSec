package xin.ctkqiang.cyber.console.data.network

import android.net.Network
import java.net.InetAddress
import java.net.Socket
import javax.net.SocketFactory

object DeviceSocketFactory : SocketFactory() {
    @Volatile
    private var deviceNetwork: Network? = null

    fun bind(network: Network?) {
        deviceNetwork = network
    }

    override fun createSocket(): Socket {
        val network = deviceNetwork
        return if (network == null) Socket() else network.socketFactory.createSocket()
    }

    override fun createSocket(host: String?, port: Int): Socket {
        return createSocket().apply { connect(java.net.InetSocketAddress(host, port)) }
    }

    override fun createSocket(
        host: String?,
        port: Int,
        localHost: InetAddress?,
        localPort: Int,
    ): Socket {
        return createSocket().apply {
            bind(java.net.InetSocketAddress(localHost, localPort))
            connect(java.net.InetSocketAddress(host, port))
        }
    }

    override fun createSocket(host: InetAddress?, port: Int): Socket {
        return createSocket().apply { connect(java.net.InetSocketAddress(host, port)) }
    }

    override fun createSocket(
        address: InetAddress?,
        port: Int,
        localAddress: InetAddress?,
        localPort: Int,
    ): Socket {
        return createSocket().apply {
            bind(java.net.InetSocketAddress(localAddress, localPort))
            connect(java.net.InetSocketAddress(address, port))
        }
    }
}
