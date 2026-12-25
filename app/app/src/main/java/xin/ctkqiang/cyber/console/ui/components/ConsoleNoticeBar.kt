package xin.ctkqiang.cyber.console.ui.components

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import xin.ctkqiang.cyber.console.core.constants.ConsoleText
import xin.ctkqiang.cyber.console.ui.console.ConsoleNotice
import xin.ctkqiang.cyber.console.ui.theme.ConsolePalette
import xin.ctkqiang.cyber.console.ui.theme.ConsoleTone
import xin.ctkqiang.cyber.console.ui.theme.ConsoleTypography

@Composable
fun ConsoleNoticeBar(
    notice: ConsoleNotice,
    modifier: Modifier = Modifier,
) {
    val foreground = noticeForeground(notice.tone)
    val background = noticeBackground(notice.tone)
    val border = noticeBorder(notice.tone)
    val shape = RoundedCornerShape(16.dp)
    Row(
        modifier = modifier
            .fillMaxWidth()
            .background(background, shape)
            .border(1.dp, border, shape)
            .padding(horizontal = 14.dp, vertical = 12.dp),
        verticalAlignment = Alignment.Top,
    ) {
        Box(
            modifier = Modifier
                .padding(top = 6.dp)
                .size(7.dp)
                .background(foreground, RoundedCornerShape(50)),
        )
        Spacer(Modifier.width(10.dp))
        Text(
            text = notice.message,
            style = ConsoleTypography.notice,
            color = if (notice.tone == ConsoleTone.NEUTRAL) ConsolePalette.TextPrimary else foreground,
            modifier = Modifier.weight(1f),
        )
        Spacer(Modifier.width(10.dp))
        Text(
            text = noticeLabel(notice.tone),
            style = ConsoleTypography.badge,
            color = foreground,
        )
    }
}

private fun noticeLabel(tone: ConsoleTone): String {
    return when (tone) {
        ConsoleTone.NEUTRAL -> ConsoleText.NOTICE_INFO_LABEL
        ConsoleTone.ACCENT -> ConsoleText.NOTICE_SUCCESS_LABEL
        ConsoleTone.WARNING -> ConsoleText.NOTICE_WARNING_LABEL
        ConsoleTone.DANGER -> ConsoleText.NOTICE_ERROR_LABEL
    }
}

private fun noticeForeground(tone: ConsoleTone): Color {
    return when (tone) {
        ConsoleTone.NEUTRAL -> ConsolePalette.TextSecondary
        ConsoleTone.ACCENT -> ConsolePalette.Accent
        ConsoleTone.WARNING -> ConsolePalette.Warning
        ConsoleTone.DANGER -> ConsolePalette.Danger
    }
}

private fun noticeBackground(tone: ConsoleTone): Color {
    return when (tone) {
        ConsoleTone.NEUTRAL -> ConsolePalette.Surface
        ConsoleTone.ACCENT -> ConsolePalette.AccentSurface
        ConsoleTone.WARNING -> ConsolePalette.WarningSurface
        ConsoleTone.DANGER -> ConsolePalette.DangerSurface
    }
}

private fun noticeBorder(tone: ConsoleTone): Color {
    return when (tone) {
        ConsoleTone.NEUTRAL -> ConsolePalette.BorderStrong
        ConsoleTone.ACCENT -> ConsolePalette.AccentDim
        ConsoleTone.WARNING -> ConsolePalette.WarningBorder
        ConsoleTone.DANGER -> ConsolePalette.DangerBorder
    }
}
