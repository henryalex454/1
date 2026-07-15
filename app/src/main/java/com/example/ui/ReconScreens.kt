package com.example.ui

import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.lazy.rememberLazyListState
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.text.KeyboardActions
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.foundation.verticalScroll
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.*
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.LocalSoftwareKeyboardController
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.input.ImeAction
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.example.cv.Triangle
import com.example.cv.Voxel
import kotlinx.coroutines.launch
import kotlin.math.max
import kotlin.math.min

// --- Sealed Markdown Classes for Assistant Rendering ---
sealed class MarkdownBlock {
    data class Header(val text: String, val level: Int) : MarkdownBlock()
    data class ListItem(val text: String) : MarkdownBlock()
    data class Code(val code: String) : MarkdownBlock()
    data class Paragraph(val text: String) : MarkdownBlock()
}

@Composable
fun MarkdownBlockRenderer(text: String, modifier: Modifier = Modifier) {
    val blocks = remember(text) {
        val list = mutableListOf<MarkdownBlock>()
        val lines = text.split("\n")
        var currentCodeBlock = mutableListOf<String>()
        var isInsideCode = false

        for (line in lines) {
            if (line.trim().startsWith("```")) {
                if (isInsideCode) {
                    list.add(MarkdownBlock.Code(currentCodeBlock.joinToString("\n")))
                    currentCodeBlock = mutableListOf()
                    isInsideCode = false
                } else {
                    isInsideCode = true
                }
            } else if (isInsideCode) {
                currentCodeBlock.add(line)
            } else {
                val trimmed = line.trim()
                when {
                    trimmed.startsWith("# ") -> list.add(MarkdownBlock.Header(trimmed.removePrefix("# "), 1))
                    trimmed.startsWith("## ") -> list.add(MarkdownBlock.Header(trimmed.removePrefix("## "), 2))
                    trimmed.startsWith("### ") -> list.add(MarkdownBlock.Header(trimmed.removePrefix("### "), 3))
                    trimmed.startsWith("- ") -> list.add(MarkdownBlock.ListItem(trimmed.removePrefix("- ")))
                    trimmed.startsWith("* ") -> list.add(MarkdownBlock.ListItem(trimmed.removePrefix("* ")))
                    trimmed.isNotEmpty() -> list.add(MarkdownBlock.Paragraph(line))
                }
            }
        }
        if (isInsideCode && currentCodeBlock.isNotEmpty()) {
            list.add(MarkdownBlock.Code(currentCodeBlock.joinToString("\n")))
        }
        list
    }

    Column(modifier = modifier) {
        for (block in blocks) {
            when (block) {
                is MarkdownBlock.Header -> {
                    val style = when (block.level) {
                        1 -> MaterialTheme.typography.titleLarge
                        2 -> MaterialTheme.typography.titleMedium
                        else -> MaterialTheme.typography.titleSmall
                    }
                    Text(
                        text = block.text,
                        style = style.copy(fontWeight = FontWeight.Bold),
                        color = MaterialTheme.colorScheme.primary,
                        modifier = Modifier.padding(top = 12.dp, bottom = 4.dp)
                    )
                }
                is MarkdownBlock.ListItem -> {
                    Row(modifier = Modifier.padding(start = 8.dp, top = 2.dp, bottom = 2.dp)) {
                        Text("• ", style = MaterialTheme.typography.bodyMedium, color = MaterialTheme.colorScheme.primary)
                        Text(text = block.text, style = MaterialTheme.typography.bodyMedium)
                    }
                }
                is MarkdownBlock.Code -> {
                    Surface(
                        modifier = Modifier
                            .fillMaxWidth()
                            .padding(vertical = 6.dp),
                        color = MaterialTheme.colorScheme.surfaceVariant,
                        shape = RoundedCornerShape(8.dp),
                        border = BorderStroke(1.dp, MaterialTheme.colorScheme.outlineVariant)
                    ) {
                        Text(
                            text = block.code,
                            style = MaterialTheme.typography.bodySmall.copy(fontFamily = FontFamily.Monospace),
                            modifier = Modifier
                                .padding(12.dp)
                                .horizontalScroll(rememberScrollState()),
                            color = MaterialTheme.colorScheme.onSurfaceVariant
                        )
                    }
                }
                is MarkdownBlock.Paragraph -> {
                    Text(
                        text = block.text,
                        style = MaterialTheme.typography.bodyMedium,
                        modifier = Modifier.padding(vertical = 4.dp),
                        lineHeight = 20.sp
                    )
                }
            }
        }
    }
}

@Composable
fun DashboardTab(
    viewModel: ReconViewModel,
    onNavigateToChat: () -> Unit
) {
    var searchQuery by remember { mutableStateOf("") }
    val filteredPhases = remember(searchQuery) {
        if (searchQuery.isBlank()) {
            viewModel.specPhases
        } else {
            viewModel.specPhases.filter {
                it.title.contains(searchQuery, ignoreCase = true) ||
                        it.description.contains(searchQuery, ignoreCase = true) ||
                        it.id.contains(searchQuery, ignoreCase = true)
            }
        }
    }

    Row(
        modifier = Modifier
            .fillMaxSize()
            .padding(16.dp),
        horizontalArrangement = Arrangement.spacedBy(16.dp)
    ) {
        // --- Left Side: Phase List ---
        Column(
            modifier = Modifier
                .weight(1.2f)
                .fillMaxHeight(),
            verticalArrangement = Arrangement.spacedBy(12.dp)
        ) {
            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.SpaceBetween,
                verticalAlignment = Alignment.CenterVertically
            ) {
                Text(
                    text = "Mobile3DRecon Spec Phases",
                    style = MaterialTheme.typography.titleLarge.copy(fontWeight = FontWeight.Bold),
                    color = MaterialTheme.colorScheme.onBackground
                )

                val engineLoaded = com.example.cv.NativeRecon.isEngineLoaded()
                val engineText = if (engineLoaded) {
                    try {
                        com.example.cv.NativeRecon.getEngineVersion()
                    } catch (e: Throwable) {
                        "Engine Loaded (JNI Call Fail)"
                    }
                } else {
                    "NDK Engine: Not Loaded"
                }

                Surface(
                    color = if (engineLoaded) Color(0xFFE8F5E9) else Color(0xFFFFEBEE),
                    contentColor = if (engineLoaded) Color(0xFF2E7D32) else Color(0xFFC62828),
                    shape = RoundedCornerShape(8.dp),
                    border = BorderStroke(1.dp, if (engineLoaded) Color(0xFFA5D6A7) else Color(0xFFEF9A9A))
                ) {
                    Row(
                        modifier = Modifier.padding(horizontal = 8.dp, vertical = 4.dp),
                        verticalAlignment = Alignment.CenterVertically,
                        horizontalArrangement = Arrangement.spacedBy(4.dp)
                    ) {
                        Icon(
                            imageVector = if (engineLoaded) Icons.Default.CheckCircle else Icons.Default.Warning,
                            contentDescription = "Engine status icon",
                            modifier = Modifier.size(12.dp)
                        )
                        Text(
                            text = engineText,
                            style = MaterialTheme.typography.labelSmall.copy(fontWeight = FontWeight.Bold, fontFamily = FontFamily.Monospace)
                        )
                    }
                }
            }

            OutlinedTextField(
                value = searchQuery,
                onValueChange = { searchQuery = it },
                label = { Text("Search system spec phases...") },
                leadingIcon = { Icon(Icons.Default.Search, contentDescription = "Search") },
                modifier = Modifier.fillMaxWidth(),
                singleLine = true,
                shape = RoundedCornerShape(12.dp)
            )

            LazyColumn(
                modifier = Modifier.weight(1f),
                verticalArrangement = Arrangement.spacedBy(8.dp)
            ) {
                items(filteredPhases) { phase ->
                    val isSelected = viewModel.selectedPhase.id == phase.id
                    val cardBg = if (isSelected) {
                        MaterialTheme.colorScheme.primaryContainer
                    } else {
                        MaterialTheme.colorScheme.surface
                    }
                    val borderStroke = if (isSelected) {
                        BorderStroke(1.5.dp, MaterialTheme.colorScheme.primary)
                    } else {
                        BorderStroke(1.dp, MaterialTheme.colorScheme.outlineVariant)
                    }

                    Card(
                        modifier = Modifier
                            .fillMaxWidth()
                            .clickable { viewModel.selectedPhase = phase },
                        shape = RoundedCornerShape(12.dp),
                        colors = CardDefaults.cardColors(containerColor = cardBg),
                        border = borderStroke
                    ) {
                        Column(
                            modifier = Modifier.padding(12.dp),
                            verticalArrangement = Arrangement.spacedBy(4.dp)
                        ) {
                            Row(
                                modifier = Modifier.fillMaxWidth(),
                                horizontalArrangement = Arrangement.SpaceBetween,
                                verticalAlignment = Alignment.CenterVertically
                            ) {
                                Text(
                                    text = phase.id,
                                    style = MaterialTheme.typography.labelSmall.copy(fontWeight = FontWeight.Bold),
                                    color = MaterialTheme.colorScheme.secondary
                                )

                                Surface(
                                    color = when (phase.status) {
                                        "Complete" -> Color(0xFFE2F3E5)
                                        "In Progress" -> Color(0xFFFFF4EC)
                                        else -> Color(0xFFF0F0F0)
                                    },
                                    contentColor = when (phase.status) {
                                        "Complete" -> Color(0xFF2E7D32)
                                        "In Progress" -> Color(0xFFE65100)
                                        else -> Color(0xFF616161)
                                    },
                                    shape = RoundedCornerShape(8.dp)
                                ) {
                                    Text(
                                        text = phase.status,
                                        style = MaterialTheme.typography.labelSmall.copy(fontWeight = FontWeight.Bold),
                                        modifier = Modifier.padding(horizontal = 8.dp, vertical = 2.dp)
                                    )
                                }
                            }

                            Text(
                                text = phase.title,
                                style = MaterialTheme.typography.titleMedium.copy(fontWeight = FontWeight.Bold),
                                color = MaterialTheme.colorScheme.onSurface
                            )

                            Text(
                                text = phase.description,
                                style = MaterialTheme.typography.bodySmall,
                                maxLines = 2,
                                color = MaterialTheme.colorScheme.onSurfaceVariant
                            )
                        }
                    }
                }
            }
        }

        // --- Right Side: Detailed Phase Panel ---
        Card(
            modifier = Modifier
                .weight(1f)
                .fillMaxHeight(),
            shape = RoundedCornerShape(16.dp),
            colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surfaceVariant.copy(alpha = 0.5f)),
            border = BorderStroke(1.dp, MaterialTheme.colorScheme.outlineVariant)
        ) {
            val selected = viewModel.selectedPhase
            Column(
                modifier = Modifier
                    .padding(16.dp)
                    .verticalScroll(rememberScrollState()),
                verticalArrangement = Arrangement.spacedBy(16.dp)
            ) {
                Row(
                    modifier = Modifier.fillMaxWidth(),
                    horizontalArrangement = Arrangement.SpaceBetween,
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    Text(
                        text = selected.id,
                        style = MaterialTheme.typography.headlineSmall.copy(fontWeight = FontWeight.Bold),
                        color = MaterialTheme.colorScheme.primary
                    )

                    Icon(
                        imageVector = when (selected.status) {
                            "Complete" -> Icons.Default.CheckCircle
                            "In Progress" -> Icons.Default.Refresh
                            else -> Icons.Default.Lock
                        },
                        contentDescription = "Status Icon",
                        tint = when (selected.status) {
                            "Complete" -> Color(0xFF2E7D32)
                            "In Progress" -> Color(0xFFE65100)
                            else -> Color(0xFF757575)
                        },
                        modifier = Modifier.size(32.dp)
                    )
                }

                Text(
                    text = selected.title,
                    style = MaterialTheme.typography.titleLarge.copy(fontWeight = FontWeight.Bold)
                )

                Text(
                    text = selected.description,
                    style = MaterialTheme.typography.bodyMedium,
                    lineHeight = 22.sp
                )

                Divider()

                Text(
                    text = "Key Engineering Deliverables",
                    style = MaterialTheme.typography.titleSmall.copy(fontWeight = FontWeight.Bold),
                    color = MaterialTheme.colorScheme.secondary
                )

                selected.keyObjectives.forEach { objective ->
                    Row(
                        modifier = Modifier.fillMaxWidth(),
                        horizontalArrangement = Arrangement.spacedBy(8.dp),
                        verticalAlignment = Alignment.CenterVertically
                    ) {
                        Icon(
                            imageVector = Icons.Default.PlayArrow,
                            contentDescription = "Bullet",
                            tint = MaterialTheme.colorScheme.primary,
                            modifier = Modifier.size(16.dp)
                        )
                        Text(
                            text = objective,
                            style = MaterialTheme.typography.bodyMedium
                        )
                    }
                }

                Spacer(modifier = Modifier.weight(1f))

                Button(
                    onClick = {
                        viewModel.askAboutPhase(selected)
                        onNavigateToChat()
                    },
                    modifier = Modifier.fillMaxWidth(),
                    shape = RoundedCornerShape(12.dp)
                ) {
                    Icon(Icons.Default.Terminal, contentDescription = "Terminal")
                    Spacer(modifier = Modifier.width(8.dp))
                    Text("Deep-dive with High-Thinking AI")
                }
            }
        }
    }
}

@Composable
fun LabTab(viewModel: ReconViewModel) {
    var activeLabTab by remember { mutableStateOf(0) }
    val tabs = listOf("Census Transform", "Semi-Global Matching", "TSDF Ray-Fusion", "Marching Cubes")

    Column(
        modifier = Modifier
            .fillMaxSize()
            .padding(16.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp)
    ) {
        ScrollableTabRow(
            selectedTabIndex = activeLabTab,
            edgePadding = 0.dp,
            containerColor = Color.Transparent,
            divider = {}
        ) {
            tabs.forEachIndexed { index, title ->
                Tab(
                    selected = activeLabTab == index,
                    onClick = { activeLabTab = index },
                    text = { Text(title, fontWeight = FontWeight.Bold) }
                )
            }
        }

        Surface(
            modifier = Modifier
                .weight(1f)
                .fillMaxWidth(),
            color = MaterialTheme.colorScheme.surface,
            shape = RoundedCornerShape(16.dp),
            border = BorderStroke(1.dp, MaterialTheme.colorScheme.outlineVariant)
        ) {
            when (activeLabTab) {
                0 -> CensusLabView(viewModel)
                1 -> SgmLabView(viewModel)
                2 -> TsdfLabView(viewModel)
                3 -> MarchingCubesLabView(viewModel)
            }
        }
    }
}

@Composable
fun CensusLabView(viewModel: ReconViewModel) {
    Column(
        modifier = Modifier
            .fillMaxSize()
            .padding(16.dp)
            .verticalScroll(rememberScrollState()),
        verticalArrangement = Arrangement.spacedBy(16.dp)
    ) {
        Text(
            text = "Census Transform and Hamming Distance Visualizer",
            style = MaterialTheme.typography.titleMedium.copy(fontWeight = FontWeight.Bold)
        )
        Text(
            text = "Edit pixel values in the grids below. The center pixel is compared with its 8 neighbors. If a neighbor value is greater or equal to the center, that bit is 1, otherwise 0.",
            style = MaterialTheme.typography.bodySmall,
            color = MaterialTheme.colorScheme.onSurfaceVariant
        )

        Row(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.spacedBy(16.dp)
        ) {
            // Left patch
            Column(
                modifier = Modifier.weight(1f),
                horizontalAlignment = Alignment.CenterHorizontally,
                verticalArrangement = Arrangement.spacedBy(8.dp)
            ) {
                Text("Left Image Patch (3x3)", fontWeight = FontWeight.Bold, style = MaterialTheme.typography.bodyMedium)
                CensusGrid(grid = viewModel.censusGridLeft) { r, c, valUpdate ->
                    viewModel.updateCensusPixel(isLeft = true, r, c, valUpdate)
                }
                Text(
                    text = "Bit-Vector: ${com.example.cv.CensusTransform.toBinaryString8Bit(viewModel.censusResultLeft)}",
                    fontFamily = FontFamily.Monospace,
                    style = MaterialTheme.typography.bodySmall,
                    fontWeight = FontWeight.Bold,
                    color = MaterialTheme.colorScheme.primary
                )
            }

            // Right patch
            Column(
                modifier = Modifier.weight(1f),
                horizontalAlignment = Alignment.CenterHorizontally,
                verticalArrangement = Arrangement.spacedBy(8.dp)
            ) {
                Text("Right Image Patch (3x3)", fontWeight = FontWeight.Bold, style = MaterialTheme.typography.bodyMedium)
                CensusGrid(grid = viewModel.censusGridRight) { r, c, valUpdate ->
                    viewModel.updateCensusPixel(isLeft = false, r, c, valUpdate)
                }
                Text(
                    text = "Bit-Vector: ${com.example.cv.CensusTransform.toBinaryString8Bit(viewModel.censusResultRight)}",
                    fontFamily = FontFamily.Monospace,
                    style = MaterialTheme.typography.bodySmall,
                    fontWeight = FontWeight.Bold,
                    color = MaterialTheme.colorScheme.primary
                )
            }
        }

        Card(
            modifier = Modifier.fillMaxWidth(),
            colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.primaryContainer)
        ) {
            Row(
                modifier = Modifier
                    .fillMaxWidth()
                    .padding(16.dp),
                horizontalArrangement = Arrangement.SpaceBetween,
                verticalAlignment = Alignment.CenterVertically
            ) {
                Column(verticalArrangement = Arrangement.spacedBy(4.dp)) {
                    Text("Calculated Hamming Distance", fontWeight = FontWeight.Bold, style = MaterialTheme.typography.titleMedium, color = MaterialTheme.colorScheme.onPrimaryContainer)
                    Text("Counts the number of differing bits between the two census descriptors.", style = MaterialTheme.typography.bodySmall, color = MaterialTheme.colorScheme.onPrimaryContainer.copy(alpha = 0.8f))
                }

                Text(
                    text = "${viewModel.censusHammingDistance} bits",
                    style = MaterialTheme.typography.headlineLarge.copy(fontWeight = FontWeight.Bold),
                    color = MaterialTheme.colorScheme.primary
                )
            }
        }
    }
}

@Composable
fun CensusGrid(grid: Array<IntArray>, onValueChange: (Int, Int, Int) -> Unit) {
    Column(
        verticalArrangement = Arrangement.spacedBy(4.dp),
        horizontalAlignment = Alignment.CenterHorizontally
    ) {
        for (r in 0..2) {
            Row(horizontalArrangement = Arrangement.spacedBy(4.dp)) {
                for (c in 0..2) {
                    val isCenter = r == 1 && c == 1
                    Box(
                        modifier = Modifier
                            .size(54.dp)
                            .clip(RoundedCornerShape(8.dp))
                            .background(
                                if (isCenter) MaterialTheme.colorScheme.secondaryContainer
                                else Color(grid[r][c], grid[r][c], grid[r][c]).copy(alpha = 0.5f)
                            )
                            .border(
                                1.dp,
                                if (isCenter) MaterialTheme.colorScheme.secondary
                                else MaterialTheme.colorScheme.outlineVariant,
                                RoundedCornerShape(8.dp)
                            ),
                        contentAlignment = Alignment.Center
                    ) {
                        Column(
                            horizontalAlignment = Alignment.CenterHorizontally,
                            verticalArrangement = Arrangement.Center
                        ) {
                            Text(
                                text = "${grid[r][c]}",
                                style = MaterialTheme.typography.labelSmall.copy(fontWeight = FontWeight.Bold),
                                color = if (grid[r][c] > 128) Color.Black else Color.White
                            )

                            Row(
                                horizontalArrangement = Arrangement.spacedBy(2.dp),
                                verticalAlignment = Alignment.CenterVertically
                            ) {
                                Text(
                                    "-",
                                    Modifier
                                        .clickable { onValueChange(r, c, max(0, grid[r][c] - 20)) }
                                        .padding(horizontal = 2.dp),
                                    fontWeight = FontWeight.Bold,
                                    fontSize = 12.sp,
                                    color = if (grid[r][c] > 128) Color.Black else Color.White
                                )
                                Text(
                                    "+",
                                    Modifier
                                        .clickable { onValueChange(r, c, min(255, grid[r][c] + 20)) }
                                        .padding(horizontal = 2.dp),
                                    fontWeight = FontWeight.Bold,
                                    fontSize = 12.sp,
                                    color = if (grid[r][c] > 128) Color.Black else Color.White
                                )
                            }
                        }
                    }
                }
            }
        }
    }
}

@Composable
fun SgmLabView(viewModel: ReconViewModel) {
    Column(
        modifier = Modifier
            .fillMaxSize()
            .padding(16.dp)
            .verticalScroll(rememberScrollState()),
        verticalArrangement = Arrangement.spacedBy(16.dp)
    ) {
        Text(
            text = "Semi-Global Matching 1D Cost-Path Optimizer",
            style = MaterialTheme.typography.titleMedium.copy(fontWeight = FontWeight.Bold)
        )
        Text(
            text = "Edit pixel matching costs or change P1 and P2 penalties. The system computes path-cost recurrence from left-to-right, showing the path costs grid and final WTA selected disparity path.",
            style = MaterialTheme.typography.bodySmall,
            color = MaterialTheme.colorScheme.onSurfaceVariant
        )

        Row(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.spacedBy(16.dp)
        ) {
            Column(modifier = Modifier.weight(1f), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                Text("P1 Penalty (Small Shift): ${viewModel.sgmP1}", style = MaterialTheme.typography.labelMedium)
                Slider(
                    value = viewModel.sgmP1.toFloat(),
                    onValueChange = {
                        viewModel.sgmP1 = it.toInt()
                        viewModel.runSgmCompute()
                    },
                    valueRange = 2f..30f
                )
            }
            Column(modifier = Modifier.weight(1f), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                Text("P2 Penalty (Large Shift): ${viewModel.sgmP2}", style = MaterialTheme.typography.labelMedium)
                Slider(
                    value = viewModel.sgmP2.toFloat(),
                    onValueChange = {
                        viewModel.sgmP2 = it.toInt()
                        viewModel.runSgmCompute()
                    },
                    valueRange = 30f..120f
                )
            }
        }

        // Display Intensities row
        Text("Pixel Intensities (controls gradient-aware penalty multiplier):", style = MaterialTheme.typography.labelMedium, fontWeight = FontWeight.Bold)
        Row(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.spacedBy(8.dp)
        ) {
            viewModel.sgmIntensityRow.forEachIndexed { idx, intensity ->
                Card(
                    modifier = Modifier.weight(1f),
                    colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surfaceVariant)
                ) {
                    Column(
                        modifier = Modifier.padding(8.dp),
                        horizontalAlignment = Alignment.CenterHorizontally
                    ) {
                        Text("Px $idx", style = MaterialTheme.typography.labelSmall)
                        Text("$intensity", style = MaterialTheme.typography.bodyMedium, fontWeight = FontWeight.Bold)
                        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                            Text("-", Modifier.clickable { viewModel.updateSgmIntensity(idx, max(0, intensity - 15)) }, fontWeight = FontWeight.Bold)
                            Text("+", Modifier.clickable { viewModel.updateSgmIntensity(idx, min(255, intensity + 15)) }, fontWeight = FontWeight.Bold)
                        }
                    }
                }
            }
        }

        // Matching cost grid and path values
        Text("Matching Cost Inputs vs Disparity:", style = MaterialTheme.typography.labelMedium, fontWeight = FontWeight.Bold)
        Column(verticalArrangement = Arrangement.spacedBy(4.dp)) {
            for (d in 0..4) {
                Row(
                    modifier = Modifier.fillMaxWidth(),
                    horizontalArrangement = Arrangement.spacedBy(8.dp),
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    Text("Disp $d", style = MaterialTheme.typography.labelSmall, modifier = Modifier.width(44.dp))
                    for (p in 0..5) {
                        val costVal = viewModel.sgmMatchingCosts[p][d]
                        Card(
                            modifier = Modifier
                                .weight(1f)
                                .clickable { viewModel.updateSgmMachingCost(p, d, if (costVal > 30) 5 else costVal + 10) },
                            colors = CardDefaults.cardColors(
                                containerColor = Color(0xFFFFEB3B).copy(alpha = min(1.0f, costVal / 50.0f))
                            )
                        ) {
                            Box(
                                modifier = Modifier
                                    .fillMaxWidth()
                                    .padding(vertical = 8.dp),
                                contentAlignment = Alignment.Center
                            ) {
                                Text("$costVal", style = MaterialTheme.typography.bodySmall, fontWeight = FontWeight.Bold, color = Color.Black)
                            }
                        }
                    }
                }
            }
        }

        viewModel.sgmResult?.let { res ->
            Text("Aggregated Path Costs L_r (WTA Disparity Path highlighted in Green):", style = MaterialTheme.typography.labelMedium, fontWeight = FontWeight.Bold)
            Column(verticalArrangement = Arrangement.spacedBy(4.dp)) {
                for (d in 0..4) {
                    Row(
                        modifier = Modifier.fillMaxWidth(),
                        horizontalArrangement = Arrangement.spacedBy(8.dp),
                        verticalAlignment = Alignment.CenterVertically
                    ) {
                        Text("Disp $d", style = MaterialTheme.typography.labelSmall, modifier = Modifier.width(44.dp))
                        for (p in 0..5) {
                            val pathCost = res.pathCosts[p][d]
                            val isWta = res.selectedDisparities[p] == d
                            Card(
                                modifier = Modifier.weight(1f),
                                colors = CardDefaults.cardColors(
                                    containerColor = if (isWta) Color(0xFFC8E6C9) else MaterialTheme.colorScheme.surfaceVariant
                                ),
                                border = if (isWta) BorderStroke(1.5.dp, Color(0xFF2E7D32)) else null
                            ) {
                                Box(
                                    modifier = Modifier
                                        .fillMaxWidth()
                                        .padding(vertical = 8.dp),
                                    contentAlignment = Alignment.Center
                                ) {
                                    Text(
                                        text = "$pathCost",
                                        style = MaterialTheme.typography.bodySmall,
                                        fontWeight = FontWeight.Bold,
                                        color = if (isWta) Color(0xFF1B5E20) else MaterialTheme.colorScheme.onSurfaceVariant
                                    )
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

@Composable
fun TsdfLabView(viewModel: ReconViewModel) {
    Column(
        modifier = Modifier
            .fillMaxSize()
            .padding(16.dp)
            .verticalScroll(rememberScrollState()),
        verticalArrangement = Arrangement.spacedBy(16.dp)
    ) {
        Text(
            text = "Projective TSDF Ray-Fusion Simulator",
            style = MaterialTheme.typography.titleMedium.copy(fontWeight = FontWeight.Bold)
        )
        Text(
            text = "Adjust the surface depth along the camera ray. Project the ray to fuse distance values into the 5x5 voxel block grid using signed distance computations (KinectFusion style).",
            style = MaterialTheme.typography.bodySmall,
            color = MaterialTheme.colorScheme.onSurfaceVariant
        )

        Row(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.spacedBy(16.dp),
            verticalAlignment = Alignment.CenterVertically
        ) {
            Column(modifier = Modifier.weight(1.2f), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                Text("Target Surface Boundary: ${String.format("%.2f", viewModel.tsdfSurfaceDepth)} m", style = MaterialTheme.typography.labelMedium)
                Slider(
                    value = viewModel.tsdfSurfaceDepth,
                    onValueChange = { viewModel.tsdfSurfaceDepth = it },
                    valueRange = 0.2f..1.2f
                )
            }

            Button(
                onClick = { viewModel.fireTsdfRay(viewModel.tsdfSurfaceDepth) },
                shape = RoundedCornerShape(12.dp),
                modifier = Modifier.weight(1f)
            ) {
                Icon(Icons.Default.FlashOn, contentDescription = "Ray Cast")
                Spacer(modifier = Modifier.width(6.dp))
                Text("Project Camera Ray")
            }

            Button(
                onClick = { viewModel.resetTsdf() },
                colors = ButtonDefaults.buttonColors(containerColor = MaterialTheme.colorScheme.errorContainer, contentColor = MaterialTheme.colorScheme.onErrorContainer),
                shape = RoundedCornerShape(12.dp)
            ) {
                Text("Reset")
            }
        }

        // Grid slice drawing
        Text("2D Slice Voxel Blocks TSDF state (Blue: empty, Red: inside surface, Green: interface band):", style = MaterialTheme.typography.labelMedium, fontWeight = FontWeight.Bold)
        Box(
            modifier = Modifier
                .fillMaxWidth()
                .height(280.dp)
                .background(Color.Black)
                .clip(RoundedCornerShape(12.dp))
                .border(1.dp, MaterialTheme.colorScheme.outline, RoundedCornerShape(12.dp)),
            contentAlignment = Alignment.Center
        ) {
            Column(verticalArrangement = Arrangement.spacedBy(6.dp)) {
                for (y in 0..4) {
                    Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                        for (x in 0..4) {
                            val v = viewModel.tsdfVoxels[y * 5 + x]
                            val displayColor = when {
                                v.weight == 0.0f -> Color(0xFF212121) // Unobserved
                                v.tsdf > 0.1f -> Color(0xFF2196F3).copy(alpha = v.tsdf) // Blue empty space
                                v.tsdf < -0.1f -> Color(0xFFE53935).copy(alpha = -v.tsdf) // Red inside surface
                                else -> Color(0xFF4CAF50) // Green near zero surface interface!
                            }

                            Box(
                                modifier = Modifier
                                    .size(46.dp)
                                    .clip(RoundedCornerShape(6.dp))
                                    .background(displayColor)
                                    .border(1.dp, Color.DarkGray, RoundedCornerShape(6.dp)),
                                contentAlignment = Alignment.Center
                            ) {
                                Column(horizontalAlignment = Alignment.CenterHorizontally) {
                                    Text(
                                        text = if (v.weight == 0.0f) "Empty" else String.format("%.2f", v.tsdf),
                                        style = MaterialTheme.typography.labelSmall,
                                        color = if (v.weight == 0.0f) Color.Gray else Color.White,
                                        fontSize = 9.sp
                                    )
                                    if (v.weight > 0.0f) {
                                        Text(
                                            text = "W:${v.weight.toInt()}",
                                            style = MaterialTheme.typography.labelSmall,
                                            color = Color.LightGray,
                                            fontSize = 8.sp
                                        )
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

@Composable
fun MarchingCubesLabView(viewModel: ReconViewModel) {
    Column(
        modifier = Modifier
            .fillMaxSize()
            .padding(16.dp)
            .verticalScroll(rememberScrollState()),
        verticalArrangement = Arrangement.spacedBy(16.dp)
    ) {
        Text(
            text = "Marching Cubes Case Finder & Polygon Generator",
            style = MaterialTheme.typography.titleMedium.copy(fontWeight = FontWeight.Bold)
        )
        Text(
            text = "Modify the TSDF values at the 8 corner vertices of the voxel block. Corner values < 0.0f are inside (Active, shown in Orange). Marching Cubes extracts intersected vertices (TSDF = 0.0) and generates 3D triangles.",
            style = MaterialTheme.typography.bodySmall,
            color = MaterialTheme.colorScheme.onSurfaceVariant
        )

        Row(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.spacedBy(16.dp)
        ) {
            // Corner sliders
            Column(
                modifier = Modifier
                    .weight(1.2f)
                    .fillMaxHeight(),
                verticalArrangement = Arrangement.spacedBy(8.dp)
            ) {
                Text("Voxel Corner TSDF Coordinates:", fontWeight = FontWeight.Bold, style = MaterialTheme.typography.labelMedium)
                viewModel.mcCorners.forEachIndexed { idx, value ->
                    Row(
                        modifier = Modifier.fillMaxWidth(),
                        horizontalArrangement = Arrangement.spacedBy(8.dp),
                        verticalAlignment = Alignment.CenterVertically
                    ) {
                        Text("C$idx: ${String.format("%.1f", value)}", modifier = Modifier.width(64.dp), style = MaterialTheme.typography.labelSmall)
                        Slider(
                            value = value,
                            onValueChange = { viewModel.updateMcCorner(idx, it) },
                            valueRange = -1.0f..1.0f,
                            modifier = Modifier.weight(1f)
                        )
                    }
                }
            }

            // Generated Triangles Panel
            Card(
                modifier = Modifier
                    .weight(1f)
                    .fillMaxHeight(),
                shape = RoundedCornerShape(12.dp),
                colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surfaceVariant)
            ) {
                Column(
                    modifier = Modifier.padding(12.dp),
                    verticalArrangement = Arrangement.spacedBy(8.dp)
                ) {
                    Text("Extracted Mesh Triangles", fontWeight = FontWeight.Bold, style = MaterialTheme.typography.titleSmall)
                    Text("A total of ${viewModel.mcTriangles.size} triangles generated by local linear interpolation.", style = MaterialTheme.typography.labelSmall)

                    if (viewModel.mcTriangles.isEmpty()) {
                        Box(
                            modifier = Modifier
                                .fillMaxWidth()
                                .height(120.dp),
                            contentAlignment = Alignment.Center
                        ) {
                            Text("No interface intersection. (All corners inside/outside)", style = MaterialTheme.typography.bodyMedium, color = Color.Gray)
                        }
                    } else {
                        LazyColumn(
                            verticalArrangement = Arrangement.spacedBy(4.dp),
                            modifier = Modifier.height(200.dp)
                        ) {
                            items(viewModel.mcTriangles) { tri ->
                                Card(
                                    colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface)
                                ) {
                                    Column(modifier = Modifier.padding(8.dp)) {
                                        Text("▲ Triangle", style = MaterialTheme.typography.labelSmall, fontWeight = FontWeight.Bold, color = MaterialTheme.colorScheme.primary)
                                        Text("P1: (${String.format("%.2f, %.2f, %.2f", tri.p1.x, tri.p1.y, tri.p1.z)})", style = MaterialTheme.typography.bodySmall, fontFamily = FontFamily.Monospace)
                                        Text("P2: (${String.format("%.2f, %.2f, %.2f", tri.p2.x, tri.p2.y, tri.p2.z)})", style = MaterialTheme.typography.bodySmall, fontFamily = FontFamily.Monospace)
                                        Text("P3: (${String.format("%.2f, %.2f, %.2f", tri.p3.x, tri.p3.y, tri.p3.z)})", style = MaterialTheme.typography.bodySmall, fontFamily = FontFamily.Monospace)
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

@Composable
fun ChatTab(viewModel: ReconViewModel) {
    val messages by viewModel.messages.collectAsState()
    val listState = rememberLazyListState()
    val coroutineScope = rememberCoroutineScope()
    var inputText by remember { mutableStateOf("") }
    val keyboardController = LocalSoftwareKeyboardController.current

    val suggestionChips = listOf(
        "Generate NEON Census Vector code",
        "Explain SGM aggregation recurrence",
        "Draft Sparse Voxel Block hashing logic",
        "Explain Marching Cubes crack-avoidance"
    )

    Column(
        modifier = Modifier
            .fillMaxSize()
            .padding(16.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp)
    ) {
        // Warning if API Key is not configured
        if (viewModel.apiError != null) {
            Card(
                colors = CardDefaults.cardColors(
                    containerColor = MaterialTheme.colorScheme.errorContainer,
                    contentColor = MaterialTheme.colorScheme.onErrorContainer
                ),
                shape = RoundedCornerShape(12.dp)
            ) {
                Row(
                    modifier = Modifier
                        .fillMaxWidth()
                        .padding(12.dp),
                    horizontalArrangement = Arrangement.spacedBy(8.dp),
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    Icon(Icons.Default.Warning, contentDescription = "Warning")
                    Text(
                        text = viewModel.apiError ?: "API Error",
                        style = MaterialTheme.typography.bodyMedium
                    )
                }
            }
        }

        // Suggestions row
        Text("Quick Research Shortcuts:", style = MaterialTheme.typography.labelSmall, fontWeight = FontWeight.Bold, color = MaterialTheme.colorScheme.secondary)
        Row(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.spacedBy(8.dp)
        ) {
            suggestionChips.forEach { chip ->
                SuggestionChip(
                    onClick = {
                        inputText = chip
                        viewModel.sendMessage(chip)
                        inputText = ""
                        coroutineScope.launch {
                            listState.animateScrollToItem(messages.size)
                        }
                    },
                    label = { Text(chip, fontSize = 11.sp) }
                )
            }
        }

        // Chat messages box
        Surface(
            modifier = Modifier
                .weight(1f)
                .fillMaxWidth(),
            shape = RoundedCornerShape(16.dp),
            color = MaterialTheme.colorScheme.surfaceVariant.copy(alpha = 0.3f),
            border = BorderStroke(1.dp, MaterialTheme.colorScheme.outlineVariant)
        ) {
            LazyColumn(
                state = listState,
                modifier = Modifier
                    .fillMaxSize()
                    .padding(12.dp),
                verticalArrangement = Arrangement.spacedBy(12.dp)
            ) {
                items(messages) { msg ->
                    val isUser = msg.sender == "user"
                    Row(
                        modifier = Modifier.fillMaxWidth(),
                        horizontalArrangement = if (isUser) Arrangement.End else Arrangement.Start
                    ) {
                        Surface(
                            color = if (isUser) MaterialTheme.colorScheme.primary else MaterialTheme.colorScheme.surface,
                            contentColor = if (isUser) MaterialTheme.colorScheme.onPrimary else MaterialTheme.colorScheme.onSurface,
                            shape = RoundedCornerShape(
                                topStart = 16.dp,
                                topEnd = 16.dp,
                                bottomStart = if (isUser) 16.dp else 0.dp,
                                bottomEnd = if (isUser) 0.dp else 16.dp
                            ),
                            border = if (!isUser) BorderStroke(1.dp, MaterialTheme.colorScheme.outlineVariant) else null,
                            modifier = Modifier.widthIn(max = 640.dp)
                        ) {
                            Column(modifier = Modifier.padding(12.dp)) {
                                Text(
                                    text = if (isUser) "You" else "Lead Reconstruction Engineer (AI)",
                                    style = MaterialTheme.typography.labelSmall.copy(fontWeight = FontWeight.Bold),
                                    color = if (isUser) MaterialTheme.colorScheme.onPrimary.copy(alpha = 0.7f) else MaterialTheme.colorScheme.secondary
                                )
                                Spacer(modifier = Modifier.height(4.dp))

                                if (isUser) {
                                    Text(text = msg.text, style = MaterialTheme.typography.bodyMedium)
                                } else {
                                    MarkdownBlockRenderer(text = msg.text)
                                }
                            }
                        }
                    }
                }

                if (viewModel.isThinking) {
                    item {
                        Row(
                            modifier = Modifier
                                .fillMaxWidth()
                                .padding(8.dp),
                            horizontalArrangement = Arrangement.Start,
                            verticalAlignment = Alignment.CenterVertically
                        ) {
                            CircularProgressIndicator(modifier = Modifier.size(20.dp), strokeWidth = 2.dp)
                            Spacer(modifier = Modifier.width(12.dp))
                            Text(
                                "High-Thinking AI model reasoning about 3D reconstruction pipelines...",
                                style = MaterialTheme.typography.bodySmall,
                                color = MaterialTheme.colorScheme.primary,
                                fontWeight = FontWeight.Bold
                            )
                        }
                    }
                }
            }
        }

        // Input row
        Row(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.spacedBy(8.dp),
            verticalAlignment = Alignment.CenterVertically
        ) {
            OutlinedTextField(
                value = inputText,
                onValueChange = { inputText = it },
                placeholder = { Text("Ask about equations, NEON SIMD optimizations, paper architectures...") },
                modifier = Modifier.weight(1f),
                shape = RoundedCornerShape(24.dp),
                maxLines = 3,
                keyboardOptions = KeyboardOptions(imeAction = ImeAction.Send),
                keyboardActions = KeyboardActions(onSend = {
                    if (inputText.isNotBlank()) {
                        viewModel.sendMessage(inputText)
                        inputText = ""
                        keyboardController?.hide()
                        coroutineScope.launch {
                            listState.animateScrollToItem(messages.size)
                        }
                    }
                })
            )

            FloatingActionButton(
                onClick = {
                    if (inputText.isNotBlank()) {
                        viewModel.sendMessage(inputText)
                        inputText = ""
                        keyboardController?.hide()
                        coroutineScope.launch {
                            listState.animateScrollToItem(messages.size)
                        }
                    }
                },
                shape = RoundedCornerShape(24.dp),
                containerColor = MaterialTheme.colorScheme.primary,
                contentColor = MaterialTheme.colorScheme.onPrimary,
                modifier = Modifier.size(52.dp)
            ) {
                Icon(Icons.Default.Send, contentDescription = "Send message")
            }
        }
    }
}
