package com.cxwl.pixelapp

import android.app.Activity
import android.app.AlertDialog
import android.content.Intent
import android.content.SharedPreferences
import android.graphics.Typeface
import android.net.Uri
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.util.TypedValue
import android.view.Gravity
import android.view.View
import android.view.ViewGroup
import android.widget.FrameLayout
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import android.widget.Toast
import org.json.JSONObject
import java.io.File
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale
import java.util.concurrent.Executors

class MainActivity : Activity() {

    companion object {
        const val REQ_IMAGE = 1001
        const val REQ_GIF = 1002
        const val REQ_TXT = 1003
        const val REQ_BIN = 1004
        val TABS = arrayOf("设备", "画板", "媒体", "小说", "时钟", "设置")
        var lastCrash: String? = null
    }

    lateinit var prefs: SharedPreferences
    var api: Api? = null
    var status: DeviceStatus? = null
    var ip: String = ""

    private val io = Executors.newSingleThreadExecutor()
    val main = Handler(Looper.getMainLooper())
    private lateinit var content: FrameLayout
    private lateinit var bottomBar: LinearLayout
    lateinit var headerSub: TextView
    private var tab = 0
    private var pendingPick: ((Uri) -> Unit)? = null

    override fun onCreate(savedInstanceState: Bundle?) {
        Thread.setDefaultUncaughtExceptionHandler { _, e ->
            try {
                writeCrash(e)
            } catch (_: Throwable) {
            }
            android.os.Process.killProcess(android.os.Process.myPid())
        }
        super.onCreate(savedInstanceState)
        lastCrash = readCrash()
        prefs = getSharedPreferences("pixel", MODE_PRIVATE)
        ip = prefs.getString("ip", "") ?: ""
        if (ip.isNotEmpty()) api = Api(ip).also { it.base = it.normalize(ip) }
        window.statusBarColor = C.BG
        window.navigationBarColor = C.BG
        setContentView(buildShell())
        select(0)
        if (ip.isNotEmpty()) loadStatus(true)
    }

    // ---------- 崩溃记录 ----------

    private fun crashFile(): File = File(getExternalFilesDir(null) ?: filesDir, "last_crash.txt")

    private fun writeCrash(e: Throwable) {
        val stamp = SimpleDateFormat("yyyy-MM-dd HH:mm:ss", Locale.CHINA).format(Date())
        val text = "$stamp\n${e.javaClass.name}: ${e.message}\n${e.stackTrace.joinToString("\n") { "  at $it" }}"
        crashFile().writeText(text)
    }

    private fun readCrash(): String? = try {
        val f = crashFile()
        if (f.exists()) f.readText() else null
    } catch (t: Throwable) {
        null
    }

    fun clearCrash() {
        try {
            crashFile().delete()
        } catch (_: Throwable) {
        }
        lastCrash = null
    }

    // ---------- 外壳 ----------

    private fun buildShell(): View {
        val root = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setBackgroundColor(C.BG)
        }
        val header = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(18), dp(16), dp(18), dp(10))
        }
        header.addView(TextView(this).apply {
            text = "像素时钟控制台"
            setTextColor(C.TEXT)
            setTextSize(TypedValue.COMPLEX_UNIT_SP, 20f)
            setTypeface(Typeface.DEFAULT_BOLD)
        })
        headerSub = TextView(this).apply {
            text = "未连接设备"
            setTextColor(C.SUB)
            setTextSize(TypedValue.COMPLEX_UNIT_SP, 12f)
            setPadding(0, dp(3), 0, 0)
        }
        header.addView(headerSub)
        root.addView(header, LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT))

        content = FrameLayout(this)
        root.addView(content, LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f))

        bottomBar = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            setBackgroundColor(0xFF0E1729.toInt())
            setPadding(dp(6), dp(6), dp(6), dp(6))
        }
        TABS.forEachIndexed { index, name ->
            val item = TextView(this).apply {
                text = name
                gravity = Gravity.CENTER
                setPadding(0, dp(9), 0, dp(9))
                setTextSize(TypedValue.COMPLEX_UNIT_SP, 12f)
                setOnClickListener { select(index) }
            }
            bottomBar.addView(item, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
        }
        root.addView(bottomBar, LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT))
        return root
    }

    /** 重画当前页（配置改完要刷新按钮状态时用）。 */
    fun refreshTab() = select(tab)

    fun select(index: Int) {
        tab = index
        for (i in 0 until bottomBar.childCount) {
            val tv = bottomBar.getChildAt(i) as TextView
            val active = i == index
            tv.setTextColor(if (active) C.ACCENT else C.SUB)
            tv.background = if (active) rounded(0xFF16233A.toInt(), 0, dp(9)) else null
        }
        val view = when (index) {
            0 -> buildHome()
            1 -> buildDraw()
            2 -> buildMedia()
            3 -> buildNovel()
            4 -> buildClock()
            else -> buildSettings()
        }
        content.removeAllViews()
        content.addView(view, FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT))
    }

    fun scroll(view: View): ScrollView = ScrollView(this).apply {
        isFillViewport = true
        addView(view, ViewGroup.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT))
    }

    fun pad(view: LinearLayout) {
        view.setPadding(dp(16), dp(6), dp(16), dp(24))
    }

    // ---------- 网络 ----------

    fun bg(work: () -> String?, done: (String?, Throwable?) -> Unit) {
        io.execute {
            var result: String? = null
            var error: Throwable? = null
            try {
                result = work()
            } catch (t: Throwable) {
                error = t
            }
            val r = result
            val e = error
            main.post { done(r, e) }
        }
    }

    fun toast(msg: String) {
        if (isFinishing || isDestroyed) return
        Toast.makeText(this, msg, Toast.LENGTH_SHORT).show()
    }

    fun loadStatus(silent: Boolean = false) {
        val client = api
        if (client == null) {
            if (!silent) toast("先在「设备」页填 IP 并连接")
            return
        }
        bg({ client.get("/api/status") }) { text, err ->
            if (err != null) {
                headerSub.text = "连不上 ${client.base}"
                headerSub.setTextColor(C.ERR)
                if (!silent) toast("读取状态失败：${err.message}")
                return@bg
            }
            val parsed = runCatching { parseStatus(text ?: "") }.getOrNull()
            if (parsed == null) {
                if (!silent) toast("状态返回无法解析")
                return@bg
            }
            status = parsed
            headerSub.text = "${client.base.replace("http://", "")} · ${DeviceStatus.FACE_NAMES.getOrElse(parsed.face) { "?" }} · ${if (parsed.storage) "存储正常" else "存储未挂载"}"
            headerSub.setTextColor(if (parsed.storage) C.OK else C.AMBER)
            if (tab == 0) select(0)
        }
    }

    private fun parseStatus(text: String): DeviceStatus {
        val o = JSONObject(text)
        val slotsJson = o.optJSONArray("slots")
        val slots = BooleanArray(slotsJson?.length() ?: 0)
        for (i in slots.indices) slots[i] = slotsJson?.optBoolean(i) ?: false
        val animsJson = o.optJSONArray("anims")
        val anims = ArrayList<AnimInfo>()
        for (i in 0 until (animsJson?.length() ?: 0)) {
            val a = animsJson!!.optJSONObject(i) ?: continue
            anims.add(AnimInfo(a.optBoolean("ok"), a.optInt("frames"), a.optInt("fps"), a.optInt("kb")))
        }
        val n = o.optJSONObject("novel")
        val novel = NovelInfo(
            n?.optBoolean("ok") ?: false,
            n?.optInt("size") ?: 0,
            n?.optInt("pos") ?: 0,
            n?.optInt("speed", 5) ?: 5,
            n?.optBoolean("pause") ?: false
        )
        return DeviceStatus(
            o.optInt("face"), o.optInt("speed"), o.optBoolean("storage"),
            o.optBoolean("sleep"), slots, anims, novel,
            o.optInt("customSlot", 0)
        )
    }

    // ---------- 选文件 ----------

    fun pick(mime: String, code: Int, callback: (Uri) -> Unit) {
        pendingPick = callback
        val intent = Intent(Intent.ACTION_OPEN_DOCUMENT).apply {
            addCategory(Intent.CATEGORY_OPENABLE)
            type = mime
        }
        try {
            startActivityForResult(intent, code)
        } catch (t: Throwable) {
            pendingPick = null
            toast("打开文件选择器失败：${t.message}")
        }
    }

    override fun onActivityResult(requestCode: Int, resultCode: Int, data: Intent?) {
        super.onActivityResult(requestCode, resultCode, data)
        if (resultCode != RESULT_OK) return
        val uri = data?.data ?: return
        val cb = pendingPick
        pendingPick = null
        cb?.invoke(uri)
    }

    /**
     * 读本地文件：先按 provider 声明的大小校验，再优先走 FD + FileChannel。
     * 微信/QQ/网盘转存出来的 content:// 常常 openInputStream 直接给 0 字节，
     * 这种情况必须提前拦住，不然后面只会在设备端报一句“文件太小”。
     */
    fun readUri(uri: Uri): ByteArray {
        var declared = -1L
        runCatching {
            contentResolver.query(uri, arrayOf(android.provider.OpenableColumns.SIZE), null, null, null)?.use { c ->
                val idx = c.getColumnIndex(android.provider.OpenableColumns.SIZE)
                if (idx >= 0 && c.moveToFirst() && !c.isNull(idx)) declared = c.getLong(idx)
            }
        }
        if (declared == 0L) throw ApiException("这个文件是 0 字节，可能是网盘/微信的占位文件，请先下载到本机再选")
        val bytes = runCatching { readViaDescriptor(uri) }.getOrElse { readViaStream(uri) }
        if (bytes.isEmpty()) {
            throw ApiException("读到 0 字节（${uri.authority ?: "未知来源"}）。请用系统「文件」应用打开本地文件后再选，不要从网盘/微信里直接选")
        }
        return bytes
    }

    private fun readViaDescriptor(uri: Uri): ByteArray {
        val pfd = contentResolver.openFileDescriptor(uri, "r") ?: throw ApiException("打不开这个文件")
        pfd.use {
            java.io.FileInputStream(it.fileDescriptor).use { fis ->
                val ch = fis.channel
                val size = ch.size()
                if (size <= 0L) throw ApiException("文件长度未知")
                if (size > 8L * 1024 * 1024) throw ApiException("文件超过 8MB")
                val buf = java.nio.ByteBuffer.allocate(size.toInt())
                ch.position(0)
                while (buf.hasRemaining()) {
                    if (ch.read(buf) < 0) break
                }
                return buf.array().copyOf(buf.position())
            }
        }
    }

    private fun readViaStream(uri: Uri): ByteArray =
        contentResolver.openInputStream(uri)?.use { it.readBytes() } ?: ByteArray(0)

    fun fileName(uri: Uri): String {
        var name = "file.bin"
        contentResolver.query(uri, null, null, null, null)?.use { c ->
            val idx = c.getColumnIndex(android.provider.OpenableColumns.DISPLAY_NAME)
            if (idx >= 0 && c.moveToFirst()) name = c.getString(idx) ?: name
        }
        return name
    }

    fun confirm(title: String, message: String, onOk: () -> Unit) {
        AlertDialog.Builder(this)
            .setTitle(title)
            .setMessage(message)
            .setPositiveButton("确定") { _, _ -> onOk() }
            .setNegativeButton("取消", null)
            .show()
    }
}