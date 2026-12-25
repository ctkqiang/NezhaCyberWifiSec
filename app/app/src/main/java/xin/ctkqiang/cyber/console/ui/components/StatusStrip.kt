package xin.ctkqiang.cyber.console.ui.components

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.IntrinsicSize
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import xin.ctkqiang.cyber.console.core.constants.ConsoleText
import xin.ctkqiang.cyber.console.ui.theme.ConsolePalette
import xin.ctkqiang.cyber.console.ui.theme.ConsoleTypography

@Composable
fun StatusStrip(
    networkName: String,
    deviceAddress: String,
    channelText: String,
    modifier: Modifier = Modifier,
) {
    BoxWithConstraints(
        modifier = modifier
            .fillMaxWidth()
            .background(ConsolePalette.SurfaceRaised, RoundedCornerShape(16.dp))
            .border(1.dp, ConsolePalette.Border, RoundedCornerShape(16.dp)),
    ) {
        if (maxWidth >= 280.dp) {
            Row(modifier = Modifier.height(IntrinsicSize.Min)) {
                StatusCell(
                    label = ConsoleText.NETWORK_NAME,
                    value = networkName,
                    modifier = Modifier.weight(1.2f),
                )
                VerticalRule()
                StatusCell(
                    label = ConsoleText.DEVICE_ADDRESS,
                    value = deviceAddress,
                    modifier = Modifier.weight(1.25f),
                )
                VerticalRule()
                StatusCell(
                    label = ConsoleText.CURRENT_CHANNEL,
                    value = channelText,
                    modifier = Modifier.weight(0.65f),
                )
            }
        } else {
            Column(modifier = Modifier.fillMaxWidth()) {
                StatusCell(
                    label = ConsoleText.NETWORK_NAME,
                    value = networkName,
                    modifier = Modifier.fillMaxWidth(),
                )
                Box(
                    modifier = Modifier
                        .fillMaxWidth()
                        .height(1.dp)
                        .background(ConsolePalette.Border),
                )
                Row(modifier = Modifier.height(IntrinsicSize.Min)) {
                    StatusCell(
                        label = ConsoleText.DEVICE_ADDRESS,
                        value = deviceAddress,
                        modifier = Modifier.weight(1.6f),
                    )
                    VerticalRule()
                    StatusCell(
                        label = ConsoleText.CURRENT_CHANNEL,
                        value = channelText,
                        modifier = Modifier.weight(0.55f),
                    )
                }
            }
        }
    }
}

@Composable
private fun StatusCell(
    label: String,
    value: String,
    modifier: Modifier = Modifier,
) {
    Column(
        modifier = modifier.padding(horizontal = 10.dp, vertical = 8.dp),
    ) {
        Text(
            text = label,
            style = ConsoleTypography.label,
            color = ConsolePalette.TextMuted,
            maxLines = 1,
        )
        Spacer(Modifier.height(3.dp))
        Text(
            text = value,
            style = ConsoleTypography.valueStrong,
            color = ConsolePalette.TextPrimary,
            maxLines = 1,
            overflow = TextOverflow.Ellipsis,
        )
    }
}

@Composable
private fun VerticalRule() {
    Box(
        modifier = Modifier
            .width(1.dp)
            .fillMaxHeight()
            .background(ConsolePalette.Border),
    )
}
