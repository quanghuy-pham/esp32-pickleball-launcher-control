package com.maybanbong.controller

import android.Manifest
import android.os.Build
import android.os.Bundle
import android.widget.Toast
import androidx.activity.ComponentActivity
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.maybanbong.controller.bluetooth.BluetoothController
import com.maybanbong.controller.bluetooth.ConnectionState
import com.maybanbong.controller.data.RawRecordRepository
import com.maybanbong.controller.model.RawShotRecord
import com.maybanbong.controller.ui.components.VerticalFader
import com.maybanbong.controller.ui.theme.MayBanBongControllerTheme
import kotlin.math.abs
import kotlin.math.roundToInt

class MainActivity : ComponentActivity() {
    private lateinit var btController: BluetoothController
    private lateinit var rawRepo: RawRecordRepository

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        btController = BluetoothController(this)
        rawRepo = RawRecordRepository(this)

        enableEdgeToEdge()
        setContent {
            MayBanBongControllerTheme {
                Surface(modifier = Modifier.fillMaxSize(), color = Color(0xFF090D13)) {
                    RawDataCollectorScreen(btController, rawRepo)
                }
            }
        }
    }

    override fun onDestroy() {
        super.onDestroy()
        btController.disconnect()
    }
}

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun RawDataCollectorScreen(
    btController: BluetoothController,
    rawRepo: RawRecordRepository
) {
    val context = LocalContext.current
    val connectionState by btController.connectionState.collectAsState()
    val isDemoMode by btController.isDemoMode.collectAsState()
    val rawRecords by rawRepo.records.collectAsState()
    val scrollState = rememberScrollState()

    // 4 Motor runtime target values
    var m1Val by remember { mutableFloatStateOf(0f) }
    var m2Val by remember { mutableFloatStateOf(0f) }
    var m3Val by remember { mutableFloatStateOf(0f) }
    var m4Val by remember { mutableFloatStateOf(0f) }

    // Request Bluetooth permissions
    val permissionLauncher = rememberLauncherForActivityResult(
        contract = ActivityResultContracts.RequestMultiplePermissions()
    ) { }

    LaunchedEffect(Unit) {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S) {
            permissionLauncher.launch(
                arrayOf(
                    Manifest.permission.BLUETOOTH_CONNECT,
                    Manifest.permission.BLUETOOTH_SCAN,
                    Manifest.permission.ACCESS_FINE_LOCATION
                )
            )
        } else {
            permissionLauncher.launch(
                arrayOf(
                    Manifest.permission.ACCESS_FINE_LOCATION,
                    Manifest.permission.BLUETOOTH,
                    Manifest.permission.BLUETOOTH_ADMIN
                )
            )
        }
    }

    Scaffold(
        topBar = {
            TopAppBar(
                title = {
                    Row(
                        modifier = Modifier.fillMaxWidth(),
                        horizontalArrangement = Arrangement.SpaceBetween,
                        verticalAlignment = Alignment.CenterVertically
                    ) {
                        Column {
                            Text(
                                "📊 THU THẬP DỮ LIỆU BẮN BÓNG",
                                fontWeight = FontWeight.Black,
                                fontSize = 15.sp,
                                color = Color(0xFF58A6FF)
                            )
                            Text(
                                "4 Fader Toàn Màn Hình • Kéo Lên Để Chụp",
                                fontSize = 11.sp,
                                color = Color(0xFF8B949E)
                            )
                        }

                        // Demo Mode / Connection Tag
                        Surface(
                            color = if (isDemoMode) Color(0xFF238636) else when (connectionState) {
                                ConnectionState.CONNECTED -> Color(0xFF1F6FEB)
                                ConnectionState.CONNECTING -> Color(0xFF9E6A03)
                                ConnectionState.DISCONNECTED -> Color(0xFFDA3633)
                            },
                            shape = RoundedCornerShape(8.dp),
                            modifier = Modifier.padding(end = 8.dp)
                        ) {
                            Text(
                                if (isDemoMode) "🧪 MÔ PHỎNG" else when (connectionState) {
                                    ConnectionState.CONNECTED -> "BT KẾT NỐI"
                                    ConnectionState.CONNECTING -> "ĐANG NỐI..."
                                    ConnectionState.DISCONNECTED -> "CHƯA NỐI"
                                },
                                color = Color.White,
                                fontSize = 11.sp,
                                fontWeight = FontWeight.Bold,
                                modifier = Modifier.padding(horizontal = 8.dp, vertical = 4.dp)
                            )
                        }
                    }
                },
                colors = TopAppBarDefaults.topAppBarColors(containerColor = Color(0xFF161B22))
            )
        }
    ) { innerPadding ->
        Column(
            modifier = Modifier
                .fillMaxSize()
                .padding(innerPadding)
                .background(Color(0xFF090D13))
                .verticalScroll(scrollState)
                .padding(horizontal = 10.dp, vertical = 8.dp),
            verticalArrangement = Arrangement.spacedBy(14.dp)
        ) {

            // =========================================================================
            // PART 1: 4 TALL VERTICAL FADERS (FULL-SCREEN MIXER TOUCH ZONE)
            // =========================================================================
            Text(
                "ĐIỀU KHIỂN 4 MOTOR BẰNG NGÓN TAY (FADERS)",
                fontWeight = FontWeight.Bold,
                fontSize = 11.sp,
                color = Color(0xFF8B949E)
            )

            Row(
                modifier = Modifier
                    .fillMaxWidth()
                    .height(490.dp),
                horizontalArrangement = Arrangement.spacedBy(8.dp)
            ) {
                // FADER 1: M1 PHỄU CẤP BÓNG
                val m1Abs = abs(m1Val)
                val m1Duty = ((m1Abs / 100f) * 255f).roundToInt()
                val m1Dir = if (m1Val > 0f) "Thuận (+1)" else if (m1Val < 0f) "Nghịch (-1)" else "0"
                VerticalFader(
                    title = "M1: Phễu",
                    subtitle = "JGB37-520",
                    value = m1Val,
                    minVal = -100f,
                    maxVal = 100f,
                    color = Color(0xFF388BFD),
                    displayValue = "${m1Val.roundToInt()}%",
                    rawDetail = "Duty: $m1Duty\n$m1Dir",
                    modifier = Modifier.weight(1f),
                    onValueChange = {
                        m1Val = it
                        btController.sendMotorCommand(1, it)
                    },
                    onResetZero = {
                        m1Val = 0f
                        btController.sendMotorCommand(1, 0f)
                    }
                )

                // FADER 2: M2 BÁNH BẮN 1
                val m2Duty = ((m2Val / 100f) * 255f).roundToInt()
                VerticalFader(
                    title = "M2: Bánh 1",
                    subtitle = "DC 895 #1",
                    value = m2Val,
                    minVal = 0f,
                    maxVal = 100f,
                    color = Color(0xFF58A6FF),
                    displayValue = "${m2Val.roundToInt()}%",
                    rawDetail = "PWM Duty\n$m2Duty / 255",
                    modifier = Modifier.weight(1f),
                    onValueChange = {
                        m2Val = it
                        btController.sendMotorCommand(2, it)
                    },
                    onResetZero = {
                        m2Val = 0f
                        btController.sendMotorCommand(2, 0f)
                    }
                )

                // FADER 3: M3 BÁNH BẮN 2
                val m3Duty = ((m3Val / 100f) * 255f).roundToInt()
                VerticalFader(
                    title = "M3: Bánh 2",
                    subtitle = "DC 895 #2",
                    value = m3Val,
                    minVal = 0f,
                    maxVal = 100f,
                    color = Color(0xFF3FB950),
                    displayValue = "${m3Val.roundToInt()}%",
                    rawDetail = "PWM Duty\n$m3Duty / 255",
                    modifier = Modifier.weight(1f),
                    onValueChange = {
                        m3Val = it
                        btController.sendMotorCommand(3, it)
                    },
                    onResetZero = {
                        m3Val = 0f
                        btController.sendMotorCommand(3, 0f)
                    }
                )

                // FADER 4: M4 STEPPER CON LĂN TRỤC VÍT (2 CHIỀU)
                val m4Abs = abs(m4Val)
                val m4Freq = ((m4Abs * 1600f) / 60f).roundToInt()
                val m4DirText = if (m4Val > 0f) "ĐẨY LÊN (1)" else if (m4Val < 0f) "HẠ XUỐNG (0)" else "DỪNG"
                VerticalFader(
                    title = "M4: Con lăn",
                    subtitle = "Nema 17",
                    value = m4Val,
                    minVal = -300f,
                    maxVal = 300f,
                    color = Color(0xFFD29922),
                    displayValue = "${m4Val.roundToInt()} RPM",
                    rawDetail = "$m4Freq Hz\n$m4DirText",
                    modifier = Modifier.weight(1f),
                    onValueChange = {
                        m4Val = it
                        btController.sendMotorCommand(4, it)
                    },
                    onResetZero = {
                        m4Val = 0f
                        btController.sendMotorCommand(4, 0f)
                    }
                )
            }

            // Scroll Cue Indicator
            Box(
                modifier = Modifier
                    .fillMaxWidth()
                    .padding(vertical = 4.dp),
                contentAlignment = Alignment.Center
            ) {
                Text(
                    "🔽 KÉO LÊN ĐỂ CHỤP SNAPSHOT RAW & DỪNG TẤT CẢ 🔽",
                    color = Color(0xFF8B949E),
                    fontSize = 11.sp,
                    fontWeight = FontWeight.Bold
                )
            }

            // =========================================================================
            // PART 2: SCROLL-UP ACTIONS (DỪNG & CHỤP RAW SNAPSHOT)
            // =========================================================================
            ElevatedCard(
                colors = CardDefaults.elevatedCardColors(containerColor = Color(0xFF161B22)),
                shape = RoundedCornerShape(16.dp),
                modifier = Modifier.fillMaxWidth()
            ) {
                Column(
                    modifier = Modifier.padding(14.dp),
                    verticalArrangement = Arrangement.spacedBy(12.dp)
                ) {
                    Text(
                        "VÙNG THAO TÁC AN TOÀN (CHỐNG BẤM NHẦM KHI GẠT THANH)",
                        fontWeight = FontWeight.Bold,
                        fontSize = 11.sp,
                        color = Color(0xFF8B949E)
                    )

                    Row(
                        modifier = Modifier.fillMaxWidth(),
                        horizontalArrangement = Arrangement.spacedBy(10.dp)
                    ) {
                        // NÚT DỪNG TẤT CẢ
                        Button(
                            onClick = {
                                m1Val = 0f
                                m2Val = 0f
                                m3Val = 0f
                                m4Val = 0f
                                btController.sendStopAll()
                            },
                            colors = ButtonDefaults.buttonColors(containerColor = Color(0xFFDA3633)),
                            shape = RoundedCornerShape(12.dp),
                            modifier = Modifier
                                .weight(1f)
                                .height(56.dp)
                        ) {
                            Text(
                                "🛑 DỪNG TẤT CẢ",
                                color = Color.White,
                                fontSize = 14.sp,
                                fontWeight = FontWeight.Black
                            )
                        }

                        // NÚT CHỤP SNAPSHOT RAW
                        Button(
                            onClick = {
                                val abs1 = abs(m1Val)
                                val d1 = ((abs1 / 100f) * 255f).roundToInt()
                                val dir1 = if (m1Val > 0f) 1 else if (m1Val < 0f) -1 else 0

                                val d2 = ((m2Val / 100f) * 255f).roundToInt()
                                val d3 = ((m3Val / 100f) * 255f).roundToInt()

                                val abs4 = abs(m4Val)
                                val f4 = (abs4 * 1600f) / 60f
                                val p4 = if (f4 > 0f) (500000f / f4).toLong() else 0L
                                val dir4 = if (m4Val >= 0f) 1 else 0

                                val cmd = "1.${m1Val.roundToInt()} 2.${m2Val.roundToInt()} 3.${m3Val.roundToInt()} 4.${m4Val.roundToInt()}"

                                val record = RawShotRecord(
                                    m1Duty = d1,
                                    m1Direction = dir1,
                                    m2Duty = d2,
                                    m3Duty = d3,
                                    m4Rpm = m4Val,
                                    m4FreqHz = f4,
                                    m4PeriodUs = p4,
                                    m4Direction = dir4,
                                    rawCommand = cmd
                                )

                                rawRepo.addRecord(record)
                                Toast.makeText(context, "📸 Đã lưu Raw Record lúc ${record.formattedTime}", Toast.LENGTH_SHORT).show()
                            },
                            colors = ButtonDefaults.buttonColors(containerColor = Color(0xFF8957E5)),
                            shape = RoundedCornerShape(12.dp),
                            modifier = Modifier
                                .weight(1.2f)
                                .height(56.dp)
                        ) {
                            Text(
                                "📸 CHỤP SNAPSHOT RAW",
                                color = Color.White,
                                fontSize = 14.sp,
                                fontWeight = FontWeight.Black
                            )
                        }
                    }

                    // =========================================================================
                    // PART 3: RAW DATA RECORDS TABLE
                    // =========================================================================
                    Divider(color = Color(0xFF30363D))

                    Row(
                        modifier = Modifier.fillMaxWidth(),
                        horizontalArrangement = Arrangement.SpaceBetween,
                        verticalAlignment = Alignment.CenterVertically
                    ) {
                        Text(
                            "Dữ liệu Raw Đã Thu Thập (${rawRecords.size} bản ghi)",
                            fontWeight = FontWeight.Bold,
                            color = Color(0xFFC9D1D9),
                            fontSize = 13.sp
                        )

                        Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                            OutlinedButton(
                                onClick = {
                                    val file = rawRepo.exportToCsv()
                                    if (file != null) {
                                        Toast.makeText(context, "Đã xuất CSV: ${file.name}", Toast.LENGTH_LONG).show()
                                    } else {
                                        Toast.makeText(context, "Lỗi khi xuất CSV", Toast.LENGTH_SHORT).show()
                                    }
                                },
                                contentPadding = PaddingValues(horizontal = 8.dp, vertical = 4.dp),
                                shape = RoundedCornerShape(8.dp)
                            ) {
                                Text("📥 Xuất CSV", fontSize = 11.sp, color = Color(0xFF3FB950))
                            }

                            OutlinedButton(
                                onClick = { rawRepo.clearAll() },
                                contentPadding = PaddingValues(horizontal = 8.dp, vertical = 4.dp),
                                shape = RoundedCornerShape(8.dp)
                            ) {
                                Text("Xóa Hết", fontSize = 11.sp, color = Color(0xFFF85149))
                            }
                        }
                    }

                    if (rawRecords.isEmpty()) {
                        Box(
                            modifier = Modifier
                                .fillMaxWidth()
                                .height(90.dp),
                            contentAlignment = Alignment.Center
                        ) {
                            Text(
                                "Chưa có bản ghi nào.\nGạt 4 thanh và bấm 'CHỤP SNAPSHOT RAW' để lưu.",
                                color = Color.Gray,
                                fontSize = 12.sp,
                                textAlign = androidx.compose.ui.text.style.TextAlign.Center
                            )
                        }
                    } else {
                        Column(
                            modifier = Modifier.fillMaxWidth(),
                            verticalArrangement = Arrangement.spacedBy(6.dp)
                        ) {
                            rawRecords.take(15).forEach { r ->
                                Surface(
                                    color = Color(0xFF0D1117),
                                    shape = RoundedCornerShape(8.dp),
                                    border = androidx.compose.foundation.BorderStroke(1.dp, Color(0xFF30363D))
                                ) {
                                    Row(
                                        modifier = Modifier
                                            .fillMaxWidth()
                                            .padding(8.dp),
                                        horizontalArrangement = Arrangement.SpaceBetween,
                                        verticalAlignment = Alignment.CenterVertically
                                    ) {
                                        Column(modifier = Modifier.weight(1f)) {
                                            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                                                Text(r.formattedTime, color = Color.Gray, fontSize = 11.sp, fontFamily = FontFamily.Monospace)
                                                Text("Cmd: ${r.rawCommand}", color = Color(0xFF58A6FF), fontSize = 11.sp, fontFamily = FontFamily.Monospace, fontWeight = FontWeight.Bold)
                                            }
                                            Text(
                                                "M1: ${r.m1Duty} (DIR:${r.m1Direction}) | M2: ${r.m2Duty} | M3: ${r.m3Duty} | M4: ${r.m4FreqHz.roundToInt()}Hz (DIR:${r.m4Direction})",
                                                color = Color(0xFF3FB950),
                                                fontSize = 11.sp,
                                                fontFamily = FontFamily.Monospace
                                            )
                                        }

                                        IconButton(
                                            onClick = { rawRepo.deleteRecord(r.id) },
                                            modifier = Modifier.size(28.dp)
                                        ) {
                                            Text("✕", color = Color(0xFFF85149), fontSize = 14.sp)
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            Spacer(modifier = Modifier.height(18.dp))
        }
    }
}
