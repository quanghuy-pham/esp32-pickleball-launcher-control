package com.maybanbong.controller.data

import android.content.Context
import com.maybanbong.controller.model.ShotCheckpoint
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import org.json.JSONArray
import java.io.File

class CheckpointRepository(private val context: Context) {
    private val fileName = "checkpoints.json"
    private val _checkpoints = MutableStateFlow<List<ShotCheckpoint>>(emptyList())
    val checkpoints: StateFlow<List<ShotCheckpoint>> = _checkpoints.asStateFlow()

    init {
        loadCheckpoints()
    }

    private fun getStorageFile(): File {
        return File(context.filesDir, fileName)
    }

    fun loadCheckpoints() {
        val file = getStorageFile()
        if (!file.exists()) {
            val defaults = getDefaultPresets()
            saveToFile(defaults)
            _checkpoints.value = defaults
            return
        }

        try {
            val content = file.readText()
            val jsonArray = JSONArray(content)
            val list = mutableListOf<ShotCheckpoint>()
            for (i in 0 until jsonArray.length()) {
                val obj = jsonArray.getJSONObject(i)
                list.add(ShotCheckpoint.fromJsonObject(obj))
            }
            _checkpoints.value = list
        } catch (e: Exception) {
            e.printStackTrace()
            val defaults = getDefaultPresets()
            _checkpoints.value = defaults
        }
    }

    private fun saveToFile(list: List<ShotCheckpoint>) {
        try {
            val jsonArray = JSONArray()
            list.forEach { jsonArray.put(it.toJsonObject()) }
            getStorageFile().writeText(jsonArray.toString(2))
        } catch (e: Exception) {
            e.printStackTrace()
        }
    }

    fun addCheckpoint(checkpoint: ShotCheckpoint) {
        val current = _checkpoints.value.toMutableList()
        current.add(0, checkpoint)
        _checkpoints.value = current
        saveToFile(current)
    }

    fun updateCheckpoint(checkpoint: ShotCheckpoint) {
        val current = _checkpoints.value.map {
            if (it.id == checkpoint.id) checkpoint else it
        }
        _checkpoints.value = current
        saveToFile(current)
    }

    fun deleteCheckpoint(id: String) {
        val current = _checkpoints.value.filter { it.id != id }
        _checkpoints.value = current
        saveToFile(current)
    }

    fun exportToJson(): String {
        val jsonArray = JSONArray()
        _checkpoints.value.forEach { jsonArray.put(it.toJsonObject()) }
        return jsonArray.toString(2)
    }

    fun importFromJson(jsonStr: String): Boolean {
        return try {
            val jsonArray = JSONArray(jsonStr)
            val list = mutableListOf<ShotCheckpoint>()
            for (i in 0 until jsonArray.length()) {
                val obj = jsonArray.getJSONObject(i)
                list.add(ShotCheckpoint.fromJsonObject(obj))
            }
            if (list.isNotEmpty()) {
                _checkpoints.value = list
                saveToFile(list)
                true
            } else false
        } catch (e: Exception) {
            e.printStackTrace()
            false
        }
    }

    private fun getDefaultPresets(): List<ShotCheckpoint> {
        return listOf(
            ShotCheckpoint(
                name = "Bắn thẳng chuẩn (30%)",
                m1FeederPct = 25f,
                m2Wheel1Pct = 30f,
                m3Wheel2Pct = 30f,
                m4StepperRpm = 0f,
                tags = listOf("Cơ bản", "Bóng thẳng"),
                trajectoryNotes = "Bóng rơi giữa bàn, tốc độ vừa phải, dễ tập chặn đẩy."
            ),
            ShotCheckpoint(
                name = "Xoáy cắm Topspin (45% / 25%)",
                m1FeederPct = 30f,
                m2Wheel1Pct = 45f,
                m3Wheel2Pct = 25f,
                m4StepperRpm = 25f,
                tags = listOf("Topspin", "Xoáy cắm"),
                trajectoryNotes = "Bánh trên quay nhanh hơn, bóng cắm nhanh xuống bàn khi chạm đất."
            ),
            ShotCheckpoint(
                name = "Xoáy chìm Backspin (25% / 45%)",
                m1FeederPct = 25f,
                m2Wheel1Pct = 25f,
                m3Wheel2Pct = 45f,
                m4StepperRpm = -20f,
                tags = listOf("Backspin", "Xoáy chìm"),
                trajectoryNotes = "Bánh dưới quay nhanh hơn, bóng bay thấp lùi lại sát lưới."
            ),
            ShotCheckpoint(
                name = "Bóng bổng cuối bàn (Nâng con lăn)",
                m1FeederPct = 20f,
                m2Wheel1Pct = 50f,
                m3Wheel2Pct = 50f,
                m4StepperRpm = 60f,
                tags = listOf("Bóng bổng", "Nâng góc"),
                trajectoryNotes = "Trục vít đẩy con lăn lên cao, bóng bay bổng tầm xa cuối bàn."
            ),
            ShotCheckpoint(
                name = "Đảo chiều gỡ kẹt phễu",
                m1FeederPct = -35f,
                m2Wheel1Pct = 0f,
                m3Wheel2Pct = 0f,
                m4StepperRpm = 0f,
                tags = listOf("Gỡ kẹt", "Khẩn cấp"),
                trajectoryNotes = "Đảo chiều phễu cấp bóng để nhả bóng kẹt ra khỏi phễu."
            )
        )
    }
}
