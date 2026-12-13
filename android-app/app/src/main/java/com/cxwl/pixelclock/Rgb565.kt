package com.cxwl.pixelclock

import android.content.Context
import android.graphics.Bitmap
import android.graphics.BitmapFactory
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Movie
import android.graphics.Paint
import android.graphics.Rect
import android.graphics.RectF
import java.io.IOException

/**
 * 128×64 面板的像素处理：图片缩放 → RGB565（大端），GIF → 多帧 → .bin。
 * 字节序必须和固件一致：每个像素先高 8 位，再低 8 位。
 */
object Rgb565 {

    const val W = 128
    const val H = 64
    const val FRAME_BYTES = W * H * 2   // 16384

    enum class Fit(val label: String) {
        CONTAIN("适应"),
        COVER("裁剪填满"),
        STRETCH("拉伸")
    }

    data class Anim(val frames: List<ByteArray>, val fps: Int, val durationMs: Int)

    fun readAll(ctx: Context, uri: android.net.Uri): ByteArray =
        ctx.contentResolver.openInputStream(uri)?.use { it.readBytes() }
            ?: throw IOException("文件读不出来")

    private fun fromBitmap(bmp: Bitmap): ByteArray {
        val out = ByteArray(FRAME_BYTES)
        val px = IntArray(W * H)
        bmp.getPixels(px, 0, W, 0, 0, W, H)
        for (i in px.indices) {
            val c = px[i]
            val r = (c shr 16) and 0xFF
            val g = (c shr 8) and 0xFF
            val b = c and 0xFF
            val v = ((r and 0xF8) shl 8) or ((g and 0xFC) shl 3) or (b shr 3)
            out[i * 2] = ((v shr 8) and 0xFF).toByte()
            out[i * 2 + 1] = (v and 0xFF).toByte()
        }
        return out
    }

    fun scaleToPanel(src: Bitmap, fit: Fit): Bitmap {
        val dst = Bitmap.createBitmap(W, H, Bitmap.Config.ARGB_8888)
        val c = Canvas(dst)
        c.drawColor(Color.BLACK)
        val paint = Paint().apply {
            isFilterBitmap = false
            isAntiAlias = false
            isDither = false
        }
        if (fit == Fit.STRETCH) {
            c.drawBitmap(src, null, Rect(0, 0, W, H), paint)
        } else {
            val s = if (fit == Fit.CONTAIN) minOf(W.toFloat() / src.width, H.toFloat() / src.height)
            else maxOf(W.toFloat() / src.width, H.toFloat() / src.height)
            val dw = src.width * s
            val dh = src.height * s
            val left = (W - dw) / 2f
            val top = (H - dh) / 2f
            c.drawBitmap(src, null, RectF(left, top, left + dw, top + dh), paint)
        }
        return dst
    }

    fun imageTo565(bytes: ByteArray, fit: Fit): ByteArray {
        val src = BitmapFactory.decodeByteArray(bytes, 0, bytes.size)
            ?: throw IOException("这个图片格式解不出来")
        val scaled = scaleToPanel(src, fit)
        val out = fromBitmap(scaled)
        if (scaled !== src) scaled.recycle()
        src.recycle()
        return out
    }

    /** 按整段时长等间隔抽样，最多 40 帧；fps 与固件一致限制 2~15 */
    @Suppress("DEPRECATION")
    fun gifToAnim(bytes: ByteArray, fit: Fit, maxFrames: Int = 40): Anim {
        val movie = Movie.decodeByteArray(bytes, 0, bytes.size)
            ?: throw IOException("不是 GIF / 动态图（WebP 不支持，请存成 GIF）")
        val duration = if (movie.duration() > 0) movie.duration() else 1000
        val fps = Math.round(maxFrames * 1000f / duration).coerceIn(2, 15)
        val count = Math.max(1, Math.min(maxFrames, Math.round(fps * duration / 1000f)))
        val mw = movie.width().coerceAtLeast(1)
        val mh = movie.height().coerceAtLeast(1)
        val frames = ArrayList<ByteArray>(count)
        for (i in 0 until count) {
            val bmp = Bitmap.createBitmap(W, H, Bitmap.Config.ARGB_8888)
            val c = Canvas(bmp)
            c.drawColor(Color.BLACK)
            movie.setTime((i.toLong() * duration / count).toInt())
            when (fit) {
                Fit.STRETCH -> c.scale(W.toFloat() / mw, H.toFloat() / mh)
                else -> {
                    val s = if (fit == Fit.CONTAIN) minOf(W.toFloat() / mw, H.toFloat() / mh)
                    else maxOf(W.toFloat() / mw, H.toFloat() / mh)
                    c.scale(s, s)
                    c.translate((W - mw * s) / (2f * s), (H - mh * s) / (2f * s))
                }
            }
            movie.draw(c, 0f, 0f)
            frames.add(fromBitmap(bmp))
            bmp.recycle()
        }
        return Anim(frames, fps, duration)
    }

    /** 8 字节头：'A' 'N' 版本1 fps 帧数低 帧数高 0 0，后面每帧 16384 字节 */
    fun buildAnimBin(anim: Anim): ByteArray {
        val out = ByteArray(8 + anim.frames.size * FRAME_BYTES)
        out[0] = 65
        out[1] = 78
        out[2] = 1
        out[3] = anim.fps.toByte()
        out[4] = (anim.frames.size and 0xFF).toByte()
        out[5] = ((anim.frames.size shr 8) and 0xFF).toByte()
        anim.frames.forEachIndexed { i, f ->
            System.arraycopy(f, 0, out, 8 + i * FRAME_BYTES, FRAME_BYTES)
        }
        return out
    }

    /** 小预览图，给界面用 */
    fun previewBitmap(rgb565: ByteArray, maxW: Int = 512): Bitmap {
        val bmp = Bitmap.createBitmap(W, H, Bitmap.Config.ARGB_8888)
        val px = IntArray(W * H)
        for (i in px.indices) {
            val hi = rgb565[i * 2].toInt() and 0xFF
            val lo = rgb565[i * 2 + 1].toInt() and 0xFF
            val v = (hi shl 8) or lo
            val r = ((v shr 11) and 31) * 255 / 31
            val g = ((v shr 5) and 63) * 255 / 63
            val b = (v and 31) * 255 / 31
            px[i] = (0xFF shl 24) or (r shl 16) or (g shl 8) or b
        }
        bmp.setPixels(px, 0, W, 0, 0, W, H)
        val scale = maxW.toFloat() / W
        val out = Bitmap.createScaledBitmap(bmp, (W * scale).toInt(), (H * scale).toInt(), false)
        bmp.recycle()
        return out
    }
}

/** txt 解码：先严格 UTF-8，失败退 GBK，再退宽松 UTF-8 */
object TextCodec {
    fun toUtf8String(bytes: ByteArray): String {
        val strict = try {
            java.nio.charset.Charset.forName("UTF-8").newDecoder()
                .onMalformedInput(java.nio.charset.CodingErrorAction.REPORT)
                .onUnmappableCharacter(java.nio.charset.CodingErrorAction.REPORT)
                .decode(java.nio.ByteBuffer.wrap(bytes)).toString()
        } catch (e: Exception) {
            try {
                String(bytes, java.nio.charset.Charset.forName("GBK"))
            } catch (e2: Exception) {
                String(bytes, Charsets.UTF_8)
            }
        }
        return strict.removePrefix("\uFEFF")
    }

    fun utf8Bytes(text: String): ByteArray = text.toByteArray(Charsets.UTF_8)
}
