package xin.ctkqiang.cyber.console.core.format

import java.util.Locale

object HardwareAddressValidator {
    private val addressPattern = Regex("^([0-9A-Fa-f]{2}:){5}[0-9A-Fa-f]{2}$")

    fun sanitizeInput(value: String): String {
        return value
            .replace('-', ':')
            .uppercase(Locale.ROOT)
            .filter { character -> character.isDigit() || character in 'A'..'F' || character == ':' }
            .take(17)
    }

    fun isValidAddress(value: String): Boolean = addressPattern.matches(value.trim())
}
