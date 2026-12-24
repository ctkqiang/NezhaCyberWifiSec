package xin.ctkqiang.cyber.console.core.format

object LogLineClassifier {
    private val escapeSequencePattern = Regex("\u001B\\[[0-9;]*m")
    private val severityPattern = Regex("""^\s*([EWIDV])(?=\s|\()""")

    fun classify(line: String): LogSeverity {
        val plainLine = escapeSequencePattern.replace(line, "")
        return when (severityPattern.find(plainLine)?.groupValues?.get(1)) {
            "E" -> LogSeverity.ERROR
            "W" -> LogSeverity.WARNING
            "I" -> LogSeverity.INFO
            "D", "V" -> LogSeverity.DEBUG
            else -> LogSeverity.NORMAL
        }
    }
}
