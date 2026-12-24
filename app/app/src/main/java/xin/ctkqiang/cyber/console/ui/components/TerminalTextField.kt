package xin.ctkqiang.cyber.console.ui.components

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.ui.graphics.RectangleShape
import androidx.compose.foundation.text.BasicTextField
import androidx.compose.foundation.text.KeyboardActions
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.focus.onFocusChanged
import androidx.compose.ui.graphics.SolidColor
import androidx.compose.ui.platform.LocalFocusManager
import androidx.compose.ui.text.input.ImeAction
import androidx.compose.ui.text.input.KeyboardCapitalization
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.unit.dp
import xin.ctkqiang.cyber.console.ui.theme.ConsolePalette
import xin.ctkqiang.cyber.console.ui.theme.ConsoleTypography

@Composable
fun TerminalTextField(
    label: String,
    value: String,
    onValueChange: (String) -> Unit,
    modifier: Modifier = Modifier,
    placeholder: String = "",
    helperText: String? = null,
    errorText: String? = null,
    enabled: Boolean = true,
) {
    var focused by remember { mutableStateOf(false) }
    val focusManager = LocalFocusManager.current
    val borderColor = when {
        errorText != null -> ConsolePalette.Danger
        focused -> ConsolePalette.Accent
        else -> ConsolePalette.BorderStrong
    }
    val bottomText = errorText ?: helperText
    val bottomColor = if (errorText != null) ConsolePalette.Danger else ConsolePalette.TextMuted

    Column(modifier = modifier) {
        Text(
            text = label,
            style = ConsoleTypography.label,
            color = if (enabled) ConsolePalette.TextSecondary else ConsolePalette.DisabledText,
        )
        Spacer(Modifier.height(6.dp))
        BasicTextField(
            value = value,
            onValueChange = onValueChange,
            enabled = enabled,
            singleLine = true,
            textStyle = ConsoleTypography.field.copy(
                color = if (enabled) ConsolePalette.TextPrimary else ConsolePalette.DisabledText,
            ),
            cursorBrush = SolidColor(ConsolePalette.Accent),
            modifier = Modifier
                .fillMaxWidth()
                .heightIn(min = 48.dp)
                .background(ConsolePalette.Field, RectangleShape)
                .border(1.dp, borderColor, RectangleShape)
                .onFocusChanged { focusState -> focused = focusState.isFocused }
                .padding(horizontal = 12.dp, vertical = 12.dp),
            keyboardOptions = KeyboardOptions(
                capitalization = KeyboardCapitalization.Characters,
                keyboardType = KeyboardType.Ascii,
                imeAction = ImeAction.Done,
            ),
            keyboardActions = KeyboardActions(
                onDone = { focusManager.clearFocus() },
            ),
            decorationBox = { innerTextField ->
                Row(verticalAlignment = Alignment.CenterVertically) {
                    Text(
                        text = ">",
                        style = ConsoleTypography.field,
                        color = if (enabled) ConsolePalette.Accent else ConsolePalette.DisabledText,
                    )
                    Spacer(Modifier.width(8.dp))
                    Box(modifier = Modifier.weight(1f)) {
                        if (value.isEmpty()) {
                            Text(
                                text = placeholder,
                                style = ConsoleTypography.fieldPlaceholder,
                                color = ConsolePalette.TextMuted,
                            )
                        }
                        innerTextField()
                    }
                }
            },
        )
        if (bottomText != null) {
            Spacer(Modifier.height(5.dp))
            Text(
                text = bottomText,
                style = ConsoleTypography.helper,
                color = bottomColor,
            )
        }
    }
}
