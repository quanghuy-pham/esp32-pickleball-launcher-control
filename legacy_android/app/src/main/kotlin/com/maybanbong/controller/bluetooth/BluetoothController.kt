package com.maybanbong.controller.bluetooth

import android.annotation.SuppressLint
import android.bluetooth.BluetoothAdapter
import android.bluetooth.BluetoothDevice
import android.bluetooth.BluetoothManager
import android.bluetooth.BluetoothSocket
import android.content.Context
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.delay
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.isActive
import kotlinx.coroutines.launch
import java.io.InputStream
import java.io.OutputStream
import java.util.UUID

enum class ConnectionState {
    DISCONNECTED,
    CONNECTING,
    CONNECTED
}

data class TelemetryState(
    val m1FeederCurrent: Float = 0f,
    val m1FeederTarget: Float = 0f,
    val m2Wheel1Current: Float = 0f,
    val m2Wheel1Target: Float = 0f,
    val m3Wheel2Current: Float = 0f,
    val m3Wheel2Target: Float = 0f,
    val m4StepperCurrent: Float = 0f,
    val m4StepperTarget: Float = 0f
)

class BluetoothController(private val context: Context) {
    companion object {
        val SPP_UUID: UUID = UUID.fromString("00001101-0000-1000-8000-00805F9B34FB")
        const val DEFAULT_ESP32_NAME = "MayBanBong_BT"
    }

    private val bluetoothManager = context.getSystemService(Context.BLUETOOTH_SERVICE) as? BluetoothManager
    private val bluetoothAdapter: BluetoothAdapter? = bluetoothManager?.adapter

    private val scope = CoroutineScope(Dispatchers.IO)
    private var connectJob: Job? = null
    private var readJob: Job? = null
    private var mockJob: Job? = null

    private var socket: BluetoothSocket? = null
    private var outputStream: OutputStream? = null
    private var inputStream: InputStream? = null

    private val _connectionState = MutableStateFlow(ConnectionState.DISCONNECTED)
    val connectionState: StateFlow<ConnectionState> = _connectionState.asStateFlow()

    private val _connectedDeviceName = MutableStateFlow<String?>(null)
    val connectedDeviceName: StateFlow<String?> = _connectedDeviceName.asStateFlow()

    private val _isDemoMode = MutableStateFlow(true) // Default to true so user can test on emulator immediately
    val isDemoMode: StateFlow<Boolean> = _isDemoMode.asStateFlow()

    private val _telemetry = MutableStateFlow(TelemetryState())
    val telemetry: StateFlow<TelemetryState> = _telemetry.asStateFlow()

    private val _logs = MutableStateFlow<List<String>>(listOf(">> Khởi động hệ thống điều khiển bóng..."))
    val logs: StateFlow<List<String>> = _logs.asStateFlow()

    init {
        // Start simulated telemetry loop
        startMockLoop()
    }

    fun setDemoMode(enabled: Boolean) {
        _isDemoMode.value = enabled
        if (enabled) {
            disconnect()
            _connectionState.value = ConnectionState.CONNECTED
            _connectedDeviceName.value = "MayBanBong_BT (Mô Phỏng)"
            addLog(">> Đã bật Chế độ Mô phỏng (Demo Mode) cho máy ảo.")
        } else {
            _connectionState.value = ConnectionState.DISCONNECTED
            _connectedDeviceName.value = null
            addLog(">> Đã tắt Chế độ Mô phỏng. Sẵn sàng kết nối Bluetooth thật.")
        }
    }

    @SuppressLint("MissingPermission")
    fun getPairedDevices(): List<BluetoothDevice> {
        return try {
            bluetoothAdapter?.bondedDevices?.toList() ?: emptyList()
        } catch (e: Exception) {
            emptyList()
        }
    }

    @SuppressLint("MissingPermission")
    fun connectToDevice(device: BluetoothDevice) {
        if (_isDemoMode.value) {
            _connectionState.value = ConnectionState.CONNECTED
            _connectedDeviceName.value = "${device.name ?: "Thiết bị"} (Mô Phỏng)"
            addLog(">> Kết nối giả lập tới ${device.name ?: device.address}")
            return
        }

        disconnect()
        _connectionState.value = ConnectionState.CONNECTING
        addLog(">> Đang kết nối tới ${device.name ?: device.address}...")

        connectJob = scope.launch {
            try {
                bluetoothAdapter?.cancelDiscovery()
                val newSocket = device.createRfcommSocketToServiceRecord(SPP_UUID)
                newSocket.connect()
                socket = newSocket
                outputStream = newSocket.outputStream
                inputStream = newSocket.inputStream

                _connectionState.value = ConnectionState.CONNECTED
                _connectedDeviceName.value = device.name ?: device.address
                addLog(">> [OK] Đã kết nối thành công tới ${device.name ?: device.address}")

                startReading(inputStream!!)
            } catch (e: Exception) {
                e.printStackTrace()
                _connectionState.value = ConnectionState.DISCONNECTED
                _connectedDeviceName.value = null
                addLog(">> [LỖI] Không thể kết nối: ${e.message}")
                disconnect()
            }
        }
    }

    fun disconnect() {
        connectJob?.cancel()
        readJob?.cancel()
        try {
            outputStream?.close()
            inputStream?.close()
            socket?.close()
        } catch (e: Exception) {
            e.printStackTrace()
        }
        socket = null
        outputStream = null
        inputStream = null
        if (!_isDemoMode.value) {
            _connectionState.value = ConnectionState.DISCONNECTED
            _connectedDeviceName.value = null
        }
    }

    fun sendCommand(cmd: String) {
        val trimmed = cmd.trim()
        if (trimmed.isEmpty()) return

        addLog("> $trimmed")

        if (_isDemoMode.value) {
            processMockCommand(trimmed)
            return
        }

        scope.launch {
            try {
                outputStream?.write((trimmed + "\n").toByteArray())
                outputStream?.flush()
            } catch (e: Exception) {
                addLog(">> [LỖI GỬI]: ${e.message}")
            }
        }
    }

    fun sendMotorCommand(motorId: Int, value: Float) {
        val formattedVal = String.format(java.util.Locale.US, "%.1f", value)
        sendCommand("$motorId.$formattedVal")
    }

    fun sendMultiMotorCommand(m1: Float, m2: Float, m3: Float, m4: Float) {
        val fM1 = String.format(java.util.Locale.US, "%.1f", m1)
        val fM2 = String.format(java.util.Locale.US, "%.1f", m2)
        val fM3 = String.format(java.util.Locale.US, "%.1f", m3)
        val fM4 = String.format(java.util.Locale.US, "%.1f", m4)
        sendCommand("1.$fM1 2.$fM2 3.$fM3 4.$fM4")
    }

    fun sendStopAll() {
        sendCommand("0")
    }

    fun queryStatus() {
        sendCommand("?")
    }

    private fun addLog(line: String) {
        val current = _logs.value.toMutableList()
        current.add(line)
        if (current.size > 80) {
            current.removeAt(0)
        }
        _logs.value = current
    }

    private fun startReading(stream: InputStream) {
        readJob = scope.launch {
            val reader = stream.bufferedReader()
            try {
                while (isActive) {
                    val line = reader.readLine() ?: break
                    addLog(line)
                    parseTelemetryLine(line)
                }
            } catch (e: Exception) {
                if (isActive) {
                    addLog(">> [MẤT KẾT NỐI] ${e.message}")
                    _connectionState.value = ConnectionState.DISCONNECTED
                }
            }
        }
    }

    private fun parseTelemetryLine(line: String) {
        // Parse ESP32 output format:
        // [M1 - Pheu JGB37]   Muc tieu:   30.0 %   | Hien tai:   25.0 %
        try {
            if (line.contains("[M1") && line.contains("Muc tieu:")) {
                val target = line.substringAfter("Muc tieu:").substringBefore("%").trim().toFloatOrNull() ?: 0f
                val current = line.substringAfter("Hien tai:").substringBefore("%").trim().toFloatOrNull() ?: 0f
                _telemetry.value = _telemetry.value.copy(m1FeederTarget = target, m1FeederCurrent = current)
            } else if (line.contains("[M2") && line.contains("Muc tieu:")) {
                val target = line.substringAfter("Muc tieu:").substringBefore("%").trim().toFloatOrNull() ?: 0f
                val current = line.substringAfter("Hien tai:").substringBefore("%").trim().toFloatOrNull() ?: 0f
                _telemetry.value = _telemetry.value.copy(m2Wheel1Target = target, m2Wheel1Current = current)
            } else if (line.contains("[M3") && line.contains("Muc tieu:")) {
                val target = line.substringAfter("Muc tieu:").substringBefore("%").trim().toFloatOrNull() ?: 0f
                val current = line.substringAfter("Hien tai:").substringBefore("%").trim().toFloatOrNull() ?: 0f
                _telemetry.value = _telemetry.value.copy(m3Wheel2Target = target, m3Wheel2Current = current)
            } else if (line.contains("[M4") && line.contains("Muc tieu:")) {
                val target = line.substringAfter("Muc tieu:").substringBefore("RPM").trim().toFloatOrNull() ?: 0f
                val current = line.substringAfter("Hien tai:").substringBefore("RPM").trim().toFloatOrNull() ?: 0f
                _telemetry.value = _telemetry.value.copy(m4StepperTarget = target, m4StepperCurrent = current)
            }
        } catch (e: Exception) {
            // Ignore parsing error
        }
    }

    private fun processMockCommand(line: String) {
        val tokens = line.split(" ", ",", ";").filter { it.isNotBlank() }
        for (token in tokens) {
            when {
                token.equals("0", ignoreCase = true) || token.equals("stop", ignoreCase = true) -> {
                    _telemetry.value = _telemetry.value.copy(
                        m1FeederTarget = 0f,
                        m2Wheel1Target = 0f,
                        m3Wheel2Target = 0f,
                        m4StepperTarget = 0f
                    )
                    addLog(">> [STOP] Đã dừng tất cả motor (Mô phỏng giảm tốc mượt...)")
                }
                token.equals("?", ignoreCase = true) || token.equals("status", ignoreCase = true) -> {
                    addLog("---------------- TRẠNG THÁI MÔ PHỎNG ----------------")
                    addLog(" [M1 - Phễu JGB37]   Mục tiêu: ${_telemetry.value.m1FeederTarget}% | Hiện tại: ${_telemetry.value.m1FeederCurrent}%")
                    addLog(" [M2 - Bánh bắn 1]   Mục tiêu: ${_telemetry.value.m2Wheel1Target}% | Hiện tại: ${_telemetry.value.m2Wheel1Current}%")
                    addLog(" [M3 - Bánh bắn 2]   Mục tiêu: ${_telemetry.value.m3Wheel2Target}% | Hiện tại: ${_telemetry.value.m3Wheel2Current}%")
                    addLog(" [M4 - Trục vít  ]   Mục tiêu: ${_telemetry.value.m4StepperTarget} RPM | Hiện tại: ${_telemetry.value.m4StepperCurrent} RPM")
                    addLog("-------------------------------------------------------")
                }
                token.contains(".") -> {
                    val parts = token.split(".")
                    val motorId = parts[0].toIntOrNull()
                    val value = parts.getOrNull(1)?.toFloatOrNull()
                    if (motorId != null && value != null) {
                        when (motorId) {
                            1 -> {
                                _telemetry.value = _telemetry.value.copy(m1FeederTarget = value)
                                addLog(">> [OK] Motor 1 (Phễu) -> Mục tiêu: $value %")
                            }
                            2 -> {
                                _telemetry.value = _telemetry.value.copy(m2Wheel1Target = value.coerceAtLeast(0f))
                                addLog(">> [OK] Motor 2 (Bánh 1) -> Mục tiêu: $value %")
                            }
                            3 -> {
                                _telemetry.value = _telemetry.value.copy(m3Wheel2Target = value.coerceAtLeast(0f))
                                addLog(">> [OK] Motor 3 (Bánh 2) -> Mục tiêu: $value %")
                            }
                            4 -> {
                                _telemetry.value = _telemetry.value.copy(m4StepperTarget = value)
                                addLog(">> [OK] Motor 4 (Stepper Con Lăn) -> Mục tiêu: $value RPM")
                            }
                        }
                    }
                }
            }
        }
    }

    private fun startMockLoop() {
        mockJob = scope.launch {
            while (isActive) {
                delay(80)
                if (_isDemoMode.value) {
                    val t = _telemetry.value
                    // Soft ramp towards target
                    val m1 = moveTowards(t.m1FeederCurrent, t.m1FeederTarget, 5f)
                    val m2 = moveTowards(t.m2Wheel1Current, t.m2Wheel1Target, 4f)
                    val m3 = moveTowards(t.m3Wheel2Current, t.m3Wheel2Target, 4f)
                    val m4 = moveTowards(t.m4StepperCurrent, t.m4StepperTarget, 10f)
                    if (m1 != t.m1FeederCurrent || m2 != t.m2Wheel1Current || m3 != t.m3Wheel2Current || m4 != t.m4StepperCurrent) {
                        _telemetry.value = t.copy(
                            m1FeederCurrent = m1,
                            m2Wheel1Current = m2,
                            m3Wheel2Current = m3,
                            m4StepperCurrent = m4
                        )
                    }
                }
            }
        }
    }

    private fun moveTowards(current: Float, target: Float, maxStep: Float): Float {
        val diff = target - current
        return if (Math.abs(diff) <= maxStep) {
            target
        } else {
            current + Math.signum(diff) * maxStep
        }
    }
}
