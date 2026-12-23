package com.maybanbong.controller.ui.components

import androidx.compose.foundation.background
import androidx.compose.foundation.gestures.detectDragGestures
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.draw.shadow
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp

@Composable
fun VerticalFader(
    title: String,
    subtitle: String,
    value: Float,           // current value
    minVal: Float,          // minimum value (e.g. -100 or 0 or -300)
    maxVal: Float,          // maximum value (e.g. 100 or 300)
    color: Color,
    displayValue: String,
    rawDetail: String,
    modifier: Modifier = Modifier,
    onValueChange: (Float) -> Unit,
    onResetZero: () -> Unit
) {
    Column(
        modifier = modifier
            .fillMaxHeight()
            .background(Color(0xFF161B22), RoundedCornerShape(16.dp))
            .padding(vertical = 12.dp, horizontal = 6.dp),
        horizontalAlignment = Alignment.CenterHorizontally,
        verticalArrangement = Arrangement.SpaceBetween
    ) {
        // Label Header
        Column(horizontalAlignment = Alignment.CenterHorizontally) {
            Text(title, fontWeight = FontWeight.Black, fontSize = 13.sp, color = color)
            Text(subtitle, fontSize = 10.sp, color = Color(0xFF8B949E))
            Spacer(modifier = Modifier.height(6.dp))
            Text(
                displayValue,
                fontWeight = FontWeight.Bold,
                fontSize = 15.sp,
                color = Color.White,
                fontFamily = FontFamily.Monospace
            )
        }

        // TACTILE VERTICAL TRACK
        BoxWithConstraints(
            modifier = Modifier
                .weight(1f)
                .width(62.dp)
                .padding(vertical = 8.dp)
                .clip(RoundedCornerShape(14.dp))
                .background(Color(0xFF090D13))
                .pointerInput(minVal, maxVal) {
                    detectDragGestures { change, dragAmount ->
                        change.consume()
                        val h = size.height.toFloat()
                        if (h > 0) {
                            val range = maxVal - minVal
                            val deltaVal = -(dragAmount.y / h) * range
                            val newVal = (value + deltaVal).coerceIn(minVal, maxVal)
                            onValueChange(newVal)
                        }
                    }
                },
            contentAlignment = Alignment.BottomCenter
        ) {
            val totalH = maxHeight
            val fraction = ((value - minVal) / (maxVal - minVal)).coerceIn(0f, 1f)
            val fillHeight = totalH * fraction

            // Track Fill
            Box(
                modifier = Modifier
                    .fillMaxWidth()
                    .height(fillHeight)
                    .background(color.copy(alpha = 0.35f))
            )

            // Center Line Marker if bipolar (-min..+max)
            if (minVal < 0) {
                Box(
                    modifier = Modifier
                        .fillMaxWidth()
                        .height(2.dp)
                        .align(Alignment.Center)
                        .background(Color(0xFF30363D))
                )
            }

            // Tactile Fader Thumb
            val thumbOffsetY = totalH * (1f - fraction)
            Box(
                modifier = Modifier
                    .fillMaxWidth()
                    .height(34.dp)
                    .offset(y = thumbOffsetY - 17.dp)
                    .padding(horizontal = 4.dp)
                    .shadow(6.dp, RoundedCornerShape(10.dp))
                    .background(color, RoundedCornerShape(10.dp))
                    .align(Alignment.TopCenter),
                contentAlignment = Alignment.Center
            ) {
                // Grip ridges
                Row(horizontalArrangement = Arrangement.spacedBy(3.dp)) {
                    Box(modifier = Modifier.width(2.dp).height(14.dp).background(Color.White.copy(alpha = 0.7f)))
                    Box(modifier = Modifier.width(2.dp).height(14.dp).background(Color.White.copy(alpha = 0.7f)))
                    Box(modifier = Modifier.width(2.dp).height(14.dp).background(Color.White.copy(alpha = 0.7f)))
                }
            }
        }

        // Bottom Details & Quick Zero Reset
        Column(horizontalAlignment = Alignment.CenterHorizontally, verticalArrangement = Arrangement.spacedBy(4.dp)) {
            Text(
                rawDetail,
                fontSize = 9.sp,
                color = Color(0xFF8B949E),
                fontFamily = FontFamily.Monospace,
                lineHeight = 12.sp,
                textAlign = androidx.compose.ui.text.style.TextAlign.Center
            )

            androidx.compose.material3.OutlinedButton(
                onClick = onResetZero,
                contentPadding = PaddingValues(horizontal = 6.dp, vertical = 2.dp),
                shape = RoundedCornerShape(8.dp),
                modifier = Modifier.height(28.dp)
            ) {
                Text("0", fontSize = 11.sp, color = Color(0xFFC9D1D9))
            }
        }
    }
}
