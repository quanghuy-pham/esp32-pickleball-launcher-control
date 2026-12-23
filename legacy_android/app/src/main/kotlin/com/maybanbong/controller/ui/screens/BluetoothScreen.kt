package com.maybanbong.controller.ui.screens

import android.annotation.SuppressLint
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.lazy.rememberLazyListState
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
import com.maybanbong.controller.bluetooth.ConnectionState

@SuppressLint("MissingPermission")
@Composable
fun BluetoothScreen(
    btController: BluetoothController
) {
    val connectionState by btController.connectionState.collectAsState()
    val connectedDeviceName by btController.connectedDeviceName.collectAsState()
    val isDemoMode by btController.isDemoMode.collectAsState()
    val logs by btController.logs.collectAsState()
    val pairedDevices = remember { btController.getPairedDevices() }

    var manualCmd by remember { mutableStateOf("") }
    val listState = rememberLazyListState()

    // Auto-scroll logs to bottom
    LaunchedEffect(logs.size) {
        if (logs.isNotEmpty()) {
            listState.animateScrollToItem(logs.size - 1)
        }
    }

    Column(
        modifier = Modifier
            .fillMaxSize()
            .background(Color(0xFF0D1117))
            .padding(14.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp)
    ) {
        // DEMO MODE TOGGLE CARD (Cho máy ảo)
        ElevatedCard(
            colors = CardDefaults.elevatedCardColors(
                containerColor = if (isDemoMode) Color(0xFF1E2D24) else Color(0xFF161B22)
            ),
            shape = RoundedCornerShape(12.dp),
            modifier = Modifier.fillMaxWidth()
        ) {
            Row(
                modifier = Modifier
                    .fillMaxWidth()
                    .padding(14.dp),
                horizontalArrangement = Arrangement.SpaceBetween,
                verticalAlignment = Alignment.CenterVertically
            ) {
                Column(modifier = Modifier.weight(1f)) {
                    Text(
                        "🧪 Chế Độ Mô Phỏng Máy Ảo (Demo Mode)",
                        fontWeight = FontWeight.Bold,
                        color = if (isDemoMode) Color(0xFF3FB950) else Color(0xFFC9D1D9),
                        fontSize = 15.sp
                    )
                    Text(
                        if (isDemoMode) "Đang tự sinh phản hồi 4 motor để test trên máy tính"
                        else "Tắt để kết nối Bluetooth thật với ESP32 ngoài đời",
                        color = Color(0xFF8B949E),
                        fontSize = 12.sp
                    )
                }

                Switch(
                    checked = isDemoMode,
                    onCheckedChange = { btController.setDemoMode(it) }
                )
            }
        }

        // BLUETOOTH STATUS & CONTROLS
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
                    Text("📡 Trạng Thái Kết Nối", fontWeight = FontWeight.Bold, color = Color(0xFF58A6FF), fontSize = 15.sp)
                    val statusText = when (connectionState) {
                        ConnectionState.CONNECTED -> "🟢 Đã kết nối"
                        ConnectionState.CONNECTING -> "🟡 Đang kết nối..."
                        ConnectionState.DISCONNECTED -> "🔴 Chưa kết nối"
                    }
                    Text(statusText, fontWeight = FontWeight.Bold, fontSize = 14.sp)
                }

                if (connectedDeviceName != null) {
                    Text("Thiết bị: $connectedDeviceName", color = Color(0xFF79C0FF), fontSize = 13.sp)
                }

                Row(modifier = Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    Button(
                        onClick = { btController.queryStatus() },
                        colors = ButtonDefaults.buttonColors(containerColor = Color(0xFF21262D)),
                        modifier = Modifier.weight(1f)
                    ) {
                        Text("Hỏi Trạng Thái (?)", fontSize = 12.sp)
                    }

                    if (connectionState == ConnectionState.CONNECTED && !isDemoMode) {
                        OutlinedButton(
                            onClick = { btController.disconnect() },
                            colors = ButtonDefaults.outlinedButtonColors(contentColor = Color(0xFFF85149)),
                            modifier = Modifier.weight(1f)
                        ) {
                            Text("Ngắt Kết Nối", fontSize = 12.sp)
                        }
                    }
                }
            }
        }

        // PAIRED DEVICES LIST (If not demo mode)
        if (!isDemoMode) {
            Text("Danh Sách Thiết Bị Đã Ghép Nối (${pairedDevices.size})", fontWeight = FontWeight.Bold, color = Color(0xFFC9D1D9), fontSize = 14.sp)
            if (pairedDevices.isEmpty()) {
                Text("Chưa có thiết bị nào được ghép nối trong Cài đặt Bluetooth.", color = Color.Gray, fontSize = 12.sp)
            } else {
                Column(verticalArrangement = Arrangement.spacedBy(6.dp)) {
                    pairedDevices.forEach { dev ->
                        OutlinedButton(
                            onClick = { btController.connectToDevice(dev) },
                            modifier = Modifier.fillMaxWidth(),
                            shape = RoundedCornerShape(8.dp)
                        ) {
                            Row(
                                modifier = Modifier.fillMaxWidth(),
                                horizontalArrangement = Arrangement.SpaceBetween
                            ) {
                                Text(dev.name ?: "Unknown", fontWeight = FontWeight.Bold)
                                Text(dev.address, color = Color.Gray)
                            }
                        }
                    }
                }
            }
        }

        // TERMINAL LOG WINDOW
        Text("Nhật Ký Terminal (ESP32 Logs)", fontWeight = FontWeight.Bold, color = Color(0xFFC9D1D9), fontSize = 14.sp)
        Box(
            modifier = Modifier
                .fillMaxWidth()
                .weight(1f)
                .background(Color(0xFF090D13), RoundedCornerShape(8.dp))
                .padding(10.dp)
        ) {
            LazyColumn(
                state = listState,
                modifier = Modifier.fillMaxSize(),
                verticalArrangement = Arrangement.spacedBy(2.dp)
            ) {
                items(logs) { line ->
                    val color = when {
                        line.startsWith(">") -> Color(0xFF58A6FF)
                        line.contains("[OK]") -> Color(0xFF3FB950)
                        line.contains("[STOP]") || line.contains("[LỖI]") -> Color(0xFFF85149)
                        line.contains("Mô Phỏng") -> Color(0xFFE3B341)
                        else -> Color(0xFFC9D1D9)
                    }
                    Text(
                        line,
                        color = color,
                        fontSize = 11.sp,
                        fontFamily = FontFamily.Monospace,
                        lineHeight = 15.sp
                    )
                }
            }
        }

        // RAW COMMAND SENDER
        Row(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.spacedBy(8.dp),
            verticalAlignment = Alignment.CenterVertically
        ) {
            OutlinedTextField(
                value = manualCmd,
                onValueChange = { manualCmd = it },
                placeholder = { Text("Nhập lệnh (VD: 1.30, 2.40, 0, ?)...") },
                modifier = Modifier.weight(1f),
                singleLine = true
            )

            Button(
                onClick = {
                    btController.sendCommand(manualCmd)
                    manualCmd = ""
                },
                colors = ButtonDefaults.buttonColors(containerColor = Color(0xFF238636))
            ) {
                Text("Gửi")
            }
        }
    }
}
