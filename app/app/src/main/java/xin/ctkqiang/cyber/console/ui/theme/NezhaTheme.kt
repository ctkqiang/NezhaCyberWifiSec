package xin.ctkqiang.cyber.console.ui.theme

import androidx.compose.material3.LocalTextStyle
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.darkColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.runtime.CompositionLocalProvider

private val ConsoleColorScheme = darkColorScheme(
    primary = ConsolePalette.Accent,
    onPrimary = ConsolePalette.AccentInk,
    primaryContainer = ConsolePalette.AccentSurface,
    onPrimaryContainer = ConsolePalette.Accent,
    secondary = ConsolePalette.Warning,
    onSecondary = ConsolePalette.AccentInk,
    background = ConsolePalette.Background,
    onBackground = ConsolePalette.TextPrimary,
    surface = ConsolePalette.Surface,
    onSurface = ConsolePalette.TextPrimary,
    surfaceVariant = ConsolePalette.SurfaceRaised,
    onSurfaceVariant = ConsolePalette.TextSecondary,
    outline = ConsolePalette.BorderStrong,
    error = ConsolePalette.Danger,
    onError = ConsolePalette.AccentInk,
)

@Composable
fun NezhaCyberTheme(content: @Composable () -> Unit) {
    MaterialTheme(colorScheme = ConsoleColorScheme) {
        CompositionLocalProvider(LocalTextStyle provides ConsoleTypography.body) {
            content()
        }
    }
}
