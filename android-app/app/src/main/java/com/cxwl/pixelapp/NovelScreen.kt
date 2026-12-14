package com.cxwl.pixelapp

import android.graphics.Typeface
import android.util.TypedValue
import android.view.ViewGroup
import android.widget.LinearLayout
import android.widget.SeekBar

/** 小说页：上传 TXT（UTF-8/GBK 固件自动识别）+ 播放控制 + 10 档速度。 */
fun MainActivity.buildNovel(): android.view.View {
    val col = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
    pad(col)
    val nv = status?.novel

    val card1 = card()
    card1.addView(body("TXT 小说滚动").apply { setTypeface(Typeface.DEFAULT_BOLD) })
    card1.addView(body("屏上一行 8 个字、四行一屏，逐行上滚；上限 2MB，每 60 秒记一次断点。").apply {
        setTextColor(C.SUB)
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.5f)
    })
    card1.addView(body(
        when {
            nv == null -> "还没读到设备状态"
            !nv.ok -> "设备里还没有小说"
            else -> "在读 ${nv.size / 1024} KB，进度 ${nv.pos / 1024} KB" + if (nv.paused) "（已暂停）" else "（播放中）"
        }
    ).apply {
        setTextColor(if (nv?.ok == true) C.TEXT else C.SUB)
        setPadding(0, dp(8), 0, 0)
    })

    card1.addView(
        button("选 TXT 并上传", true) {
            pick("text/*", MainActivity.REQ_TXT) { uri ->
                val client = api ?: run {
                    toast("先连接设备")
                    return@pick
                }
                bg({
                    val bytes = readUri(uri)
                    if (bytes.size > 2 * 1024 * 1024) throw ApiException("文件 ${bytes.size / 1024} KB 超过 2MB 上限，请分卷")
                    if (bytes.size < 16) throw ApiException("文件只有 ${bytes.size} 字节，不像是正常的 TXT")
                    main.post { headerSub.text = "上传小说 ${bytes.size / 1024} KB…" }
                    val reply = try {
                        client.postMultipart("/api/novel/upload", "novel.txt", bytes, "file", 90000) { pct ->
                            main.post { headerSub.text = "上传小说 $pct%" }
                        }
                    } catch (e: ApiException) {
                        // 个别固件版本把路由挂在 /api/novel 上，404 时自动重试一次
                        if (e.message?.contains("HTTP 404") == true) {
                            client.postMultipart("/api/novel", "novel.txt", bytes, "file", 90000, null)
                        } else throw e
                    }
                    Thread.sleep(250)
                    val jo = org.json.JSONObject(client.get("/api/status"))
                    val nvj = jo.optJSONObject("novel")
                    val devSize = nvj?.optInt("size") ?: 0
                    val ok = nvj?.optBoolean("ok") == true
                    if (!ok || devSize * 10 < bytes.size * 8) {
                        throw ApiException(
                            "设备回了「${reply.trim().ifEmpty { "ok" }}」，但设备里只读到 $devSize 字节（应为 ${bytes.size}），文件没写进 LittleFS。\n" +
                                "先执行一次 /api/fs/format 再传。"
                        )
                    }
                    "已上传 ${bytes.size / 1024} KB，设备读到 ${devSize / 1024} KB"
                }) { text, err ->
                    if (err != null) {
                        headerSub.text = "小说上传失败"
                        headerSub.setTextColor(C.ERR)
                        confirm("小说上传失败", err.message ?: "未知错误", {})
                    } else {
                        headerSub.setTextColor(C.OK)
                        headerSub.text = text ?: "已上传"
                        toast(text ?: "已上传")
                        loadStatus(true)
                    }
                }
            }
        },
        LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT)
            .apply { topMargin = dp(10) }
    )
    col.addView(card1, matchWrap())
    col.addView(vgap(12))

    val card2 = card()
    card2.addView(body("播放控制").apply { setTypeface(Typeface.DEFAULT_BOLD) })
    val ctrlRow = row().apply { setPadding(0, dp(8), 0, 0) }
    val actions = listOf("play" to "播放", "pause" to "暂停", "reset" to "回到开头")
    actions.forEachIndexed { i, pair ->
        val b = button(pair.second) {
            val client = api ?: run {
                toast("先连接设备")
                return@button
            }
            bg({ client.postForm("/api/novel/ctrl", mapOf("action" to pair.first)) }) { text, err ->
                if (err != null) toast("失败：${err.message}") else {
                    toast(text ?: "ok")
                    loadStatus(true)
                }
            }
        }
        ctrlRow.addView(b, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f).apply { setMargins(0, 0, dp(6), 0) })
    }
    card2.addView(ctrlRow)

    val speedLabel = body("速度 ${nv?.speed ?: 5}/10（数字越大越快）").apply {
        setTextColor(C.SUB)
        setPadding(0, dp(10), 0, 0)
    }
    card2.addView(speedLabel)
    val bar = SeekBar(this).apply {
        max = 9
        progress = ((nv?.speed ?: 5) - 1).coerceIn(0, 9)
        setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
            override fun onProgressChanged(b: SeekBar?, value: Int, fromUser: Boolean) {
                speedLabel.text = "速度 ${value + 1}/10（数字越大越快）"
            }

            override fun onStartTrackingTouch(b: SeekBar?) {}
            override fun onStopTrackingTouch(b: SeekBar?) {
                val client = api ?: run {
                    toast("先连接设备")
                    return
                }
                val v = (b?.progress ?: 4) + 1
                bg({ client.postForm("/api/novel/ctrl", mapOf("action" to "speed", "v" to v.toString())) }) { text, err ->
                    if (err != null) toast("设置失败：${err.message}") else toast(text ?: "已调整")
                }
            }
        })
    }
    card2.addView(bar)
    col.addView(card2, matchWrap())
    col.addView(vgap(10))
    col.addView(body("GBK 和 UTF-8 都由固件自动判断，不用转换；传完会自动从头开始读。").apply {
        setTextColor(C.SUB)
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.5f)
    })

    return scroll(col)
}