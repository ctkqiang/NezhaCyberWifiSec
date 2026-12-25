package xin.ctkqiang.cyber.console.data.network

import xin.ctkqiang.cyber.console.data.model.AccessPoint
import xin.ctkqiang.cyber.console.data.model.BluetoothAttackStatus
import xin.ctkqiang.cyber.console.data.model.BluetoothDevice
import xin.ctkqiang.cyber.console.data.model.BluetoothSnapshot
import xin.ctkqiang.cyber.console.data.model.DeviceAction
import xin.ctkqiang.cyber.console.data.model.DeviceStatus
import org.json.JSONObject

object DeviceResponseParser {
    fun parseStatus(payload: String): DeviceStatus {
        val root = JSONObject(payload)
        return DeviceStatus(
            portalState = root.requiredText("portal"),
            networkName = root.optionalText("ssid"),
            deviceAddress = root.optionalText("ip"),
            channel = root.optInt("channel", 0),
            scanning = root.optBoolean("scanning", false),
            scanCount = root.optInt("scan_count", 0),
            attackActive = root.optBoolean("attack_active", false),
            attackNetworkName = root.optionalText("attack_ssid"),
            attackAccessPointAddress = root.optionalText("attack_bssid").uppercase(),
            attackChannel = root.optInt("attack_channel", 0),
            attackClientAddress = root.optionalText("attack_station").uppercase(),
            attackBroadcast = root.optBoolean("attack_broadcast", true),
            attackSecondsLeft = root.optInt("attack_seconds_left", 0),
            attackFramesSent = root.optInt("attack_frames_sent", 0),
            attackFramesFailed = root.optInt("attack_frames_failed", 0),
            rawDeauthEnabled = root.optBoolean("raw_deauth", false),
            activeTransmissionEnabled = root.optBoolean("active_tx", false),
            indicatorMode = root.optionalText("led_mode"),
            message = root.optionalText("message").trim(),
        )
    }

    fun parseAccessPoints(payload: String): List<AccessPoint> {
        val root = JSONObject(payload)
        val items = root.optJSONArray("aps") ?: return emptyList()
        val accessPoints = ArrayList<AccessPoint>(items.length())
        for (position in 0 until items.length()) {
            val item = items.optJSONObject(position) ?: continue
            val signalStrength = if (item.isNull("rssi")) null else item.optInt("rssi")
            accessPoints.add(
                AccessPoint(
                    index = item.optInt("index", position),
                    networkName = item.optionalText("ssid"),
                    accessPointAddress = item.optionalText("bssid").uppercase(),
                    channel = item.optInt("channel", 0),
                    signalStrengthDbm = signalStrength,
                    secure = item.optBoolean("secure", false),
                ),
            )
        }
        return accessPoints
    }

    fun parseAction(payload: String): DeviceAction {
        val root = JSONObject(payload)
        return DeviceAction(
            succeeded = root.optBoolean("ok", false),
            message = root.optionalText("message").trim(),
        )
    }

    fun parseBluetoothSnapshot(payload: String): BluetoothSnapshot {
        val root = JSONObject(payload)
        val items = root.optJSONArray("devices") ?: return BluetoothSnapshot(
            devices = emptyList(),
            attack = parseBluetoothAttack(root),
        )
        val devices = ArrayList<BluetoothDevice>(items.length())
        for (position in 0 until items.length()) {
            val item = items.optJSONObject(position) ?: continue
            val signalStrength = if (item.isNull("rssi")) null else item.optInt("rssi")
            devices.add(
                BluetoothDevice(
                    address = item.optionalText("address").uppercase(),
                    name = item.optionalText("name").trim(),
                    addressType = item.optInt("address_type", 0),
                    signalStrengthDbm = signalStrength,
                    connectable = item.optBoolean("connectable", true),
                ),
            )
        }
        return BluetoothSnapshot(
            devices = devices,
            attack = parseBluetoothAttack(root),
        )
    }

    private fun parseBluetoothAttack(root: JSONObject): BluetoothAttackStatus {
        return BluetoothAttackStatus(
            active = root.optBoolean("active", false),
            targetAddress = root.optionalText("target_address").uppercase(),
            targetName = root.optionalText("target_name").trim(),
            targetAddressType = root.optInt("target_address_type", 0),
            secondsLeft = root.optInt("seconds_left", 0),
            attempts = root.optInt("attempts", 0),
            connections = root.optInt("connections", 0),
        )
    }

    private fun JSONObject.requiredText(key: String): String {
        if (isNull(key)) {
            throw org.json.JSONException("缺少字段 $key")
        }
        return optString(key, "")
    }

    private fun JSONObject.optionalText(key: String): String {
        return if (isNull(key)) "" else optString(key, "")
    }
}
