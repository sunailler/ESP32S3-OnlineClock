package com.cxwl.pixelapp

import android.graphics.Typeface
import android.util.TypedValue
import android.view.View
import android.view.ViewGroup
import android.widget.Button
import android.widget.LinearLayout
import java.util.concurrent.atomic.AtomicBoolean

object DraftStore {
    var pixels: IntArray? = null
}

fun to565(color: Int): Int {
    val r = (color shr 16 and 0xFF) shr 3
    val g = (color shr 8 and 0xFF) shr 2
    val b = (color and 0xFF) shr 3
    return (r shl 11) or (g shl 5) or b
}

/** 画板页：手指涂格 → 实时推 /api/pixels → 可保存进 LittleFS 并切到屏上。 */
fun MainActivity.buildDraw(): View {
    val col = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
    pad(col)

    val colors = intArrayOf(
        0xFFFFFFFF.toInt(), 0xFFFF3B30.toInt(), 0xFFFF9500.toInt(), 0xFFFFD60A.toInt(),
        0xFF34C759.toInt(), 0xFF22D3EE.toInt(), 0xFF0A84FF.toInt(), 0xFFBF5AF2.toInt()
    )

    val canvasCard = card()
    canvasCard.addView(body("128 × 64 画板").apply { setTypeface(Typeface.DEFAULT_BOLD) })
    canvasCard.addView(body("手指拖动涂色；打开「实时上屏」后边画边推给设备").apply {
        setTextColor(C.SUB)
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.5f)
    })
    val view = DrawingView(this)
    DraftStore.pixels?.let { view.load(it) }
    canvasCard.addView(
        view,
        LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT)
            .apply { topMargin = dp(8) }
    )
    col.addView(canvasCard, matchWrap())
    col.addView(vgap(12))

    val dirty = LinkedHashSet<Int>()
    val lock = Any()
    val pushing = AtomicBoolean(false)
    var live = false

    fun pushBatch() {
        val client = api ?: return
        if (!live && dirty.isEmpty()) return
        if (pushing.get()) return
        val batch: String
        synchronized(lock) {
            if (dirty.isEmpty()) return
            batch = dirty.take(700).joinToString(";") { idx ->
                val x = idx % Rgb565.W
                val y = idx / Rgb565.W
                "$x,$y," + String.format("%04X", to565(view.pixels[idx]))
            }
            dirty.clear()
        }
        pushing.set(true)
        bg({ client.postForm("/api/pixels", mapOf("d" to batch, "live" to if (live) "1" else "0"), 8000) }) { _, err ->
            pushing.set(false)
            if (err != null) headerSub.text = "推送失败：${err.message}"
        }
    }

    view.onChange = { index -> synchronized(lock) { dirty.add(index) } }
    main.postDelayed(object : Runnable {
        override fun run() {
            pushBatch()
            main.postDelayed(this, 260)
        }
    }, 300)

    val paletteCard = card()
    paletteCard.addView(body("颜色").apply { setTypeface(Typeface.DEFAULT_BOLD) })
    val paletteRow = row().apply { setPadding(0, dp(8), 0, 0) }
    colors.forEach { c ->
        val sw = View(this).apply {
            background = rounded(c, C.LINE, dp(8))
            setOnClickListener {
                view.brush = c
                view.erasing = false
            }
        }
        paletteRow.addView(sw, LinearLayout.LayoutParams(0, dp(34), 1f).apply { setMargins(0, 0, dp(6), 0) })
    }
    paletteCard.addView(paletteRow)
    val tools = row().apply { setPadding(0, dp(10), 0, 0) }
    tools.addView(button("橡皮") { view.erasing = true }, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
    tools.addView(hgap(8))
    tools.addView(button("清空") {
        confirm("清空画板", "整块画板变黑；设备上已保存的那份不受影响，除非再点保存。") {
            view.clearAll()
            synchronized(lock) { for (i in view.pixels.indices) dirty.add(i) }
        }
    }, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
    paletteCard.addView(tools)
    col.addView(paletteCard, matchWrap())
    col.addView(vgap(12))

    val actionCard = card()
    actionCard.addView(body("推到设备").apply { setTypeface(Typeface.DEFAULT_BOLD) })
    val liveBtn = button("实时上屏：关") {
        live = !live
        (it as Button).text = if (live) "实时上屏：开" else "实时上屏：关"
        it.background = rounded(if (live) C.ACCENT else 0xFF1D2B44.toInt(), C.LINE, dp(10))
        if (!live) toast("已停止实时推送")
    }
    actionCard.addView(
        liveBtn,
        LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT)
            .apply { topMargin = dp(8) }
    )

    val sendRow = row().apply { setPadding(0, dp(8), 0, 0) }
    sendRow.addView(button("整帧推一次") {
        val client = api ?: run {
            toast("先连接设备")
            return@button
        }
        val bytes = Rgb565.to565(view.pixels)
        bg({ client.postMultipart("/api/drawing/frame?live=1", "drawing.rgb", bytes) }) { text, err ->
            if (err != null) toast("推送失败：${err.message}") else {
                toast(text ?: "已上屏")
                loadStatus(true)
            }
        }
    }, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
    sendRow.addView(hgap(8))
    sendRow.addView(button("保存到设备", true) {
        val client = api ?: run {
            toast("先连接设备")
            return@button
        }
        bg({ client.postForm("/api/drawing/save", emptyMap(), 15000) }) { text, err ->
            if (err != null) toast("保存失败：${err.message}") else {
                toast(text ?: "已保存")
                loadStatus(true)
            }
        }
    }, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
    actionCard.addView(sendRow)

    actionCard.addView(
        button("从设备读回画板") {
            val client = api ?: run {
                toast("先连接设备")
                return@button
            }
            bg({
                val px = Rgb565.toPixels(client.getBytes("/api/drawing"))
                main.post {
                    view.load(px)
                    DraftStore.pixels = px
                    toast("已读回设备画板")
                }
                null
            }) { _, err -> if (err != null) toast("读取失败：${err.message}") }
        },
        LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT)
            .apply { topMargin = dp(8) }
    )
    col.addView(actionCard, matchWrap())
    col.addView(vgap(10))
    col.addView(body("像素按 RGB565 十六进制推送，设备直接写进帧缓冲；保存会写 /drawing.rgb 并把屏切到像素画板表盘。").apply {
        setTextColor(C.SUB)
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.5f)
    })

    return scroll(col)
}