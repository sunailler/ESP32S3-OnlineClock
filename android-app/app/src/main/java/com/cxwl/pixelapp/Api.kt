package com.cxwl.pixelapp

import java.io.ByteArrayOutputStream
import java.io.IOException
import java.io.InputStream
import java.net.HttpURLConnection
import java.net.URL
import java.net.URLEncoder

class ApiException(message: String) : IOException(message)

/** 极简 HTTP 客户端：只依赖 HttpURLConnection，不引第三方库，减小崩溃面。 */
class Api(var base: String) {

    fun normalize(input: String): String {
        var b = input.trim()
        if (b.isEmpty()) return ""
        if (!b.startsWith("http://") && !b.startsWith("https://")) b = "http://$b"
        while (b.endsWith("/")) b = b.dropLast(1)
        return b
    }

    private fun open(path: String, method: String, timeout: Int): HttpURLConnection {
        val conn = URL(base + path).openConnection() as HttpURLConnection
        conn.requestMethod = method
        conn.connectTimeout = 4000
        conn.readTimeout = timeout
        conn.useCaches = false
        conn.setRequestProperty("Accept", "*/*")
        conn.setRequestProperty("User-Agent", "PixelClockApp/1.1")
        return conn
    }

    private fun finish(conn: HttpURLConnection, code: Int): String {
        val raw = if (code in 200..299) conn.inputStream else conn.errorStream
        val text = readText(raw)
        if (code !in 200..299) throw ApiException("HTTP $code ${short(text)}")
        return text
    }

    fun get(path: String, timeout: Int = 5000): String {
        val conn = open(path, "GET", timeout)
        try {
            return finish(conn, conn.responseCode)
        } finally {
            conn.disconnect()
        }
    }

    fun getBytes(path: String, timeout: Int = 8000): ByteArray {
        val conn = open(path, "GET", timeout)
        try {
            val code = conn.responseCode
            if (code !in 200..299) throw ApiException("HTTP $code")
            return readBytes(conn.inputStream)
        } finally {
            conn.disconnect()
        }
    }

    fun postForm(path: String, form: Map<String, String>, timeout: Int = 12000): String {
        val body = form.entries.joinToString("&") {
            URLEncoder.encode(it.key, "UTF-8") + "=" + URLEncoder.encode(it.value, "UTF-8")
        }.toByteArray()
        val conn = open(path, "POST", timeout)
        conn.doOutput = true
        conn.setRequestProperty("Content-Type", "application/x-www-form-urlencoded; charset=utf-8")
        conn.setFixedLengthStreamingMode(body.size)
        try {
            conn.outputStream.use { it.write(body) }
            return finish(conn, conn.responseCode)
        } finally {
            conn.disconnect()
        }
    }

    /**
     * 以 multipart/form-data 流式上传，固定 Content-Length，避免 ESP32 WebServer 收不到结束符。
     */
    fun postMultipart(
        path: String,
        fileName: String,
        bytes: ByteArray,
        field: String = "file",
        timeout: Int = 40000,
        onProgress: ((Int) -> Unit)? = null
    ): String {
        val boundary = "----pixelclock" + System.currentTimeMillis()
        val head = buildString {
            append("--").append(boundary).append("\r\n")
            append("Content-Disposition: form-data; name=\"").append(field).append("\"; filename=\"")
            append(fileName).append("\"\r\n")
            append("Content-Type: application/octet-stream\r\n\r\n")
        }.toByteArray(Charsets.UTF_8)
        val tail = "\r\n--$boundary--\r\n".toByteArray(Charsets.UTF_8)
        val total = head.size.toLong() + bytes.size.toLong() + tail.size.toLong()

        val conn = open(path, "POST", timeout)
        conn.doOutput = true
        conn.setRequestProperty("Content-Type", "multipart/form-data; boundary=$boundary")
        conn.setFixedLengthStreamingMode(total)
        try {
            conn.outputStream.use { raw ->
                val out = java.io.BufferedOutputStream(raw, 16384)
                out.write(head)
                var sent = 0
                val chunk = 8192
                while (sent < bytes.size) {
                    val n = minOf(chunk, bytes.size - sent)
                    out.write(bytes, sent, n)
                    sent += n
                    onProgress?.invoke(if (bytes.isEmpty()) 100 else sent * 100 / bytes.size)
                }
                out.write(tail)
                out.flush()
            }
            return finish(conn, conn.responseCode)
        } finally {
            conn.disconnect()
        }
    }

    companion object {
        private fun short(text: String): String {
            val t = text.trim().replace('\n', ' ')
            return when {
                t.isEmpty() -> "无返回内容"
                t.length > 160 -> t.substring(0, 160) + "…"
                else -> t
            }
        }

        fun readText(input: InputStream?): String {
            if (input == null) return ""
            input.use { return it.readBytes().toString(Charsets.UTF_8) }
        }

        fun readBytes(input: InputStream?): ByteArray {
            if (input == null) return ByteArray(0)
            input.use {
                val buf = ByteArrayOutputStream()
                val tmp = ByteArray(16384)
                while (true) {
                    val n = it.read(tmp)
                    if (n <= 0) break
                    buf.write(tmp, 0, n)
                }
                return buf.toByteArray()
            }
        }
    }
}

data class AnimInfo(val ok: Boolean, val frames: Int, val fps: Int, val kb: Int)

data class NovelInfo(val ok: Boolean, val size: Int, val pos: Int, val speed: Int, val paused: Boolean)

data class DeviceStatus(
    val face: Int,
    val speed: Int,
    val storage: Boolean,
    val sleeping: Boolean,
    val slots: BooleanArray,
    val anims: List<AnimInfo>,
    val novel: NovelInfo,
    val customSlot: Int = 0
) {
    companion object {
        val FACE_NAMES = arrayOf(
            "数字钟", "指针钟", "彩点", "Mario", "Pokemon",
            "图片轮播", "像素画板", "自定义时钟", "动图", "小说"
        )
    }
}