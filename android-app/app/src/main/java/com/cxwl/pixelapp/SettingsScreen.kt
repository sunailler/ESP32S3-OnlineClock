package com.cxwl.pixelapp

import android.graphics.Typeface
import android.util.TypedValue
import android.view.ViewGroup
import android.widget.LinearLayout
import org.json.JSONObject

/** 设置页：设备信息、OTA 升级、重启、清 WiFi、崩溃记录。 */
fun MainActivity.buildSettings(): android.view.View {
    val col = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
    pad(col)

    // 设备信息
    val infoCard = card()
    infoCard.addView(body("设备信息").apply { setTypeface(Typeface.DEFAULT_BOLD) })
    val infoText = body("点下面的按钮读取 /api/about").apply { setTextColor(C.SUB) }
    infoCard.addView(infoText)
    infoCard.addView(
        button("读取设备信息") {
            val client = api ?: run {
                toast("先连接设备")
                return@button
            }
            bg({ client.get("/api/about") }) { text, err ->
                if (err != null) {
                    infoText.text = "读取失败：${err.message}"
                    infoText.setTextColor(C.ERR)
                } else {
                    val o = runCatching { JSONObject(text ?: "{}") }.getOrNull()
                    infoText.text = "产品：${o?.optString("product") ?: "?"}\n版本：${o?.optString("version") ?: "?"}\n构建：${o?.optString("build") ?: "?"}\n完整性：${if (o?.optBoolean("integrity") == true) "正常" else "异常"}"
                    infoText.setTextColor(C.TEXT)
                }
            }
        },
        LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT)
            .apply { topMargin = dp(8) }
    )
    col.addView(infoCard, matchWrap())
    col.addView(vgap(12))

    // OTA
    val otaCard = card()
    otaCard.addView(body("固件升级 (OTA)").apply { setTypeface(Typeface.DEFAULT_BOLD) })
    val otaText = body("设备当前版本未知，点检查更新").apply { setTextColor(C.SUB) }
    otaCard.addView(otaText)
    val otaRow = row().apply { setPadding(0, dp(8), 0, 0) }
    otaRow.addView(button("检查更新") {
        val client = api ?: run {
            toast("先连接设备")
            return@button
        }
        otaText.text = "检查中…"
        bg({ client.get("/api/ota/check", 20000) }) { text, err ->
            if (err != null) {
                otaText.text = "检查失败：${err.message}"
                otaText.setTextColor(C.ERR)
                return@bg
            }
            val o = runCatching { JSONObject(text ?: "{}") }.getOrNull()
            otaText.text = "当前 ${o?.optString("ver") ?: "?"}，线上 ${o?.optString("latest").orEmpty().ifEmpty { "未知" }}\n${o?.optString("msg") ?: ""}"
            otaText.setTextColor(C.TEXT)
            val latest = o?.optString("latest").orEmpty()
            val ver = o?.optString("ver").orEmpty()
            if (latest.isNotEmpty() && latest != ver && latest != "?") {
                confirm("发现新固件", "当前 $ver，线上 $latest。现在让设备自己下载？下载期间屏会短暂黑屏。") {
                    bg({ client.postForm("/api/ota/pull", emptyMap(), 15000) }) { t2, e2 ->
                        toast(if (e2 == null) (t2 ?: "已开始下载") else "拉取失败：${e2?.message}")
                    }
                }
            }
        }
    }, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
    otaRow.addView(hgap(8))
    otaRow.addView(button("传 .bin", true) {
        pick("application/octet-stream", MainActivity.REQ_BIN) { uri ->
            val client = api ?: run {
                toast("先连接设备")
                return@pick
            }
            bg({
                val bytes = readUri(uri)
                if (bytes.size < 200 * 1024) throw ApiException("这个文件太小了，多半不是固件")
                main.post { headerSub.text = "上传固件 ${bytes.size / 1024} KB…" }
                client.postMultipart("/api/ota/upload", "firmware.bin", bytes, "file", 180000) { pct ->
                    main.post { headerSub.text = "上传固件 $pct%" }
                }
            }) { text, err ->
                if (err != null) {
                    toast("上传失败：${err.message}")
                    headerSub.text = "固件上传失败"
                } else {
                    toast((text ?: "上传完成") + "，设备会自动重启")
                    headerSub.text = "固件已上传"
                }
            }
        }
    }, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
    otaCard.addView(otaRow)
    otaCard.addView(body("bin 用 Arduino IDE「导出已编译的二进制文件」得到，路径在 build 目录里。").apply {
        setTextColor(C.SUB)
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.5f)
        setPadding(0, dp(8), 0, 0)
    })
    col.addView(otaCard, matchWrap())
    col.addView(vgap(12))

    // 运维
    val opsCard = card()
    opsCard.addView(body("运维").apply { setTypeface(Typeface.DEFAULT_BOLD) })
    val opsRow = row().apply { setPadding(0, dp(8), 0, 0) }
    opsRow.addView(button("重启设备") {
        val client = api ?: run {
            toast("先连接设备")
            return@button
        }
        confirm("重启设备", "WiFi 和设置都会保留，屏会短暂黑屏。") {
            bg({ client.postForm("/reboot", emptyMap()) }) { _, err ->
                toast(if (err == null) "重启指令已发送" else "指令失败：${err?.message}")
            }
        }
    }, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
    opsRow.addView(hgap(8))
    opsRow.addView(button("清除 WiFi") {
        val client = api ?: run {
            toast("先连接设备")
            return@button
        }
        confirm("清除 WiFi", "设备会重启并回到热点 led / 12345678，需要重新配网。") {
            bg({ client.get("/resetwifi", 8000) }) { _, err ->
                toast(if (err == null) "已清除，等设备开热点" else "失败：${err?.message}")
            }
        }
    }, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
    opsCard.addView(opsRow)
    col.addView(opsCard, matchWrap())
    col.addView(vgap(12))

    // 崩溃记录
    val crashCard = card()
    crashCard.addView(body("上次崩溃").apply { setTypeface(Typeface.DEFAULT_BOLD) })
    val crashText = body(MainActivity.lastCrash ?: "没有记录").apply {
        setTextColor(if (MainActivity.lastCrash == null) C.SUB else C.AMBER)
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 11f)
        setPadding(0, dp(6), 0, 0)
    }
    crashCard.addView(crashText)
    crashCard.addView(
        button("清空记录") {
            clearCrash()
            crashText.text = "没有记录"
            crashText.setTextColor(C.SUB)
        },
        LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT)
            .apply { topMargin = dp(8) }
    )
    col.addView(crashCard, matchWrap())
    col.addView(vgap(12))
    col.addView(body("像素时钟控制台 1.2.0 · 适配 WuyongLab 128×64 固件（API 无版本号）\n参考 WuyongLab/Naodong-Clock 的 APP 交互结构，接口按本项目固件重写。").apply {
        setTextColor(C.SUB)
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 11f)
    })

    return scroll(col)
}