package com.maybanbong.controller.data

import android.content.Context
import android.os.Environment
import com.maybanbong.controller.model.RawShotRecord
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import org.json.JSONArray
import java.io.File

class RawRecordRepository(private val context: Context) {
    private val fileName = "raw_shot_records.json"
    private val _records = MutableStateFlow<List<RawShotRecord>>(emptyList())
    val records: StateFlow<List<RawShotRecord>> = _records.asStateFlow()

    init {
        loadRecords()
    }

    private fun getStorageFile(): File {
        return File(context.filesDir, fileName)
    }

    fun loadRecords() {
        val file = getStorageFile()
        if (!file.exists()) {
            _records.value = emptyList()
            return
        }

        try {
            val content = file.readText()
            val jsonArray = JSONArray(content)
            val list = mutableListOf<RawShotRecord>()
            for (i in 0 until jsonArray.length()) {
                val obj = jsonArray.getJSONObject(i)
                list.add(RawShotRecord.fromJsonObject(obj))
            }
            _records.value = list
        } catch (e: Exception) {
            e.printStackTrace()
            _records.value = emptyList()
        }
    }

    private fun saveToFile(list: List<RawShotRecord>) {
        try {
            val jsonArray = JSONArray()
            list.forEach { jsonArray.put(it.toJsonObject()) }
            getStorageFile().writeText(jsonArray.toString(2))
        } catch (e: Exception) {
            e.printStackTrace()
        }
    }

    fun addRecord(record: RawShotRecord) {
        val current = _records.value.toMutableList()
        current.add(0, record)
        _records.value = current
        saveToFile(current)
    }

    fun deleteRecord(id: String) {
        val current = _records.value.filter { it.id != id }
        _records.value = current
        saveToFile(current)
    }

    fun clearAll() {
        _records.value = emptyList()
        saveToFile(emptyList())
    }

    fun exportToCsv(): File? {
        return try {
            val csvHeader = "ID,Timestamp,M1_Duty,M1_Dir,M2_Duty,M3_Duty,M4_RPM,M4_FreqHz,M4_PeriodUs,M4_Dir,RawCommand\n"
            val sb = java.lang.StringBuilder(csvHeader)
            _records.value.forEach { record ->
                sb.append(record.toCsvRow()).append("\n")
            }

            val downloadsDir = Environment.getExternalStoragePublicDirectory(Environment.DIRECTORY_DOWNLOADS)
            val file = if (downloadsDir != null && downloadsDir.exists()) {
                File(downloadsDir, "ball_shooter_raw_${System.currentTimeMillis()}.csv")
            } else {
                File(context.filesDir, "ball_shooter_raw_${System.currentTimeMillis()}.csv")
            }
            file.writeText(sb.toString())
            file
        } catch (e: Exception) {
            e.printStackTrace()
            null
        }
    }
}
