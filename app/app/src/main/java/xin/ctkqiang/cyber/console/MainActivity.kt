package xin.ctkqiang.cyber.console

import android.content.Intent
import android.net.Uri
import android.os.Bundle
import android.provider.Settings
import androidx.activity.ComponentActivity
import androidx.activity.SystemBarStyle
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.activity.result.contract.ActivityResultContracts
import androidx.activity.viewModels
import androidx.compose.runtime.LaunchedEffect
import xin.ctkqiang.cyber.console.ui.console.ConsoleEvent
import xin.ctkqiang.cyber.console.ui.console.ConsoleScreen
import xin.ctkqiang.cyber.console.ui.console.ConsoleViewModel
import xin.ctkqiang.cyber.console.ui.theme.NezhaCyberTheme

class MainActivity : ComponentActivity() {
    private val consoleViewModel: ConsoleViewModel by viewModels()
    private val permissionLauncher = registerForActivityResult(
        ActivityResultContracts.RequestMultiplePermissions(),
    ) { result ->
        val granted = result.isNotEmpty() && result.values.all { isGranted -> isGranted }
        consoleViewModel.onPermissionResult(granted)
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        enableEdgeToEdge(
            statusBarStyle = SystemBarStyle.dark(android.graphics.Color.TRANSPARENT),
            navigationBarStyle = SystemBarStyle.dark(android.graphics.Color.TRANSPARENT),
        )
        setContent {
            NezhaCyberTheme {
                ConsoleScreen(
                    viewModel = consoleViewModel,
                    initialTabIndex = intent?.getIntExtra(EXTRA_INITIAL_TAB, 0) ?: 0,
                )
                LaunchedEffect(Unit) {
                    consoleViewModel.events.collect { event ->
                        when (event) {
                            is ConsoleEvent.RequestWifiPermission -> {
                                permissionLauncher.launch(event.permissionNames.toTypedArray())
                            }
                            ConsoleEvent.OpenApplicationSettings -> openApplicationSettings()
                        }
                    }
                }
            }
        }
    }

    override fun onResume() {
        super.onResume()
        consoleViewModel.onHostResumed()
    }

    private fun openApplicationSettings() {
        val intent = Intent(
            Settings.ACTION_APPLICATION_DETAILS_SETTINGS,
            Uri.fromParts("package", packageName, null),
        )
        startActivity(intent)
    }

    private companion object {
        const val EXTRA_INITIAL_TAB = "initialTab"
    }
}
