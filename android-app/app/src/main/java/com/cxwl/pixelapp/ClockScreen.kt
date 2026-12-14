package com.cxwl.pixelapp

import android.graphics.Color
import android.graphics.Typeface
import android.text.Editable
import android.text.InputType
import android.text.TextWatcher
import android.util.TypedValue
import android.view.View
import android.view.ViewGroup
import android.widget.Button
import android.widget.CheckBox
import android.widget.EditText
import android.widget.LinearLayout
import android.widget.TextView
import org.json.JSONObject

/** 自定义时钟页的临时状态：从设备读回来的整套配置 + 背景适配方式。 */
object ClockStore {
    var cfg: JSONObject? = null
    var fit: Rgb565.Fit = Rgb565.Fit.COVER
}

private val CLOCK_SKIP_KEYS = setOf("slot", "background", "frameCount", "error")

/**
 * 自定义时钟编辑页。
 *
 * 设备只有“整套回写”的接口（POST /api/custom/config 会把 30 多个字段全写一遍），
 * 所以这里维护一份完整 cfg：从 GET 读回来 → 用户只改几个字段 → 原样回写，
 * 没动过的精灵、特效参数不会被清成 0。
 */
fun MainActivity.buildClock(): View {
    val col = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
    pad(col)
    val slot = status?.customSlot ?: 0
    val cfg = ClockStore.cfg

    val intro = card()
    intro.addView(body("自定义时钟").apply { setTypeface(Typeface.DEFAULT_BOLD) })
    intro.addView(body("设备只有一套自定义时钟（当前槽位 ${slot + 1}）。改完点“应用到屏幕”立刻生效，“保存配置”会写进 flash 掉电不丢。").apply {
        setTextColor(C.SUB); setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.5f)
    })
    intro.addView(body("精灵动画、内置特效（火焰/星星/流星）参数较多，留在网页端调；这里管时间、日期、星期和背景。").apply {
        setTextColor(C.SUB); setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.5f)
    })
    val readRow = row().apply { setPadding(0, dp(8), 0, 0) }
    readRow.addView(button(if (cfg == null) "从设备读取配置" else "重新读取", true) {
        val client = api ?: run { toast("先连接设备"); return@button }
        bg({ client.get("/api/custom/config?slot=$slot&t=" + System.currentTimeMillis()) }) { text, err ->
            if (err != null) toast("读取失败：${err.message}") else {
                ClockStore.cfg = runCatching { JSONObject(text ?: "") }.getOrNull()
                toast("已读取")
                refreshTab()
            }
        }
    }, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
    intro.addView(readRow)
    col.addView(intro, matchWrap())
    col.addView(vgap(12))

    if (cfg == null) {
        val hint = card()
        hint.addView(body("还没读到配置").apply { setTextColor(C.SUB) })
        hint.addView(body("点上面的按钮，从设备拉一份当前配置再改，避免把屏上正在用的样式覆盖掉。").apply {
            setTextColor(C.SUB); setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.5f)
        })
        col.addView(hint, matchWrap())
        return scroll(col)
    }

    // ---------- 时间 ----------
    val timeCard = card()
    timeCard.addView(sectionTitle("时间"))
    timeCard.addView(choiceRow("格式", listOf("时:分" to "0", "时 分" to "1", "12 小时" to "2"),
        { cfg.optString("timeFormat", "0") }) { v -> cfg.put("timeFormat", v) })
    timeCard.addView(choiceRow("字号", listOf("1 倍" to "1", "2 倍" to "2"),
        { cfg.optString("timeSize", "2") }) { v -> cfg.put("timeSize", v) })
    timeCard.addView(choiceRow("字体", listOf("5×7 点阵" to "0", "8×8 粗" to "1"),
        { cfg.optString("timeFont", "0") }) { v -> cfg.put("timeFont", v) })
    timeCard.addView(numberRow("X 位置", "-1 自动居中", cfg, "timeX"))
    timeCard.addView(numberRow("Y 位置", "像素", cfg, "timeY"))
    timeCard.addView(colorRow("颜色", cfg, "timeColor"))
    timeCard.addView(checkRow("冒号闪烁", cfg, "blinkColon"))
    col.addView(timeCard, matchWrap())
    col.addView(vgap(12))

    // ---------- 日期 ----------
    val dateCard = card()
    dateCard.addView(sectionTitle("日期"))
    dateCard.addView(checkRow("显示日期", cfg, "showDate"))
    dateCard.addView(choiceRow("格式", listOf("MM-DD" to "0", "YYYY-MM-DD" to "1", "MM/DD" to "2"),
        { cfg.optString("dateFormat", "0") }) { v -> cfg.put("dateFormat", v) })
    dateCard.addView(numberRow("X 位置", "-1 自动居中", cfg, "dateX"))
    dateCard.addView(numberRow("Y 位置", "像素", cfg, "dateY"))
    dateCard.addView(colorRow("颜色", cfg, "dateColor"))
    col.addView(dateCard, matchWrap())
    col.addView(vgap(12))

    // ---------- 星期 ----------
    val weekCard = card()
    weekCard.addView(sectionTitle("星期"))
    weekCard.addView(checkRow("显示星期", cfg, "showWeekday"))
    weekCard.addView(numberRow("X 位置", "-1 自动居中", cfg, "weekdayX"))
    weekCard.addView(numberRow("Y 位置", "像素", cfg, "weekdayY"))
    weekCard.addView(colorRow("颜色", cfg, "weekdayColor"))
    col.addView(weekCard, matchWrap())
    col.addView(vgap(12))

    // ---------- 背景 ----------
    val bgCard = card()
    bgCard.addView(sectionTitle("背景"))
    bgCard.addView(body(if (cfg.optBoolean("background")) "设备里已有一套背景图" else "当前没有背景图").apply {
        setTextColor(C.SUB); setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.5f)
    })
    bgCard.addView(choiceRow("适配", listOf("完整显示" to "0", "铺满裁切" to "1", "拉伸变形" to "2"),
        { ClockStore.fit.ordinal.toString() }) { v ->
        ClockStore.fit = Rgb565.Fit.values()[v.toInt().coerceIn(0, 2)]
    })
    val bgRow = row().apply { setPadding(0, dp(8), 0, 0) }
    bgRow.addView(button("选图上传背景", true) {
        val client = api ?: run { toast("先连接设备"); return@button }
        pick("image/*", MainActivity.REQ_IMAGE) { uri ->
            bg({
                val bmp = decodeScaled(uri)
                val fitted = Rgb565.fit(bmp, ClockStore.fit)
                val bytes = Rgb565.to565(Rgb565.pixels(fitted))
                client.postMultipart("/api/custom/bg?slot=$slot", "cc${slot}_bg.rgb", bytes)
            }) { text, err ->
                if (err != null) toast("背景上传失败：${err.message}") else {
                    toast(text ?: "背景已上传")
                    reloadClock(slot)
                }
            }
        }
    }, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
    bgCard.addView(bgRow)

    val bgRow2 = row().apply { setPadding(0, dp(8), 0, 0) }
    bgRow2.addView(button("用当前画板") {
        val client = api ?: run { toast("先连接设备"); return@button }
        bg({ client.postForm("/api/custom/use-drawing?slot=$slot", emptyMap()) }) { text, err ->
            if (err != null) toast("失败：${err.message}") else {
                toast(text ?: "已用画板做背景")
                reloadClock(slot)
            }
        }
    }, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
    bgRow2.addView(hgap(8))
    bgRow2.addView(button("清空背景") {
        val client = api ?: run { toast("先连接设备"); return@button }
        bg({ client.postForm("/api/custom/bg/clear?slot=$slot", emptyMap()) }) { text, err ->
            if (err != null) toast("失败：${err.message}") else {
                toast(text ?: "背景已清空")
                reloadClock(slot)
            }
        }
    }, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
    bgCard.addView(bgRow2)

    val preview = android.widget.ImageView(this).apply {
        setPadding(0, dp(10), 0, 0)
        adjustViewBounds = true
        scaleType = android.widget.ImageView.ScaleType.FIT_CENTER
    }
    bgCard.addView(preview)
    var backdrop: ByteArray? = null
    bg({
        val cli = api
        if (cli != null) backdrop = cli.getBytes("/api/custom/bg?slot=$slot&t=" + System.currentTimeMillis())
        ""
    }) { _, _ ->
        val bytes = backdrop
        if (bytes != null && bytes.size >= 16384) {
            preview.setImageBitmap(Rgb565.previewBitmap(Rgb565.toPixels(bytes)))
        }
    }
    col.addView(bgCard, matchWrap())
    col.addView(vgap(12))

    // ---------- 操作 ----------
    val actCard = card()
    actCard.addView(sectionTitle("应用"))
    val actRow = row()
    actRow.addView(button("应用到屏幕", true) { pushClock(slot, cfg, save = false) },
        LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
    actRow.addView(hgap(8))
    actRow.addView(button("保存配置") { pushClock(slot, cfg, save = true) },
        LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
    actCard.addView(actRow)
    actCard.addView(body("“应用到屏幕”只改内存，重启回旧值；“保存配置”写 flash 并同时上屏。").apply {
        setTextColor(C.SUB); setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.5f)
    })
    col.addView(actCard, matchWrap())
    return scroll(col)
}

// ---------- 提交 ----------

private fun MainActivity.pushClock(slot: Int, cfg: JSONObject, save: Boolean) {
    val client = api ?: run { toast("先连接设备"); return }
    bg({ applyClock(client, slot, cfg, save) }) { text, err ->
        if (err != null) toast("提交失败：${err.message}") else {
            toast(text ?: "已提交")
            loadStatus(true)
        }
    }
}

/** 整套回写：cfg 里除 slot/background/frameCount 之外的字段全部带上，避免把没动的参数清成 0。 */
private fun applyClock(client: Api, slot: Int, cfg: JSONObject, save: Boolean): String {
    val form = HashMap<String, String>()
    val keys = cfg.keys()
    while (keys.hasNext()) {
        val k = keys.next()
        if (k in CLOCK_SKIP_KEYS) continue
        form[k] = cfg.optString(k, "0")
    }
    form["slot"] = slot.toString()
    form["save"] = if (save) "1" else "0"
    form["show"] = "1"
    return client.postForm("/api/custom/config", form)
}

private fun MainActivity.reloadClock(slot: Int) {
    val client = api ?: return
    bg({ client.get("/api/custom/config?slot=$slot&t=" + System.currentTimeMillis()) }) { text, _ ->
        ClockStore.cfg = runCatching { JSONObject(text ?: "") }.getOrNull()
        refreshTab()
    }
}


// ---------- 小控件 ----------

private fun MainActivity.sectionTitle(text: String): TextView = body(text).apply {
    setTypeface(Typeface.DEFAULT_BOLD)
    setTextSize(TypedValue.COMPLEX_UNIT_SP, 14.5f)
}

private fun MainActivity.valueRow(label: String): Pair<LinearLayout, LinearLayout> {
    val r = row().apply { setPadding(0, dp(6), 0, 0) }
    r.addView(TextView(this).apply {
        this.text = label
        setTextColor(C.SUB)
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 12.5f)
        minWidth = dp(58)
    })
    val box = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }
    r.addView(box, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
    return r to box
}

/** 一排互斥按钮：点了就回写 cfg，并把整排重新上色。 */
private fun MainActivity.choiceRow(
    label: String,
    options: List<Pair<String, String>>,
    current: () -> String,
    onPick: (String) -> Unit
): LinearLayout {
    val (outer, box) = valueRow(label)
    val btns = ArrayList<Button>()
    fun paint() {
        val cur = current()
        btns.forEachIndexed { i, b ->
            val active = options[i].second == cur
            b.background = rounded(if (active) C.ACCENT else 0xFF1D2B44.toInt(), C.LINE, dp(9))
            b.setTextColor(if (active) 0xFF04121A.toInt() else C.TEXT)
        }
    }
    options.forEachIndexed { i, (text, value) ->
        val b = button(text) { onPick(value); paint() }
        b.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12f)
        b.setPadding(dp(8), dp(7), dp(8), dp(7))
        btns.add(b)
        box.addView(b, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f).apply {
            setMargins(0, 0, dp(4), 0)
        })
        if (i == options.lastIndex) paint()
    }
    return outer
}

private fun MainActivity.numberRow(label: String, hint: String, cfg: JSONObject, key: String): LinearLayout {
    val (outer, box) = valueRow(label)
    val e = EditText(this).apply {
        setText(cfg.optString(key, "0"))
        inputType = InputType.TYPE_CLASS_NUMBER or InputType.TYPE_NUMBER_FLAG_SIGNED
        setTextColor(C.TEXT)
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 13f)
        background = rounded(0xFF0E1729.toInt(), C.LINE, dp(8))
        setPadding(dp(10), dp(6), dp(10), dp(6))
        addTextChangedListener(object : TextWatcher {
            override fun beforeTextChanged(s: CharSequence?, a: Int, b: Int, c: Int) {}
            override fun onTextChanged(s: CharSequence?, a: Int, b: Int, c: Int) {}
            override fun afterTextChanged(s: Editable?) {
                val v = s?.toString()?.trim().orEmpty()
                if (v == "-" || v.isEmpty()) return
                cfg.put(key, v)
            }
        })
    }
    box.addView(e, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
    box.addView(TextView(this).apply {
        text = hint
        setTextColor(C.SUB)
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 10.5f)
        setPadding(dp(6), 0, 0, 0)
    })
    return outer
}

private fun MainActivity.colorRow(label: String, cfg: JSONObject, key: String): LinearLayout {
    val (outer, box) = valueRow(label)
    val e = EditText(this).apply {
        setText(c565Hex(cfg.optInt(key, 0xFFFF)))
        setTextColor(C.TEXT)
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 13f)
        inputType = InputType.TYPE_CLASS_TEXT
        background = rounded(0xFF0E1729.toInt(), C.LINE, dp(8))
        setPadding(dp(10), dp(6), dp(10), dp(6))
        addTextChangedListener(object : TextWatcher {
            override fun beforeTextChanged(s: CharSequence?, a: Int, b: Int, c: Int) {}
            override fun onTextChanged(s: CharSequence?, a: Int, b: Int, c: Int) {}
            override fun afterTextChanged(s: Editable?) {
                val hex = s?.toString()?.trim().orEmpty()
                if (hexByPattern.matches(hex)) cfg.put(key, hexTo565(hex).toString())
            }
        })
    }
    box.addView(e, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
    return outer
}

private fun MainActivity.checkRow(label: String, cfg: JSONObject, key: String): LinearLayout {
    val r = row().apply { setPadding(0, dp(6), 0, 0) }
    val cb = CheckBox(this).apply {
        isChecked = cfg.optString(key, "0") == "1"
        setTextColor(C.TEXT)
        text = label
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 13f)
        setOnCheckedChangeListener { _, checked -> cfg.put(key, if (checked) "1" else "0") }
    }
    r.addView(cb)
    return r
}

// ---------- 颜色 ----------

private val hexByPattern = Regex("^#?[0-9a-fA-F]{6}$")

private fun hexTo565(hex: String): Int {
    val h = hex.removePrefix("#")
    val r = h.substring(0, 2).toInt(16) shr 3
    val g = h.substring(2, 4).toInt(16) shr 2
    val b = h.substring(4, 6).toInt(16) shr 3
    return (r shl 11) or (g shl 5) or b
}

private fun c565Hex(v: Int): String {
    val r = (v shr 11 and 0x1F) shl 3
    val g = (v shr 5 and 0x3F) shl 2
    val b = (v and 0x1F) shl 3
    return String.format("#%02X%02X%02X", r, g, b)
}