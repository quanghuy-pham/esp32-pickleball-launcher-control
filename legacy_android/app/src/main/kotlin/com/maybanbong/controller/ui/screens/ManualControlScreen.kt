package com.maybanbong.controller.ui.screens

import androidx.compose.foundation.background
import androidx.compose.foundation.gestures.detectTapGestures
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.maybanbong.controller.bluetooth.BluetoothController
import com.maybanbong.controller.model.ShotCheckpoint
import kotlin.math.roundToInt

@Composable
fun ManualControlScreen(
    btController: BluetoothController,
    onSaveSnapshot: (ShotCheckpoint) -> Unit
) {
    val telemetry by btController.telemetry.collectAsState()
    val scrollState = rememberScrollState()

    // Local slider targets (so dragging is smooth)
    var m1Slider by remember { mutableFloatStateOf(0f) }
    var m2Slider by remember { mutableFloatStateOf(0f) }
    var m3Slider by remember { mutableFloatStateOf(0f) }
    var stepperSpeedRpm by remember { mutableFloatStateOf(60f) }
    var syncWheels by remember { mutableStateOf(false) }

    var showSnapshotDialog by remember { mutableStateOf(false) }
    var snapshotName by remember { mutableStateOf("") }
    var snapshotTags by remember { mutableStateOf("") }
    var snapshotNotes by remember { mutableStateOf("") }

    // Keep slider in sync if telemetry changed from external recall
    LaunchedEffect(telemetry.m1FeederTarget) { m1Slider = telemetry.m1FeederTarget }
    LaunchedEffect(telemetry.m2Wheel1Target) { m2Slider = telemetry.m2Wheel1Target }
    LaunchedEffect(telemetry.m3Wheel2Target) { m3Slider = telemetry.m3Wheel2Target }

    Column(
        modifier = Modifier
            .fillMaxSize()
            .background(Color(0xFF0D1117))
            .padding(horizontal = 14.dp)
            .verticalScroll(scrollState),
        verticalArrangement = Arrangement.spacedBy(14.dp)
    ) {
        Spacer(modifier = Modifier.height(4.dp))

        // EMERGENCY STOP BAR
        Button(
            onClick = {
                m1Slider = 0f
                m2Slider = 0f
                m3Slider = 0f
                btController.sendStopAll()
            },
            colors = ButtonDefaults.buttonColors(containerColor = Color(0xFFDA3633)),
            shape = RoundedCornerShape(12.dp),
            modifier = Modifier
                .fillMaxWidth()
                .height(54.dp)
        ) {
            Text(
                "🛑 DỪNG TẤT CẢ (EMERGENCY STOP)",
                color = Color.White,
                fontSize = 16.sp,
                fontWeight = FontWeight.Black
            )
        }

        // MOTOR 1: PHỄU CẤP BÓNG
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
                    Text("🎾 M1: Phễu Cấp Bóng", fontWeight = FontWeight.Bold, color = Color(0xFF58A6FF), fontSize = 16.sp)
                    Text(
                        "${m1Slider.roundToInt()}% (Đang chạy: ${telemetry.m1FeederCurrent.roundToInt()}%)",
                        color = Color(0xFF3FB950),
                        fontFamily = FontFamily.Monospace,
                        fontWeight = FontWeight.Bold
                    )
                }

                Slider(
                    value = m1Slider,
                    onValueChange = {
                        m1Slider = it
                        btController.sendMotorCommand(1, it)
                    },
                    valueRange = -100f..100f,
                    steps = 199,
                    colors = SliderDefaults.colors(
                        thumbColor = Color(0xFF58A6FF),
                        activeTrackColor = Color(0xFF1F6FEB)
                    )
                )

                Row(modifier = Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    FilledTonalButton(
                        onClick = {
                            m1Slider = 30f
                            btController.sendMotorCommand(1, 30f)
                        },
                        colors = ButtonDefaults.filledTonalButtonColors(containerColor = Color(0xFF238636)),
                        modifier = Modifier.weight(1f)
                    ) {
                        Text("⏩ Cấp 30%", color = Color.White, fontSize = 12.sp, fontWeight = FontWeight.Bold)
                    }

                    FilledTonalButton(
                        onClick = {
                            m1Slider = -30f
                            btController.sendMotorCommand(1, -30f)
                        },
                        colors = ButtonDefaults.filledTonalButtonColors(containerColor = Color(0xFF9E6A03)),
                        modifier = Modifier.weight(1f)
                    ) {
                        Text("⏪ Gỡ Kẹt (-30%)", color = Color.White, fontSize = 12.sp, fontWeight = FontWeight.Bold)
                    }

                    OutlinedButton(
                        onClick = {
                            m1Slider = 0f
                            btController.sendMotorCommand(1, 0f)
                        },
                        modifier = Modifier.weight(0.8f)
                    ) {
                        Text("Dừng", color = Color(0xFFF85149), fontSize = 12.sp)
                    }
                }
            }
        }

        // MOTOR 2 & 3: HAI BÁNH BẮN BÓNG
        ElevatedCard(
            colors = CardDefaults.elevatedCardColors(containerColor = Color(0xFF161B22)),
            shape = RoundedCornerShape(12.dp),
            modifier = Modifier.fillMaxWidth()
        ) {
            Column(modifier = Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(10.dp)) {
                Row(
                    modifier = Modifier.fillMaxWidth(),
                    horizontalArrangement = Arrangement.SpaceBetween,
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    Text("⚡ M2 & M3: Cặp Bánh Bắn Bóng", fontWeight = FontWeight.Bold, color = Color(0xFF79C0FF), fontSize = 16.sp)
                    Row(verticalAlignment = Alignment.CenterVertically) {
                        Text("Đồng bộ", color = Color.LightGray, fontSize = 12.sp)
                        Spacer(modifier = Modifier.width(4.dp))
                        Switch(
                            checked = syncWheels,
                            onCheckedChange = { syncWheels = it }
                        )
                    }
                }

                // M2
                Text("Bánh trên (M2): ${m2Slider.roundToInt()}% | Hiện tại: ${telemetry.m2Wheel1Current.roundToInt()}%", color = Color(0xFF8B949E), fontSize = 13.sp)
                Slider(
                    value = m2Slider,
                    onValueChange = {
                        m2Slider = it
                        btController.sendMotorCommand(2, it)
                        if (syncWheels) {
                            m3Slider = it
                            btController.sendMotorCommand(3, it)
                        }
                    },
                    valueRange = 0f..100f,
                    colors = SliderDefaults.colors(thumbColor = Color(0xFF388BFD), activeTrackColor = Color(0xFF1F6FEB))
                )

                // M3
                Text("Bánh dưới (M3): ${m3Slider.roundToInt()}% | Hiện tại: ${telemetry.m3Wheel2Current.roundToInt()}%", color = Color(0xFF8B949E), fontSize = 13.sp)
                Slider(
                    value = m3Slider,
                    onValueChange = {
                        m3Slider = it
                        btController.sendMotorCommand(3, it)
                        if (syncWheels) {
                            m2Slider = it
                            btController.sendMotorCommand(2, it)
                        }
                    },
                    valueRange = 0f..100f,
                    colors = SliderDefaults.colors(thumbColor = Color(0xFF2EA043), activeTrackColor = Color(0xFF238636))
                )

                // Preset combo buttons
                Row(modifier = Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                    Button(
                        onClick = {
                            m2Slider = 30f; m3Slider = 30f
                            btController.sendCommand("2.30 3.30")
                        },
                        colors = ButtonDefaults.buttonColors(containerColor = Color(0xFF21262D)),
                        modifier = Modifier.weight(1f)
                    ) {
                        Text("2 Bánh 30%", color = Color.White, fontSize = 11.sp)
                    }
                    Button(
                        onClick = {
                            m2Slider = 45f; m3Slider = 45f
                            btController.sendCommand("2.45 3.45")
                        },
                        colors = ButtonDefaults.buttonColors(containerColor = Color(0xFF21262D)),
                        modifier = Modifier.weight(1f)
                    ) {
                        Text("2 Bánh 45%", color = Color.White, fontSize = 11.sp)
                    }
                    Button(
                        onClick = {
                            m2Slider = 0f; m3Slider = 0f
                            btController.sendCommand("2.0 3.0")
                        },
                        colors = ButtonDefaults.buttonColors(containerColor = Color(0xFF30363D)),
                        modifier = Modifier.weight(0.9f)
                    ) {
                        Text("Dừng bánh", color = Color(0xFFF85149), fontSize = 11.sp)
                    }
                }
            }
        }

        // MOTOR 4: STEPPER CON LĂN NÂNG / HẠ TRỤC VÍT (2 CHIỀU)
        ElevatedCard(
            colors = CardDefaults.elevatedCardColors(containerColor = Color(0xFF161B22)),
            shape = RoundedCornerShape(12.dp),
            modifier = Modifier.fillMaxWidth()
        ) {
            Column(modifier = Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(10.dp)) {
                Row(
                    modifier = Modifier.fillMaxWidth(),
                    horizontalArrangement = Arrangement.SpaceBetween,
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    Text("📐 M4: Trục Vít Con Lăn Nâng Hạ", fontWeight = FontWeight.Bold, color = Color(0xFFF0883E), fontSize = 16.sp)
                    Text(
                        "${telemetry.m4StepperTarget.roundToInt()} RPM (${telemetry.m4StepperCurrent.roundToInt()} RPM)",
                        color = Color(0xFF56D364),
                        fontFamily = FontFamily.Monospace,
                        fontWeight = FontWeight.Bold
                    )
                }

                Text(
                    "Cài đặt tốc độ nâng/hạ: ${stepperSpeedRpm.roundToInt()} RPM (Tối đa 300 RPM)",
                    color = Color.LightGray,
                    fontSize = 13.sp
                )

                Slider(
                    value = stepperSpeedRpm,
                    onValueChange = { stepperSpeedRpm = it },
                    valueRange = 10f..300f,
                    colors = SliderDefaults.colors(thumbColor = Color(0xFFF0883E), activeTrackColor = Color(0xFFBD561D))
                )

                // 2 CHIỀU ĐẨY LÊN VÀ HẠ XUỐNG CỰC KỲ RÕ RÀNG
                Row(
                    modifier = Modifier.fillMaxWidth(),
                    horizontalArrangement = Arrangement.spacedBy(10.dp)
                ) {
                    // NÚT ĐẨY LÊN (NÂNG GÓC) - Nhấn giữ hoặc chạm
                    Box(
                        modifier = Modifier
                            .weight(1f)
                            .height(64.dp)
                            .background(Color(0xFF238636), RoundedCornerShape(10.dp))
                            .pointerInput(stepperSpeedRpm) {
                                detectTapGestures(
                                    onPress = {
                                        // Bấm xuống: Chạy Đẩy Lên (+RPM)
                                        btController.sendMotorCommand(4, stepperSpeedRpm)
                                        val released = tryAwaitRelease()
                                        if (released) {
                                            // Nhả tay: Tự động dừng an toàn
                                            btController.sendMotorCommand(4, 0f)
                                        }
                                    }
                                )
                            },
                        contentAlignment = Alignment.Center
                    ) {
                        Column(horizontalAlignment = Alignment.CenterHorizontally) {
                            Text("🔼 ĐẨY LÊN", color = Color.White, fontSize = 15.sp, fontWeight = FontWeight.Black)
                            Text("(Giữ để nâng góc)", color = Color(0xFFC9D1D9), fontSize = 11.sp)
                        }
                    }

                    // NÚT HẠ XUỐNG (GIẢM GÓC) - Nhấn giữ hoặc chạm
                    Box(
                        modifier = Modifier
                            .weight(1f)
                            .height(64.dp)
                            .background(Color(0xFF1F6FEB), RoundedCornerShape(10.dp))
                            .pointerInput(stepperSpeedRpm) {
                                detectTapGestures(
                                    onPress = {
                                        // Bấm xuống: Chạy Hạ Xuống (-RPM)
                                        btController.sendMotorCommand(4, -stepperSpeedRpm)
                                        val released = tryAwaitRelease()
                                        if (released) {
                                            // Nhả tay: Tự động dừng an toàn
                                            btController.sendMotorCommand(4, 0f)
                                        }
                                    }
                                )
                            },
                        contentAlignment = Alignment.Center
                    ) {
                        Column(horizontalAlignment = Alignment.CenterHorizontally) {
                            Text("🔽 HẠ XUỐNG", color = Color.White, fontSize = 15.sp, fontWeight = FontWeight.Black)
                            Text("(Giữ để hạ góc)", color = Color(0xFFC9D1D9), fontSize = 11.sp)
                        }
                    }
                }

                // Hàng nút chạy liên tục & dừng
                Row(
                    modifier = Modifier.fillMaxWidth(),
                    horizontalArrangement = Arrangement.spacedBy(8.dp)
                ) {
                    OutlinedButton(
                        onClick = { btController.sendMotorCommand(4, stepperSpeedRpm) },
                        modifier = Modifier.weight(1f)
                    ) {
                        Text("Chạy Lên Liên Tục", fontSize = 11.sp)
                    }

                    Button(
                        onClick = { btController.sendMotorCommand(4, 0f) },
                        colors = ButtonDefaults.buttonColors(containerColor = Color(0xFFDA3633)),
                        modifier = Modifier.weight(1f)
                    ) {
                        Text("⏹️ DỪNG CON LĂN", color = Color.White, fontSize = 11.sp, fontWeight = FontWeight.Bold)
                    }

                    OutlinedButton(
                        onClick = { btController.sendMotorCommand(4, -stepperSpeedRpm) },
                        modifier = Modifier.weight(1f)
                    ) {
                        Text("Chạy Xuống Liên Tục", fontSize = 11.sp)
                    }
                }
            }
        }

        // NÚT CHỤP SNAPSHOT LƯU TRẠNG THÁI
        Button(
            onClick = {
                snapshotName = "Cú bắn ${m2Slider.roundToInt()}-${m3Slider.roundToInt()}"
                snapshotTags = "Thử nghiệm"
                snapshotNotes = "M1: ${m1Slider.roundToInt()}%, M2: ${m2Slider.roundToInt()}%, M3: ${m3Slider.roundToInt()}%, M4: ${telemetry.m4StepperTarget.roundToInt()} RPM"
                showSnapshotDialog = true
            },
            colors = ButtonDefaults.buttonColors(containerColor = Color(0xFF8957E5)),
            shape = RoundedCornerShape(10.dp),
            modifier = Modifier
                .fillMaxWidth()
                .height(48.dp)
        ) {
            Text("📸 CHỤP SNAPSHOT THÔNG SỐ NÀY", color = Color.White, fontWeight = FontWeight.Bold, fontSize = 14.sp)
        }

        Spacer(modifier = Modifier.height(16.dp))
    }

    if (showSnapshotDialog) {
        AlertDialog(
            onDismissRequest = { showSnapshotDialog = false },
            title = { Text("Lưu Trạng Thái Checkpoint") },
            text = {
                Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    Text("Thông số hiện tại: M1=${m1Slider.roundToInt()}%, M2=${m2Slider.roundToInt()}%, M3=${m3Slider.roundToInt()}%, M4=${telemetry.m4StepperTarget.roundToInt()} RPM", fontSize = 12.sp, color = Color.Gray)
                    OutlinedTextField(
                        value = snapshotName,
                        onValueChange = { snapshotName = it },
                        label = { Text("Tên cú bắn") },
                        modifier = Modifier.fillMaxWidth()
                    )
                    OutlinedTextField(
                        value = snapshotTags,
                        onValueChange = { snapshotTags = it },
                        label = { Text("Gắn thẻ (cách nhau bằng dấu phẩy)") },
                        modifier = Modifier.fillMaxWidth()
                    )
                    OutlinedTextField(
                        value = snapshotNotes,
                        onValueChange = { snapshotNotes = it },
                        label = { Text("Ghi chú quỹ đạo bóng") },
                        modifier = Modifier.fillMaxWidth()
                    )
                }
            },
            confirmButton = {
                Button(
                    onClick = {
                        val tagsList = snapshotTags.split(",").map { it.trim() }.filter { it.isNotEmpty() }
                        val cp = ShotCheckpoint(
                            name = snapshotName.ifEmpty { "Cú bắn chụp nhanh" },
                            m1FeederPct = m1Slider,
                            m2Wheel1Pct = m2Slider,
                            m3Wheel2Pct = m3Slider,
                            m4StepperRpm = telemetry.m4StepperTarget,
                            tags = tagsList,
                            trajectoryNotes = snapshotNotes
                        )
                        onSaveSnapshot(cp)
                        showSnapshotDialog = false
                    }
                ) {
                    Text("Lưu Checkpoint")
                }
            },
            dismissButton = {
                TextButton(onClick = { showSnapshotDialog = false }) {
                    Text("Hủy")
                }
            }
        )
    }
}
