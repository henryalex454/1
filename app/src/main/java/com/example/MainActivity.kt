package com.example

import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.padding
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.Dashboard
import androidx.compose.material.icons.filled.Science
import androidx.compose.material.icons.filled.Terminal
import androidx.compose.material.icons.filled.Videocam
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Modifier
import androidx.lifecycle.viewmodel.compose.viewModel
import com.example.ui.*
import com.example.ui.theme.MyApplicationTheme

class MainActivity : ComponentActivity() {
  override fun onCreate(savedInstanceState: Bundle?) {
    super.onCreate(savedInstanceState)
    enableEdgeToEdge()
    setContent {
      MyApplicationTheme {
        val viewModel: ReconViewModel = viewModel()
        var currentTab by remember { mutableStateOf(0) }

        Scaffold(
          modifier = Modifier.fillMaxSize(),
          bottomBar = {
            NavigationBar {
              NavigationBarItem(
                selected = currentTab == 0,
                onClick = { currentTab = 0 },
                icon = { Icon(Icons.Default.Dashboard, contentDescription = "Dashboard") },
                label = { Text("Spec Tracker") }
              )
              NavigationBarItem(
                selected = currentTab == 1,
                onClick = { currentTab = 1 },
                icon = { Icon(Icons.Default.Science, contentDescription = "Lab") },
                label = { Text("CV Laboratory") }
              )
              NavigationBarItem(
                selected = currentTab == 3,
                onClick = { currentTab = 3 },
                icon = { Icon(Icons.Default.Videocam, contentDescription = "Recon Test") },
                label = { Text("Recon Test") }
              )
              NavigationBarItem(
                selected = currentTab == 2,
                onClick = { currentTab = 2 },
                icon = { Icon(Icons.Default.Terminal, contentDescription = "AI Terminal") },
                label = { Text("AI Terminal") }
              )
            }
          }
        ) { innerPadding ->
          Surface(
            modifier = Modifier
              .fillMaxSize()
              .padding(innerPadding),
            color = MaterialTheme.colorScheme.background
          ) {
            when (currentTab) {
              0 -> DashboardTab(viewModel = viewModel, onNavigateToChat = { currentTab = 2 })
              1 -> LabTab(viewModel = viewModel)
              2 -> ChatTab(viewModel = viewModel)
              3 -> com.example.camera.CameraXPipelineScreen()
            }
          }
        }
      }
    }
  }
}

