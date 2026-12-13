package com.cxwl.pixelapp

import android.graphics.Bitmap
import android.graphics.BitmapFactory
import android.graphics.Typeface
import android.net.Uri
import android.util.TypedValue
import android.view.View
import android.view.ViewGroup
import android.widget.Button
import android.widget.ImageView
import android.widget.LinearLayout

object MediaStore {
    var slot = 0
    var fit = Rgb565.Fit.CONTAIN
    var preview: Bitmap? = null
    var animSlot = 0
}

fun MainActivity.decodeScaled(uri: Uri, maxSide: Int = 640): Bitmap {
    val bytes = readUri(uri)
    val bounds = BitmapFactory.Options().apply { inJustDecodeBounds = true }
    BitmapFactory.decodeByteArray(bytes, 0, bytes.size, bounds)
    var sample = 1
    val bigger = maxOf(bounds.outWidth, bounds.outHeight)
    while (bigger / sample > maxSide) sample *= 2
    val opts = BitmapFactory.Options().apply { inSampleSize = sample }
    return BitmapFactory.decodeByteArray(bytes, 0, bytes.size, opts)
        ?: throw ApiException("这张图解码失败，换 JPG/PNG 试试")
}

/** 媒体页：图片 8 槽 + 动图 3 槽，全部按固件的 RGB565 大端格式上传。 */
fun MainActivity.buildMedia(): View {
    val col = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
    pad(col)
    val st = status

    // ---------- 图片 ----------
    val imageCard = card()
    imageCard.addView(body("图片轮播（8 槽）").apply { setTypeface(Typeface.DEFAULT_BOLD) })
    imageCard.addView(body("每张固定 128×64 / 16384 字节。选中槽位后选图上传。").apply {
        setTextColor(C.SUB)
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.5f)
    })

    val slotRow = row().apply { setPadding(0, dp(8), 0, 0) }
    val slotButtons = ArrayList<Button>()
    for (i in 0 until 8) {
        val exists = st?.slots?.getOrNull(i) == true
        val b = button("${i}${if (exists) "✓" else ""}", MediaStore.slot == i) {
            MediaStore.slot = i
            slotButtons.forEachIndexed { idx, btn ->
                btn.background = rounded(if (idx == MediaStore.slot) C.ACCENT else 0xFF1D2B44.toInt(), C.LINE, dp(10))
            }
            toast("已选槽位 $i")
        }
        slotButtons.add(b)
        slotRow.addView(b, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f).apply { setMargins(0, 0, dp(4), 0) })
    }
    imageCard.addView(slotRow)

    // 预览（等比放大，不做平滑，看像素块）
    val preview = ImageView(this).apply {
        setBackgroundColor(0xFF000000.toInt())
        scaleType = ImageView.ScaleType.FIT_CENTER
        MediaStore.preview?.let { setImageBitmap(it) }
    }
    imageCard.addView(preview, LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, dp(120)).apply { topMargin = dp(8) })

    val fitRow = row().apply { setPadding(0, dp(8), 0, 0) }
    Rgb565.Fit.values().forEach { fit ->
        val b = button(fit.label, MediaStore.fit == fit) {
            MediaStore.fit = fit
            val bmp = MediaStore.preview
            if (bmp != null) {
                toast("已切到${fit.label}，重新选图后生效")
            }
        }
        fitRow.addView(b, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f).apply { setMargins(0, 0, dp(4), 0) })
    }
    imageCard.addView(fitRow)

    val pickRow = row().apply { setPadding(0, dp(8), 0, 0) }
    pickRow.addView(button("选图并上传", true) {
        pick("image/*", MainActivity.REQ_IMAGE) { uri ->
            val client = api ?: run {
                toast("先连接设备")
                return@pick
            }
            val slot = MediaStore.slot
            bg({
                val bmp = decodeScaled(uri)
                val fitted = Rgb565.fit(bmp, MediaStore.fit)
                val px = Rgb565.pixels(fitted)
                MediaStore.preview = Rgb565.previewBitmap(px)
                val bytes = Rgb565.to565(px)
                main.post {
                    preview.setImageBitmap(MediaStore.preview)
                    headerSub.text = "上传中… ${bytes.size} 字节"
                }
                client.postMultipart("/api/image?slot=$slot", "slide$slot.rgb", bytes)
            }) { text, err ->
                if (err != null) {
                    toast("上传失败：${err.message}")
                    headerSub.text = "上传失败"
                } else {
                    toast((text ?: "上传成功") + "（槽 $slot）")
                    loadStatus(true)
                }
            }
        }
    }, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
    pickRow.addView(hgap(8))
    pickRow.addView(button("删除该槽") {
        val client = api ?: run {
            toast("先连接设备")
            return@button
        }
        val slot = MediaStore.slot
        confirm("删除图片", "确认删掉槽 $slot 的图片？") {
            bg({ client.postForm("/api/delete", mapOf("slot" to slot.toString())) }) { text, err ->
                if (err != null) toast("删除失败：${err.message}") else {
                    toast(text ?: "已删除")
                    loadStatus(true)
                }
            }
        }
    }, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
    imageCard.addView(pickRow)

    imageCard.addView(
        button("以当前速度开始轮播") {
            val client = api ?: run {
                toast("先连接设备")
                return@button
            }
            val ms = status?.speed ?: 3000
            bg({ client.postForm("/api/carousel", mapOf("speed" to ms.toString())) }) { text, err ->
                if (err != null) toast("失败：${err.message}") else {
                    toast(text ?: "已开始轮播")
                    loadStatus(true)
                }
            }
        },
        LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT)
            .apply { topMargin = dp(8) }
    )
    col.addView(imageCard, matchWrap())
    col.addView(vgap(12))

    // ---------- 动图 ----------
    val animCard = card()
    animCard.addView(body("GIF 动图（3 槽）").apply { setTypeface(Typeface.DEFAULT_BOLD) })
    animCard.addView(body("手机上拆帧 → 128×64 → RGB565，最多 40 帧、2~15 fps，屏上只读不解码。").apply {
        setTextColor(C.SUB)
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.5f)
    })
    val animRow = row().apply { setPadding(0, dp(8), 0, 0) }
    val animButtons = ArrayList<Button>()
    for (i in 0 until 3) {
        val info = st?.anims?.getOrNull(i)
        val b = button("$i" + if (info?.ok == true) " ${info.frames}帧" else " 空", MediaStore.animSlot == i) {
            MediaStore.animSlot = i
            animButtons.forEachIndexed { idx, btn ->
                btn.background = rounded(if (idx == MediaStore.animSlot) C.ACCENT else 0xFF1D2B44.toInt(), C.LINE, dp(10))
            }
        }
        animButtons.add(b)
        animRow.addView(b, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f).apply { setMargins(0, 0, dp(4), 0) })
    }
    animCard.addView(animRow)

    val animInfo = body(
        st?.anims?.getOrNull(MediaStore.animSlot)?.let { a ->
            if (a.ok) "槽 ${MediaStore.animSlot}：${a.frames} 帧 / ${a.fps} fps / ${a.kb} KB" else "槽 ${MediaStore.animSlot}：空"
        } ?: "槽 ${MediaStore.animSlot}：未读取"
    ).apply { setTextColor(C.SUB); setPadding(0, dp(8), 0, 0) }
    animCard.addView(animInfo)

    val gifRow = row().apply { setPadding(0, dp(8), 0, 0) }
    gifRow.addView(button("选 GIF 并上传", true) {
        pick("image/gif", MainActivity.REQ_GIF) { uri ->
            val client = api ?: run {
                toast("先连接设备")
                return@pick
            }
            val slot = MediaStore.animSlot
            toast("正在拆帧…")
            bg({
                val stream = contentResolver.openInputStream(uri) ?: throw ApiException("读不到这个文件")
                val gif = Rgb565.gifFrames(stream, Rgb565.Fit.COVER)
                val pack = Rgb565.animPackage(gif.frames, gif.fps)
                main.post { headerSub.text = "上传动图 ${gif.frames.size} 帧 / ${gif.fps}fps" }
                client.postMultipart("/api/anim/upload?slot=$slot", "anim$slot.bin", pack, "file", 90000) { pct ->
                    main.post { headerSub.text = "上传动图 $pct%" }
                }
            }) { text, err ->
                if (err != null) {
                    toast("动图上传失败：${err.message}")
                    headerSub.text = "动图上传失败"
                } else {
                    toast(text ?: "动图已保存")
                    loadStatus(true)
                }
            }
        }
    }, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
    gifRow.addView(hgap(8))
    gifRow.addView(button("播放该槽") {
        val client = api ?: run {
            toast("先连接设备")
            return@button
        }
        val slot = MediaStore.animSlot
        bg({ client.postForm("/api/anim/show", mapOf("slot" to slot.toString())) }) { text, err ->
            if (err != null) toast("播放失败：${err.message}") else {
                toast(text ?: "正在播放")
                loadStatus(true)
            }
        }
    }, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
    animCard.addView(gifRow)
    animCard.addView(
        button("删除该槽动图") {
            val client = api ?: run {
                toast("先连接设备")
                return@button
            }
            val slot = MediaStore.animSlot
            confirm("删除动图", "确认删掉槽 $slot 的动图？") {
                bg({ client.postForm("/api/anim/delete", mapOf("slot" to slot.toString())) }) { text, err ->
                    if (err != null) toast("删除失败：${err.message}") else {
                        toast(text ?: "已删除")
                        loadStatus(true)
                    }
                }
            }
        },
        LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT)
            .apply { topMargin = dp(8) }
    )
    col.addView(animCard, matchWrap())
    col.addView(vgap(10))
    col.addView(body("如果设备显示 NO FS，先解决 LittleFS 挂载，否则上传会全部失败。").apply {
        setTextColor(C.AMBER)
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.5f)
    })

    return scroll(col)
}