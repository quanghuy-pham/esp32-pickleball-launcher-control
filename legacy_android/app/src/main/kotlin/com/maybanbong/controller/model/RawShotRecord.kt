package com.maybanbong.controller.model

import org.json.JSONObject
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale
import java.util.UUID

data class RawShotRecord(
    val id: String = UUID.randomUUID().toString(),
    val timestampMs: Long = System.currentTimeMillis(),
    val m1Duty: Int,        // 0..255
    val m1Direction: Int,   // 1 (Thuận), -1 (Nghịch), 0 (Dừng)
    val m2Duty: Int,        // 0..255
    val m3Duty: Int,        // 0..255
    val m4Rpm: Float,       // -300..+300
    val m4FreqHz: Float,    // (abs(RPM) * 1600) / 60
    val m4PeriodUs: Long,   // 500000 / freqHz
    val m4Direction: Int,   // 1 (Đẩy lên), 0 (Hạ xuống)
    val rawCommand: String  // e.g. "1.30.0 2.45.0 3.45.0 4.60.0"
) {
    val formattedTime: String
        get() = SimpleDateFormat("HH:mm:ss", Locale.getDefault()).format(Date(timestampMs))

    fun toCsvRow(): String {
        return "$id,$formattedTime,$m1Duty,$m1Direction,$m2Duty,$m3Duty,$m4Rpm,$m4FreqHz,$m4PeriodUs,$m4Direction,\"$rawCommand\""
    }

    fun toJsonObject(): JSONObject {
        val json = JSONObject()
        json.put("id", id)
        json.put("timestampMs", timestampMs)
        json.put("m1Duty", m1Duty)
        json.put("m1Direction", m1Direction)
        json.put("m2Duty", m2Duty)
        json.put("m3Duty", m3Duty)
        json.put("m4Rpm", m4Rpm.toDouble())
        json.put("m4FreqHz", m4FreqHz.toDouble())
        json.put("m4PeriodUs", m4PeriodUs)
        json.put("m4Direction", m4Direction)
        json.put("rawCommand", rawCommand)
        return json
    }

    companion object {
        fun fromJsonObject(json: JSONObject): RawShotRecord {
            return RawShotRecord(
                id = json.optString("id", UUID.randomUUID().toString()),
                timestampMs = json.optLong("timestampMs", System.currentTimeMillis()),
                m1Duty = json.optInt("m1Duty", 0),
                m1Direction = json.optInt("m1Direction", 0),
                m2Duty = json.optInt("m2Duty", 0),
                m3Duty = json.optInt("m3Duty", 0),
                m4Rpm = json.optDouble("m4Rpm", 0.0).toFloat(),
                m4FreqHz = json.optDouble("m4FreqHz", 0.0).toFloat(),
                m4PeriodUs = json.optLong("m4PeriodUs", 0L),
                m4Direction = json.optInt("m4Direction", 0),
                rawCommand = json.optString("rawCommand", "")
            )
        }
    }
}
