package com.maybanbong.controller.ui.screens

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.maybanbong.controller.bluetooth.BluetoothController
import com.maybanbong.controller.data.CheckpointRepository
import com.maybanbong.controller.model.ShotCheckpoint
import kotlin.math.roundToInt

@Composable
fun CheckpointScreen(
    repository: CheckpointRepository,
    btController: BluetoothController
) {
    val checkpoints by repository.checkpoints.collectAsState()
    var searchQuery by remember { mutableStateOf("") }
    var showImportExportDialog by remember { mutableStateOf(false) }
    var jsonText by remember { mutableStateOf("") }
    var isExportMode by remember { mutableStateOf(true) }

    val filteredList = remember(checkpoints, searchQuery) {
        if (searchQuery.isBlank()) {
            checkpoints
        } else {
            val q = searchQuery.lowercase()
            checkpoints.filter { cp ->
                cp.name.lowercase().contains(q) ||
                cp.tags.any { it.lowercase().contains(q) } ||
                cp.trajectoryNotes.lowercase().contains(q)
            }
        }
    }

    Column(
        modifier = Modifier
            .fillMaxSize()
            .background(Color(0xFF0D1117))
            .padding(14.dp),
        verticalArrangement = Arrangement.spacedBy(10.dp)
    ) {
        // Search & Backup Action Row
        Row(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.spacedBy(8.dp),
            verticalAlignment = Alignment.CenterVertically
        ) {
            OutlinedTextField(
                value = searchQuery,
                onValueChange = { searchQuery = it },
                placeholder = { Text("Tìm theo tên, tag, ghi chú...") },
                modifier = Modifier.weight(1f),
                singleLine = true
            )

            Button(
                onClick = {
                    jsonText = repository.exportToJson()
                    isExportMode = true
                    showImportExportDialog = true
                },
                colors = ButtonDefaults.buttonColors(containerColor = Color(0xFF21262D))
            ) {
                Text("Sao Lưu JSON", fontSize = 12.sp)
            }
        }

        // List Header
        Row(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.SpaceBetween,
            verticalAlignment = Alignment.CenterVertically
        ) {
            Text(
                "Danh sách Checkpoint (${filteredList.size})",
                fontWeight = FontWeight.Bold,
                color = Color(0xFFC9D1D9),
                fontSize = 15.sp
            )
            Text(
                "Nhấn 'Nạp' để gửi tới ESP32",
                color = Color.Gray,
                fontSize = 12.sp
            )
        }

        if (filteredList.isEmpty()) {
            Box(
                modifier = Modifier
                    .fillMaxWidth()
                    .weight(1f),
                contentAlignment = Alignment.Center
            ) {
                Text(
                    "Chưa có checkpoint nào phù hợp.\nHãy chụp Snapshot từ màn hình Điều khiển!",
                    color = Color.Gray,
                    textAlign = androidx.compose.ui.text.style.TextAlign.Center
                )
            }
        } else {
            LazyColumn(
                modifier = Modifier.weight(1f),
                verticalArrangement = Arrangement.spacedBy(10.dp)
            ) {
                items(filteredList, key = { it.id }) { checkpoint ->
                    CheckpointCard(
                        checkpoint = checkpoint,
                        onRecall = {
                            btController.sendMultiMotorCommand(
                                checkpoint.m1FeederPct,
                                checkpoint.m2Wheel1Pct,
                                checkpoint.m3Wheel2Pct,
                                checkpoint.m4StepperRpm
                            )
                        },
                        onDelete = {
                            repository.deleteCheckpoint(checkpoint.id)
                        }
                    )
                }
            }
        }
    }

    if (showImportExportDialog) {
        AlertDialog(
            onDismissRequest = { showImportExportDialog = false },
            title = { Text(if (isExportMode) "Xuất Dữ Liệu Checkpoint" else "Nhập Dữ Liệu Checkpoint") },
            text = {
                Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                        FilterChip(
                            selected = isExportMode,
                            onClick = {
                                isExportMode = true
                                jsonText = repository.exportToJson()
                            },
                            label = { Text("Xuất JSON") }
                        )
                        FilterChip(
                            selected = !isExportMode,
                            onClick = {
                                isExportMode = false
                                jsonText = ""
                            },
                            label = { Text("Nhập JSON") }
                        )
                    }
                    OutlinedTextField(
                        value = jsonText,
                        onValueChange = { jsonText = it },
                        modifier = Modifier
                            .fillMaxWidth()
                            .height(200.dp),
                        placeholder = { Text(if (isExportMode) "Chuỗi JSON..." else "Dán chuỗi JSON vào đây...") }
                    )
                }
            },
            confirmButton = {
                if (isExportMode) {
                    TextButton(onClick = { showImportExportDialog = false }) {
                        Text("Đóng")
                    }
                } else {
                    Button(onClick = {
                        val ok = repository.importFromJson(jsonText)
                        if (ok) {
                            showImportExportDialog = false
                        }
                    }) {
                        Text("Nhập")
                    }
                }
            },
            dismissButton = {
                TextButton(onClick = { showImportExportDialog = false }) {
                    Text("Hủy")
                }
            }
        )
    }
}

@Composable
fun CheckpointCard(
    checkpoint: ShotCheckpoint,
    onRecall: () -> Unit,
    onDelete: () -> Unit
) {
    ElevatedCard(
        colors = CardDefaults.elevatedCardColors(containerColor = Color(0xFF161B22)),
        shape = RoundedCornerShape(12.dp),
        modifier = Modifier.fillMaxWidth()
    ) {
        Column(modifier = Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.SpaceBetween,
                verticalAlignment = Alignment.CenterVertically
            ) {
                Text(
                    checkpoint.name,
                    fontWeight = FontWeight.Bold,
                    fontSize = 16.sp,
                    color = Color(0xFF58A6FF)
                )

                Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                    Button(
                        onClick = onRecall,
                        colors = ButtonDefaults.buttonColors(containerColor = Color(0xFF238636)),
                        contentPadding = PaddingValues(horizontal = 12.dp, vertical = 6.dp)
                    ) {
                        Text("🚀 NẠP VÀO MÁY", fontSize = 12.sp, fontWeight = FontWeight.Bold)
                    }

                    OutlinedButton(
                        onClick = onDelete,
                        colors = ButtonDefaults.outlinedButtonColors(contentColor = Color(0xFFF85149)),
                        contentPadding = PaddingValues(horizontal = 10.dp, vertical = 6.dp)
                    ) {
                        Text("Xóa", fontSize = 12.sp)
                    }
                }
            }

            // Specs badges
            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.spacedBy(6.dp)
            ) {
                SpecBadge("M1 Phễu: ${checkpoint.m1FeederPct.roundToInt()}%")
                SpecBadge("M2 Bánh: ${checkpoint.m2Wheel1Pct.roundToInt()}%")
                SpecBadge("M3 Bánh: ${checkpoint.m3Wheel2Pct.roundToInt()}%")
                SpecBadge("M4 Stepper: ${checkpoint.m4StepperRpm.roundToInt()} RPM")
            }

            if (checkpoint.tags.isNotEmpty()) {
                Row(horizontalArrangement = Arrangement.spacedBy(4.dp)) {
                    checkpoint.tags.forEach { tag ->
                        Surface(
                            color = Color(0xFF21262D),
                            shape = RoundedCornerShape(6.dp)
                        ) {
                            Text(
                                "#$tag",
                                color = Color(0xFF79C0FF),
                                fontSize = 11.sp,
                                modifier = Modifier.padding(horizontal = 6.dp, vertical = 2.dp)
                            )
                        }
                    }
                }
            }

            if (checkpoint.trajectoryNotes.isNotBlank()) {
                Text(
                    "Quỹ đạo: ${checkpoint.trajectoryNotes}",
                    color = Color(0xFF8B949E),
                    fontSize = 12.sp
                )
            }
        }
    }
}

@Composable
fun SpecBadge(text: String) {
    Surface(
        color = Color(0xFF0D1117),
        shape = RoundedCornerShape(6.dp)
    ) {
        Text(
            text,
            color = Color(0xFF3FB950),
            fontSize = 11.sp,
            fontFamily = FontFamily.Monospace,
            modifier = Modifier.padding(horizontal = 6.dp, vertical = 3.dp)
        )
    }
}
