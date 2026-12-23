package com.maybanbong.controller.model

import org.json.JSONArray
import org.json.JSONObject
import java.util.UUID

data class ShotCheckpoint(
    val id: String = UUID.randomUUID().toString(),
    val name: String,
    val m1FeederPct: Float,    // -100 to 100%
    val m2Wheel1Pct: Float,    // 0 to 100%
    val m3Wheel2Pct: Float,    // 0 to 100%
    val m4StepperRpm: Float,   // -300 to 300 RPM
    val tags: List<String> = emptyList(),
    val trajectoryNotes: String = "",
    val timestamp: Long = System.currentTimeMillis()
) {
    fun toJsonObject(): JSONObject {
        val json = JSONObject()
        json.put("id", id)
        json.put("name", name)
        json.put("m1FeederPct", m1FeederPct.toDouble())
        json.put("m2Wheel1Pct", m2Wheel1Pct.toDouble())
        json.put("m3Wheel2Pct", m3Wheel2Pct.toDouble())
        json.put("m4StepperRpm", m4StepperRpm.toDouble())
        val tagArray = JSONArray()
        tags.forEach { tagArray.put(it) }
        json.put("tags", tagArray)
        json.put("trajectoryNotes", trajectoryNotes)
        json.put("timestamp", timestamp)
        return json
    }

    companion object {
        fun fromJsonObject(json: JSONObject): ShotCheckpoint {
            val tagsList = mutableListOf<String>()
            val tagArray = json.optJSONArray("tags")
            if (tagArray != null) {
                for (i in 0 until tagArray.length()) {
                    tagsList.add(tagArray.getString(i))
                }
            }
            return ShotCheckpoint(
                id = json.optString("id", UUID.randomUUID().toString()),
                name = json.optString("name", "Cú bắn chưa đặt tên"),
                m1FeederPct = json.optDouble("m1FeederPct", 0.0).toFloat(),
                m2Wheel1Pct = json.optDouble("m2Wheel1Pct", 0.0).toFloat(),
                m3Wheel2Pct = json.optDouble("m3Wheel2Pct", 0.0).toFloat(),
                m4StepperRpm = json.optDouble("m4StepperRpm", 0.0).toFloat(),
                tags = tagsList,
                trajectoryNotes = json.optString("trajectoryNotes", ""),
                timestamp = json.optLong("timestamp", System.currentTimeMillis())
            )
        }
    }
}
