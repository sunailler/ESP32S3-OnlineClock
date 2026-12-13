package com.cxwl.pixelclock

import okhttp3.FormBody
import okhttp3.MediaType.Companion.toMediaType
import okhttp3.MultipartBody
import okhttp3.OkHttpClient
import okhttp3.Request
import okhttp3.RequestBody.Companion.toRequestBody
import org.json.JSONObject
import java.io.IOException
import java.util.concurrent.TimeUnit

/**
 * 设备 HTTP 接口封装。所有方法都是同步的，调用方放到后台线程。
 * 设备固件是 Arduino WebServer，只认 form / multipart。
 */
class Api(baseUrl: String) {

    @Volatile
    var base: String = normalize(baseUrl)
        private set

    private val client = OkHttpClient.Builder()
        .connectTimeout(4, TimeUnit.SECONDS)
        .readTimeout(90, TimeUnit.SECONDS)
        .writeTimeout(90, TimeUnit.SECONDS)
        .retryOnConnectionFailure(true)
        .build()

    private val binType = "application/octet-stream".toMediaType()
    private val formType = "application/x-www-form-urlencoded".toMediaType()

    companion object {
        fun normalize(raw: String): String {
            var s = raw.trim()
            if (s.isEmpty()) s = "192.168.124.2"
            if (!s.startsWith("http")) s = "http://$s"
            return s.trimEnd('/')
        }
    }

    fun setBase(raw: String) {
        base = normalize(raw)
    }

    fun hostLabel(): String = base.removePrefix("http://").removePrefix("https://")

    private fun url(path: String): String = base + path

    private fun exec(req: Request): String {
        client.newCall(req).execute().use { r ->
            val body = r.body?.string().orEmpty()
            if (!r.isSuccessful) {
                val msg = body.trim().ifBlank { "HTTP ${r.code}" }
                throw IOException(msg)
            }
            return body
        }
    }

    fun get(path: String): String = exec(Request.Builder().url(url(path)).get().build())

    fun post(path: String): String =
        exec(Request.Builder().url(url(path)).post("".toRequestBody(formType)).build())

    fun form(path: String, fields: Map<String, String>): String {
        val b = FormBody.Builder()
        fields.forEach { (k, v) -> b.add(k, v) }
        return exec(Request.Builder().url(url(path)).post(b.build()).build())
    }

    fun status(): JSONObject = JSONObject(get("/api/status?t=${System.currentTimeMillis()}"))

    /** 上传二进制：/api/image、/api/anim/upload、/api/novel/upload、/api/ota/upload 都用这个 */
    fun upload(path: String, bytes: ByteArray, filename: String): String {
        val body = MultipartBody.Builder()
            .setType(MultipartBody.FORM)
            .addFormDataPart("file", filename, bytes.toRequestBody(binType))
            .build()
        return exec(Request.Builder().url(url(path)).post(body).build())
    }

    // ---- 具体操作 ----

    fun showFace(face: Int) = post("/api/show?face=$face")

    fun nextFace() = get("/nextface")

    fun reboot() = post("/reboot")

    fun carousel(speedMs: Int) = post("/api/carousel?speed=$speedMs")

    fun deleteSlide(slot: Int) = post("/api/delete?slot=$slot")

    fun uploadSlide(slot: Int, rgb565: ByteArray) =
        upload("/api/image?slot=$slot", rgb565, "slide$slot.rgb")

    fun uploadAnim(slot: Int, bin: ByteArray) =
        upload("/api/anim/upload?slot=$slot", bin, "anim$slot.bin")

    fun showAnim(slot: Int) = post("/api/anim/show?slot=$slot")

    fun deleteAnim(slot: Int) = post("/api/anim/delete?slot=$slot")

    fun uploadNovel(utf8: ByteArray) = upload("/api/novel/upload", utf8, "novel.txt")

    fun novelCtrl(action: String, v: Int = 0) =
        if (v > 0) post("/api/novel/ctrl?action=$action&v=$v") else post("/api/novel/ctrl?action=$action")

    fun otaInfo(): JSONObject = JSONObject(get("/api/ota?t=${System.currentTimeMillis()}"))

    fun otaCheck(): JSONObject = JSONObject(get("/api/ota/check?t=${System.currentTimeMillis()}"))

    fun otaPull(url: String = "") =
        if (url.isBlank()) post("/api/ota/pull") else post("/api/ota/pull?url=${java.net.URLEncoder.encode(url, "UTF-8")}")

    fun otaBase(baseUrl: String) = post("/api/ota/base?base=${java.net.URLEncoder.encode(baseUrl, "UTF-8")}")

    fun otaUpload(bin: ByteArray) = upload("/api/ota/upload", bin, "fw.bin")

    fun saveSettings(fields: Map<String, String>) = form("/save", fields)
}