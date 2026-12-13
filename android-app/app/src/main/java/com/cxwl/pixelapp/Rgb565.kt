package com.cxwl.pixelapp

import android.graphics.Bitmap
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Movie
import android.graphics.Paint
import java.io.InputStream
import kotlin.math.max
import kotlin.math.min
import kotlin.math.roundToInt

data class GifResult(val frames: List<IntArray>, val fps: Int, val durationMs: Int)

/** 屏上的图片格式：128×64 RGB565 **大端**，固定 16384 字节。 */
object Rgb565 {
    const val W = 128
    const val H = 64
    const val BYTES = W * H * 2
    const val MAX_ANIM_FRAMES = 40
    const val ANIM_HEADER = 8

    enum class Fit(val label: String) {
        CONTAIN("完整显示"), COVER("铺满裁切"), STRETCH("拉伸变形")
    }

    fun fit(src: Bitmap, fit: Fit): Bitmap {
        val out = Bitmap.createBitmap(W, H, Bitmap.Config.ARGB_8888)
        val canvas = Canvas(out)
        canvas.drawColor(Color.BLACK)
        val sx: Float
        val sy: Float
        when (fit) {
            Fit.STRETCH -> {
                sx = W.toFloat() / src.width
                sy = H.toFloat() / src.height
            }
            Fit.COVER -> {
                val s = max(W.toFloat() / src.width, H.toFloat() / src.height)
                sx = s
                sy = s
            }
            Fit.CONTAIN -> {
                val s = min(W.toFloat() / src.width, H.toFloat() / src.height)
                sx = s
                sy = s
            }
        }
        val dw = src.width * sx
        val dh = src.height * sy
        canvas.save()
        canvas.translate((W - dw) / 2f, (H - dh) / 2f)
        canvas.scale(sx, sy)
        val paint = Paint().apply { isFilterBitmap = true }
        canvas.drawBitmap(src, 0f, 0f, paint)
        canvas.restore()
        return out
    }

    fun pixels(bmp: Bitmap): IntArray {
        val raw = IntArray(W * H)
        bmp.getPixels(raw, 0, W, 0, 0, W, H)
        for (i in raw.indices) raw[i] = raw[i] or 0xFF000000.toInt()
        return raw
    }

    fun to565(px: IntArray): ByteArray {
        val out = ByteArray(px.size * 2)
        var j = 0
        for (i in px.indices) {
            val c = px[i]
            val r = (c shr 16 and 0xFF) shr 3
            val g = (c shr 8 and 0xFF) shr 2
            val b = (c and 0xFF) shr 3
            val v = (r shl 11) or (g shl 5) or b
            out[j] = ((v shr 8) and 0xFF).toByte()
            out[j + 1] = (v and 0xFF).toByte()
            j += 2
        }
        return out
    }

    fun toPixels(bytes: ByteArray): IntArray {
        val n = min(bytes.size / 2, W * H)
        val out = IntArray(W * H) { 0xFF000000.toInt() }
        for (i in 0 until n) {
            val hi = bytes[i * 2].toInt() and 0xFF
            val lo = bytes[i * 2 + 1].toInt() and 0xFF
            val v = (hi shl 8) or lo
            val r = (v shr 11 and 0x1F) shl 3
            val g = (v shr 5 and 0x3F) shl 2
            val b = (v and 0x1F) shl 3
            out[i] = (0xFF shl 24) or (r shl 16) or (g shl 8) or b
        }
        return out
    }

    fun previewBitmap(px: IntArray): Bitmap =
        Bitmap.createBitmap(px, W, H, Bitmap.Config.ARGB_8888)

    /** 动图文件：8 字节头 + 每帧 16384 字节（'A''N' 1 fps 帧数低 帧数高 0 0）。 */
    fun animPackage(frames: List<IntArray>, fps: Int): ByteArray {
        val out = ByteArray(ANIM_HEADER + frames.size * BYTES)
        out[0] = 'A'.code.toByte()
        out[1] = 'N'.code.toByte()
        out[2] = 1
        out[3] = fps.coerceIn(2, 15).toByte()
        out[4] = (frames.size and 0xFF).toByte()
        out[5] = (frames.size shr 8 and 0xFF).toByte()
        out[6] = 0
        out[7] = 0
        var off = ANIM_HEADER
        for (f in frames) {
            val bytes = to565(f)
            System.arraycopy(bytes, 0, out, off, bytes.size)
            off += bytes.size
        }
        return out
    }

    fun gifFrames(input: InputStream, fit: Fit): GifResult {
        val movie = Movie.decodeStream(input) ?: throw ApiException("这个文件解不出 GIF 帧，换一个 GIF 试试")
        val mw = if (movie.width() > 0) movie.width() else W
        val mh = if (movie.height() > 0) movie.height() else H
        val duration = if (movie.duration() > 0) movie.duration() else 100

        var step = 40
        if (duration / step > MAX_ANIM_FRAMES) {
            step = max(40, duration / MAX_ANIM_FRAMES)
        }
        val count = (duration / step).coerceIn(1, MAX_ANIM_FRAMES)
        val fps = (1000f / step).roundToInt().coerceIn(2, 15)

        val sx: Float
        val sy: Float
        when (fit) {
            Fit.STRETCH -> {
                sx = W.toFloat() / mw
                sy = H.toFloat() / mh
            }
            Fit.COVER -> {
                val s = max(W.toFloat() / mw, H.toFloat() / mh)
                sx = s
                sy = s
            }
            Fit.CONTAIN -> {
                val s = min(W.toFloat() / mw, H.toFloat() / mh)
                sx = s
                sy = s
            }
        }
        val dw = mw * sx
        val dh = mh * sy
        val bmp = Bitmap.createBitmap(W, H, Bitmap.Config.ARGB_8888)
        val canvas = Canvas(bmp)
        val paint = Paint().apply { isFilterBitmap = true }
        val frames = ArrayList<IntArray>(count)
        for (i in 0 until count) {
            bmp.eraseColor(Color.BLACK)
            movie.setTime(i * step)
            canvas.save()
            canvas.translate((W - dw) / 2f, (H - dh) / 2f)
            canvas.scale(sx, sy)
            movie.draw(canvas, 0f, 0f, paint)
            canvas.restore()
            frames.add(pixels(bmp))
        }
        return GifResult(frames, fps, duration)
    }
}