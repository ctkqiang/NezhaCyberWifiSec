package com.nezha.cyber.console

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
import com.nezha.cyber.console.ui.console.ConsoleEvent
import com.nezha.cyber.console.ui.console.ConsoleScreen
import com.nezha.cyber.console.ui.console.ConsoleViewModel
import com.nezha.cyber.console.ui.theme.NezhaCyberTheme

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
                ConsoleScreen(viewModel = consoleViewModel)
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
}
