package xin.ctkqiang.cyber.console.core.diagnostics

import android.content.Context
import xin.ctkqiang.cyber.console.core.constants.DiagnosticTags
import java.io.File

object DiagnosticRecorder {
    private val fileLock = Any()
    private var diagnosticFile: File? = null

    fun initialize(context: Context) {
        synchronized(fileLock) {
            val target = File(context.filesDir, DiagnosticTags.FILE_NAME)
            runCatching { target.writeText("") }
            diagnosticFile = target
        }
    }

    fun record(tag: String, message: String, throwable: Throwable? = null) {
        val target = diagnosticFile ?: return
        val detail = if (throwable == null) "" else "\n${throwable.stackTraceToString()}"
        val line = "${System.currentTimeMillis()} [$tag] $message$detail\n"

        synchronized(fileLock) {
            runCatching { target.appendText(line) }
        }
    }
}
