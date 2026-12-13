package com.cxwl.pixelapp

import android.content.Context
import android.graphics.Bitmap
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.Rect
import android.view.MotionEvent
import android.view.View
import kotlin.math.abs
import kotlin.math.max

/** 128×64 像素画板：手指涂格，自动连线上一点，避免快速滑动断线。 */
class DrawingView(context: Context) : View(context) {

    val pixels = IntArray(Rgb565.W * Rgb565.H) { 0xFF000000.toInt() }
    var brush = 0xFFFF3B30.toInt()
    var erasing = false
    var onChange: ((Int) -> Unit)? = null

    private val bitmap = Bitmap.createBitmap(Rgb565.W, Rgb565.H, Bitmap.Config.ARGB_8888)
    private val paint = Paint().apply { isFilterBitmap = false }
    private val dst = Rect()
    private var lastX = -1
    private var lastY = -1

    init {
        setBackgroundColor(Color.BLACK)
        bitmap.eraseColor(Color.BLACK)
    }

    override fun onMeasure(widthMeasureSpec: Int, heightMeasureSpec: Int) {
        val w = MeasureSpec.getSize(widthMeasureSpec)
        setMeasuredDimension(w, w / 2)
    }

    override fun onDraw(canvas: Canvas) {
        dst.set(0, 0, width, height)
        canvas.drawBitmap(bitmap, null, dst, paint)
    }

    override fun onTouchEvent(event: MotionEvent): Boolean {
        val px = (event.x / width * Rgb565.W).toInt().coerceIn(0, Rgb565.W - 1)
        val py = (event.y / height * Rgb565.H).toInt().coerceIn(0, Rgb565.H - 1)
        when (event.actionMasked) {
            MotionEvent.ACTION_DOWN -> {
                lastX = px
                lastY = py
                setPixel(px, py)
            }
            MotionEvent.ACTION_MOVE -> {
                if (lastX >= 0) line(lastX, lastY, px, py)
                lastX = px
                lastY = py
            }
            MotionEvent.ACTION_UP, MotionEvent.ACTION_CANCEL -> {
                lastX = -1
                lastY = -1
            }
        }
        return true
    }

    fun setPixel(x: Int, y: Int) {
        val color = if (erasing) 0xFF000000.toInt() else brush
        val idx = y * Rgb565.W + x
        if (pixels[idx] == color) return
        pixels[idx] = color
        bitmap.setPixel(x, y, color)
        invalidate()
        onChange?.invoke(idx)
    }

    private fun line(x0: Int, y0: Int, x1: Int, y1: Int) {
        var x = x0
        var y = y0
        val dx = abs(x1 - x0)
        val dy = abs(y1 - y0)
        val sx = if (x0 < x1) 1 else -1
        val sy = if (y0 < y1) 1 else -1
        var err = dx - dy
        while (true) {
            setPixel(x, y)
            if (x == x1 && y == y1) break
            val e2 = 2 * err
            if (e2 > -dy) {
                err -= dy
                x += sx
            }
            if (e2 < dx) {
                err += dx
                y += sy
            }
        }
    }

    fun load(source: IntArray) {
        val n = minOf(source.size, pixels.size)
        for (i in 0 until n) pixels[i] = source[i]
        for (i in n until pixels.size) pixels[i] = 0xFF000000.toInt()
        repaint()
    }

    fun clearAll() {
        java.util.Arrays.fill(pixels, 0xFF000000.toInt())
        repaint()
    }

    fun repaint() {
        bitmap.setPixels(pixels, 0, Rgb565.W, 0, 0, Rgb565.W, Rgb565.H)
        invalidate()
    }

    fun maxWidthHint(): Int = max(width, Rgb565.W)
}