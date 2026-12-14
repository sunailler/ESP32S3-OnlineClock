package com.cxwl.pixelapp

import android.graphics.Typeface
import android.util.TypedValue
import android.view.View
import android.view.ViewGroup
import android.widget.Button
import android.widget.EditText
import android.widget.LinearLayout
import android.widget.SeekBar
import android.widget.TextView

/** 设备页：连接、状态、表盘切换、亮度、轮播速度。 */
fun MainActivity.buildHome(): View {
    val col = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
    pad(col)

    // 连接
    val connectCard = card()
    connectCard.addView(body("设备地址").apply { setTextColor(C.SUB); setTextSize(TypedValue.COMPLEX_UNIT_SP, 12f) })
    val ipEdit = EditText(this).apply {
        setText(ip)
        hint = "192.168.1.100"
        setTextColor(C.TEXT)
        setHintTextColor(C.SUB)
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 15f)
        background = rounded(0xFF0E1729.toInt(), C.LINE, dp(10))
        setPadding(dp(12), dp(10), dp(12), dp(10))
        inputType = android.text.InputType.TYPE_CLASS_TEXT
    }
    connectCard.addView(ipEdit, LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT).apply { topMargin = dp(6) })
    val actions = row().apply { setPadding(0, dp(10), 0, 0) }
    val connectBtn = button("连接并刷新", true) {
        val client = Api(ipEdit.text.toString().trim())
        val base = client.normalize(ipEdit.text.toString())
        if (base.isEmpty()) {
            toast("先填设备 IP")
            return@button
        }
        client.base = base
        api = client
        ip = base
        prefs.edit().putString("ip", ip).apply()
        headerSub.text = "连接 $base …"
        loadStatus(false)
    }
    actions.addView(connectBtn, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
    actions.addView(hgap(8))
    actions.addView(button("仅刷新") { loadStatus(false) }, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
    connectCard.addView(actions)
    connectCard.addView(body("提示：设备连上路由器后热点会关闭，IP 看屏上显示或路由器后台。").apply {
        setTextColor(C.SUB)
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.5f)
        setPadding(0, dp(8), 0, 0)
    })
    col.addView(connectCard, matchWrap())
    col.addView(vgap(12))

    // 状态
    val stateCard = card()
    stateCard.addView(body("当前状态").apply { setTypeface(Typeface.DEFAULT_BOLD) })
    val s = status
    if (s == null) {
        stateCard.addView(body("还没读取到状态").apply { setTextColor(C.SUB) })
    } else {
        stateCard.addView(body("表盘：" + DeviceStatus.FACE_NAMES.getOrElse(s.face) { "?" } + "（${s.face}）"))
        stateCard.addView(body("存储：" + if (s.storage) "LittleFS 正常" else "LittleFS 未挂载").apply {
            setTextColor(if (s.storage) C.OK else C.ERR)
        })
        stateCard.addView(body("图片槽：" + s.slots.mapIndexed { i, v -> if (v) "${i}✓" else "$i·" }.joinToString("  ")))
        val animText = s.anims.mapIndexed { i, a ->
            if (a.ok) "${i}号 ${a.frames}帧/${a.fps}fps/${a.kb}KB" else "${i}号空"
        }.joinToString("；")
        stateCard.addView(body("动图：$animText"))
        val nv = s.novel
        stateCard.addView(body("小说：" + if (nv.ok) "${nv.size / 1024}KB，读到 ${nv.pos / 1024}KB，速度 ${nv.speed}/10" + if (nv.paused) "（暂停）" else "" else "未上传"))
        stateCard.addView(body("轮播间隔：${s.speed} 毫秒").apply { setTextColor(C.SUB) })
    }
    col.addView(stateCard, matchWrap())
    col.addView(vgap(12))

    // 表盘
    val faceCard = card()
    faceCard.addView(body("切换表盘").apply { setTypeface(Typeface.DEFAULT_BOLD) })
    faceCard.addView(body("点一下立刻切到屏上，当前表盘会存进设备设置").apply {
        setTextColor(C.SUB); setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.5f)
    })
    var gridRow: LinearLayout? = null
    for (i in DeviceStatus.FACE_NAMES.indices) {
        if (i % 2 == 0) {
            gridRow = row().apply { setPadding(0, dp(8), 0, 0) }
            faceCard.addView(gridRow)
        }
        val b = button("$i ${DeviceStatus.FACE_NAMES[i]}", s?.face == i) {
            val client = api
            if (client == null) {
                toast("先连接设备")
                return@button
            }
            bg({ client.postForm("/api/show", mapOf("face" to i.toString())) }) { text, err ->
                if (err != null) toast("切换失败：${err.message}") else {
                    toast(text ?: "已切换")
                    loadStatus(true)
                }
            }
        }
        gridRow?.addView(b, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f).apply {
            setMargins(0, 0, dp(4), 0)
        })
        if (i % 2 == 1) gridRow?.addView(hgap(4))
    }
    col.addView(faceCard, matchWrap())
    col.addView(vgap(12))

    // 自定义表盘槽位：设备里能存 4 套自定义时钟，对应网页端的“表盘1~4”。
    // 以前 App 只有“7 自定义时钟”一个按钮，选不了槽位，手机上一直用的是上次在电脑网页里选的那套。
    val slotCard = card()
    slotCard.addView(body("自定义表盘").apply { setTypeface(Typeface.DEFAULT_BOLD) })
    slotCard.addView(body("设备存了 4 套自定义时钟，点一下切到这套并直接上屏（= 网页端 表盘1~4）").apply {
        setTextColor(C.SUB); setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.5f)
    })
    var slotRow: LinearLayout? = null
    for (i in 0 until 4) {
        if (i % 2 == 0) {
            slotRow = row().apply { setPadding(0, dp(8), 0, 0) }
            slotCard.addView(slotRow)
        }
        val current = s != null && s.face == 7 && s.customSlot == i
        val b = button("表盘${i + 1}", current) {
            val client = api
            if (client == null) {
                toast("先连接设备")
                return@button
            }
            bg({ applyCustomSlot(client, i) }) { text, err ->
                if (err != null) toast("切换失败：${err.message}") else {
                    toast(text?.trim() ?: "已切到表盘${i + 1}")
                    loadStatus(true)
                }
            }
        }
        slotRow?.addView(b, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f).apply {
            setMargins(0, 0, dp(4), 0)
        })
        if (i % 2 == 1) slotRow?.addView(hgap(4))
    }
    col.addView(slotCard, matchWrap())
    col.addView(vgap(12))

    // 亮度
    val brightCard = card()
    brightCard.addView(body("亮度").apply { setTypeface(Typeface.DEFAULT_BOLD) })
    val brightLabel = body("当前 ${prefs.getInt("bright", 32)}（范围 24-255，低于 24 会明显抖）").apply { setTextColor(C.SUB) }
    brightCard.addView(brightLabel)
    val brightBar = SeekBar(this).apply {
        max = 255 - 24
        progress = prefs.getInt("bright", 32) - 24
        setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
            override fun onProgressChanged(bar: SeekBar?, value: Int, fromUser: Boolean) {
                brightLabel.text = "当前 ${value + 24}（松手生效）"
            }

            override fun onStartTrackingTouch(bar: SeekBar?) {}
            override fun onStopTrackingTouch(bar: SeekBar?) {
                val value = (bar?.progress ?: 8) + 24
                val client = api
                if (client == null) {
                    toast("先连接设备")
                    return
                }
                prefs.edit().putInt("bright", value).apply()
                bg({ client.postForm("/save", mapOf("bright" to value.toString())) }) { _, err ->
                    toast(if (err == null) "亮度已设为 $value" else "设置失败：${err?.message}")
                }
            }
        })
    }
    brightCard.addView(brightBar)
    col.addView(brightCard, matchWrap())
    col.addView(vgap(12))

    // 轮播
    val carouselCard = card()
    carouselCard.addView(body("图片轮播间隔").apply { setTypeface(Typeface.DEFAULT_BOLD) })
    val speedLabel = body("每张 ${status?.speed ?: 3000} 毫秒").apply { setTextColor(C.SUB) }
    carouselCard.addView(speedLabel)
    val speedBar = SeekBar(this).apply {
        max = 97
        progress = (((status?.speed ?: 3000) - 300) / 100).coerceIn(0, 97)
        setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
            override fun onProgressChanged(bar: SeekBar?, value: Int, fromUser: Boolean) {
                speedLabel.text = "每张 ${300 + value * 100} 毫秒"
            }

            override fun onStartTrackingTouch(bar: SeekBar?) {}
            override fun onStopTrackingTouch(bar: SeekBar?) {
                val ms = 300 + (bar?.progress ?: 27) * 100
                val client = api
                if (client == null) {
                    toast("先连接设备")
                    return
                }
                bg({ client.postForm("/api/carousel", mapOf("speed" to ms.toString())) }) { text, err ->
                    if (err != null) toast("启动失败：${err.message}") else {
                        toast(text ?: "轮播已启动")
                        loadStatus(true)
                    }
                }
            }
        })
    }
    carouselCard.addView(speedBar)
    col.addView(carouselCard, matchWrap())

    return scroll(col)
}

fun matchWrap(): LinearLayout.LayoutParams =
    LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT)

/**
 * 切到第 slot 套自定义表盘并上屏。
 *
 * 设备没有“只改槽位”的接口：POST /api/custom/config 会把 30 多个字段重新写一遍，
 * 缺哪个就用 constrain(x.toInt()) 的默认值，直接只发 slot 会把整套配置清成 0。
 * 所以这里先 GET 把当前配置读回来，原样回填，再补 slot/save=0/show=1 提交。
 */
private fun applyCustomSlot(client: Api, slot: Int): String {
    val cfg = org.json.JSONObject(client.get("/api/custom/config?slot=" + slot + "&t=" + System.currentTimeMillis()))
    val skip = setOf("slot", "background", "frameCount", "error")
    val form = HashMap<String, String>()
    val keys = cfg.keys()
    while (keys.hasNext()) {
        val k = keys.next()
        if (k in skip) continue
        form[k] = cfg.optString(k, "0")
    }
    form["slot"] = slot.toString()
    form["save"] = "0"
    form["show"] = "1"
    return client.postForm("/api/custom/config", form)
}
