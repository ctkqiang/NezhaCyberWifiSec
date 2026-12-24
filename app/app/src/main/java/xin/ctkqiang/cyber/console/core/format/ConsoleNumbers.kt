package xin.ctkqiang.cyber.console.core.format

import java.util.Locale

object ConsoleNumbers {
    fun formatChannel(channel: Int): String {
        return if (channel > 0) channel.toString().padStart(2, '0') else "—"
    }

    fun formatSignalStrength(signalStrengthDbm: Int?): String {
        return signalStrengthDbm?.let { value -> "$value dBm" } ?: "—"
    }

    fun formatCountdown(seconds: Int): String {
        val safeSeconds = seconds.coerceAtLeast(0)
        return String.format(Locale.ROOT, "%02d:%02d", safeSeconds / 60, safeSeconds % 60)
    }

    fun formatLineNumber(sequence: Long): String = sequence.toString().padStart(4, '0')

    fun formatAccessPointNumber(index: Int): String = (index + 1).toString().padStart(2, '0')

}
