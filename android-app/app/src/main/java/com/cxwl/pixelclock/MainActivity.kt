package com.cxwl.pixelclock

import android.content.Context
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.view.View
import android.widget.TextView
import androidx.appcompat.app.AppCompatActivity
import androidx.fragment.app.Fragment
import com.google.android.material.bottomnavigation.BottomNavigationView
import org.json.JSONObject

/** 片段实现它就能收到 /api/status 的轮询结果 */
interface Refreshable {
    fun onStatus(status: JSONObject)
}

class MainActivity : AppCompatActivity() {

    lateinit var api: Api
        private set

    private lateinit var pill: TextView
    private lateinit var nav: BottomNavigationView
    private val handler = Handler(Looper.getMainLooper())
    private var status: JSONObject? = null
    private var polling = false

    private val pollTask = object : Runnable {
        override fun run() {
            if (!polling) return
            Thread {
                val result = runCatching { api.status() }
                handler.post {
                    if (isFinishing || isDestroyed) return@post
                    status = result.getOrNull()
                    bindPill()
                    notifyCurrent()
                }
            }.start()
            handler.postDelayed(this, 3000)
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        // 真机上一旦在 onCreate 里炸，至少把栈打到屏幕上和文件里，别只留一个"已停止"
        try {
            boot(savedInstanceState)
        } catch (e: Throwable) {
            CrashLog.write(this, e)
            showFatal(e)
        }
    }

    private fun boot(savedInstanceState: Bundle?) {
        setContentView(R.layout.activity_main)

        val prefs = getSharedPreferences("app", Context.MODE_PRIVATE)
        api = Api(prefs.getString("base", "192.168.124.2").orEmpty())

        pill = findViewById(R.id.statusPill)
        nav = findViewById(R.id.bottomNav)
        nav.setOnItemSelectedListener { item ->
            val f: Fragment = when (item.itemId) {
                R.id.tab_clock -> ClockFragment()
                R.id.tab_media -> MediaFragment()
                R.id.tab_novel -> NovelFragment()
                else -> SettingsFragment()
            }
            supportFragmentManager.beginTransaction()
                .replace(R.id.container, f)
                .commitAllowingStateLoss()
            true
        }
        if (savedInstanceState == null) nav.selectedItemId = R.id.tab_clock
    }

    /** 兜底界面：不依赖任何自定义布局/主题，纯代码搭一个能选中复制的文本框 */
    private fun showFatal(e: Throwable) {
        val trace = android.util.Log.getStackTraceString(e)
        try {
            val tv = TextView(this).apply {
                text = "启动失败，把下面这段发给我：\n\n" + trace
                setTextColor(0xFFFF9B9B.toInt())
                setBackgroundColor(0xFF0B141B.toInt())
                textSize = 11f
                setPadding(28, 56, 28, 56)
                setTextIsSelectable(true)
            }
            setContentView(android.widget.ScrollView(this).apply { addView(tv) })
        } catch (t: Throwable) {
            // 连兜底界面都建不出来，只能靠 CrashLog 里的文件了
        }
    }

    override fun onResume() {
        super.onResume()
        polling = true
        handler.post(pollTask)
    }

    override fun onPause() {
        super.onPause()
        polling = false
        handler.removeCallbacks(pollTask)
    }

    fun latestStatus(): JSONObject? = status

    fun reloadBase(newBase: String) {
        val prefs = getSharedPreferences("app", Context.MODE_PRIVATE)
        prefs.edit().putString("base", Api.normalize(newBase)).apply()
        api.setBase(newBase)
        status = null
        bindPill()
        handler.removeCallbacks(pollTask)
        handler.post(pollTask)
    }

    private fun bindPill() {
        val s = status
        if (s == null) {
            pill.text = "未连接"
            pill.setTextColor(0xFFFF8A8A.toInt())
        } else {
            val face = s.optInt("face", 0)
            pill.text = "已连接 · ${FACES.getOrElse(face) { "?" }}"
            pill.setTextColor(0xFF7BE2A7.toInt())
        }
    }

    private fun notifyCurrent() {
        val s = status ?: return
        val f = supportFragmentManager.findFragmentById(R.id.container)
        (f as? Refreshable)?.onStatus(s)
    }

    companion object {
        val FACES = listOf(
            "数字钟", "指针钟", "彩点", "Mario", "Pokemon",
            "图片轮播", "像素画板", "自定义时钟", "动图", "TXT 小说"
        )
    }
}

/** 后台线程跑活，回主线程给结果 */
fun <T> Fragment.bg(work: () -> T, done: (Result<T>) -> Unit) {
    val act = activity ?: return
    Thread {
        val r = runCatching { work() }
        act.runOnUiThread {
            if (isAdded && view != null) done(r)
        }
    }.start()
}

fun Fragment.toast(msg: String?) {
    if (msg.isNullOrBlank()) return
    val c = context ?: return
    android.widget.Toast.makeText(c, msg, android.widget.Toast.LENGTH_SHORT).show()
}

fun View.setGone(gone: Boolean) {
    visibility = if (gone) View.GONE else View.VISIBLE
}