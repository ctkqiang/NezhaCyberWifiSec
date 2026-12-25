package xin.ctkqiang.cyber.console.ui.console

import xin.ctkqiang.cyber.console.core.constants.ConsoleText
import xin.ctkqiang.cyber.console.ui.theme.ConsolePalette
import xin.ctkqiang.cyber.console.ui.theme.ConsoleTone
import androidx.compose.ui.graphics.Color

fun connectionPhaseLabel(phase: ConnectionPhase): String {
    return when (phase) {
        ConnectionPhase.PROBING -> ConsoleText.LINK_BADGE_PROBING
        ConnectionPhase.AWAITING_PERMISSION -> ConsoleText.LINK_BADGE_PERMISSION
        ConnectionPhase.PERMISSION_DENIED -> ConsoleText.LINK_BADGE_PERMISSION_DENIED
        ConnectionPhase.CONNECTING -> ConsoleText.LINK_BADGE_CONNECTING
        ConnectionPhase.ONLINE -> ConsoleText.LINK_BADGE_ONLINE
        ConnectionPhase.RECOVERING -> ConsoleText.LINK_BADGE_RECOVERING
        ConnectionPhase.RESTARTING -> ConsoleText.LINK_BADGE_RESTARTING
        ConnectionPhase.UNAVAILABLE -> ConsoleText.LINK_BADGE_UNAVAILABLE
        ConnectionPhase.BOOTLOADER -> ConsoleText.LINK_BADGE_BOOTLOADER
    }
}

fun connectionPhaseTone(phase: ConnectionPhase): ConsoleTone {
    return when (phase) {
        ConnectionPhase.ONLINE -> ConsoleTone.ACCENT
        ConnectionPhase.PERMISSION_DENIED, ConnectionPhase.UNAVAILABLE, ConnectionPhase.BOOTLOADER -> ConsoleTone.DANGER
        ConnectionPhase.PROBING,
        ConnectionPhase.AWAITING_PERMISSION,
        ConnectionPhase.CONNECTING,
        ConnectionPhase.RECOVERING,
        ConnectionPhase.RESTARTING,
        -> ConsoleTone.WARNING
    }
}

fun connectionNoteColor(phase: ConnectionPhase): Color {
    return when (phase) {
        ConnectionPhase.ONLINE -> ConsolePalette.Accent
        ConnectionPhase.PERMISSION_DENIED, ConnectionPhase.UNAVAILABLE, ConnectionPhase.BOOTLOADER -> ConsolePalette.Danger
        else -> ConsolePalette.Warning
    }
}

fun connectionAllowsRetry(phase: ConnectionPhase): Boolean {
    return phase == ConnectionPhase.CONNECTING ||
        phase == ConnectionPhase.RECOVERING ||
        phase == ConnectionPhase.RESTARTING ||
        phase == ConnectionPhase.UNAVAILABLE ||
        phase == ConnectionPhase.BOOTLOADER ||
        phase == ConnectionPhase.PERMISSION_DENIED
}
