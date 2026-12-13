package com.cxwl.pixelclock

import android.net.Uri
import android.os.Bundle
import android.view.View
import android.widget.Button
import android.widget.TextView
import androidx.activity.result.contract.ActivityResultContracts
import androidx.fragment.app.Fragment
import org.json.JSONObject

class NovelFragment : Fragment(R.layout.fragment_novel)  , Refreshable {

    private val main get() = activity as? MainActivity

    private lateinit var novelState: TextView
    private lateinit var txtInfo: TextView
    private lateinit var txtPreview: TextView
    private lateinit var novelSpeed: TextView
    private lateinit var btnUploadTxt: Button

    private var pickedUri: Uri? = null
    private var speedIndex = 5

    private val SPEED_NAMES = listOf(
        "6.0s/行", "4.5s/行", "3.4s/行", "2.6s/行", "2.0s/行",
        "1.5s/行", "1.1s/行", "0.8s/行", "0.6s/行", "0.45s/行"
    )

    private val pickTxt =
        registerForActivityResult(ActivityResultContracts.GetContent()) { uri ->
            if (uri == null) return@registerForActivityResult
            pickedUri = uri
            btnUploadTxt.isEnabled = false
            txtInfo.text = "正在读取…"
            bg({
                val bytes = Rgb565.readAll(requireContext(), uri)
                val text = TextCodec.toUtf8String(bytes)
                Triple(text, bytes.size, text.length)
            }) { r ->
                val res = r.getOrNull()
                if (res == null) {
                    txtInfo.text = "读取失败：${r.exceptionOrNull()?.message}"
                } else {
                    val (text, size, chars) = res
                    txtInfo.text = "${size / 1024}KB · 约${chars}字" +
                            if (size > 2 * 1024 * 1024) "（超过 2MB 上限，传上去可能被设备拒绝）" else ""
                    txtPreview.text = text.take(300).replace("\r", "")
                    btnUploadTxt.isEnabled = true
                }
            }
        }

    override fun onViewCreated(view: View, savedInstanceState: Bundle?) {
        novelState = view.findViewById(R.id.novelState)
        txtInfo = view.findViewById(R.id.txtInfo)
        txtPreview = view.findViewById(R.id.txtPreview)
        novelSpeed = view.findViewById(R.id.novelSpeed)
        btnUploadTxt = view.findViewById(R.id.btnUploadTxt)
        btnUploadTxt.isEnabled = false

        view.findViewById<Button>(R.id.btnPickTxt).setOnClickListener { pickTxt.launch("text/*") }

        btnUploadTxt.setOnClickListener {
            val uri = pickedUri ?: return@setOnClickListener
            btnUploadTxt.isEnabled = false
            txtInfo.text = "正在上传…"
            bg({
                val api = main?.api ?: error("界面已关闭")
                val bytes = Rgb565.readAll(requireContext(), uri)
                val utf8 = TextCodec.toUtf8String(bytes).toByteArray(Charsets.UTF_8)
                api.uploadNovel(utf8)
                runCatching { api.showFace(9) }
                "已上传 ${utf8.size / 1024}KB，开始滚动"
            }) { r ->
                txtInfo.text = r.getOrElse { "上传失败：${it.message}" }
                btnUploadTxt.isEnabled = true
            }
        }

        view.findViewById<Button>(R.id.btnPlay).setOnClickListener { ctrl("play") }
        view.findViewById<Button>(R.id.btnPause).setOnClickListener { ctrl("pause") }
        view.findViewById<Button>(R.id.btnRewind).setOnClickListener { ctrl("reset") }
        view.findViewById<Button>(R.id.btnSlow).setOnClickListener {
            if (speedIndex > 0) speedIndex--
            ctrl("speed", speedIndex + 1)
        }
        view.findViewById<Button>(R.id.btnFast).setOnClickListener {
            if (speedIndex < SPEED_NAMES.size - 1) speedIndex++
            ctrl("speed", speedIndex + 1)
        }
        view.findViewById<Button>(R.id.btnShowNovel).setOnClickListener {
            bg({ main?.api?.showFace(9) ?: "" }) { r ->
                toast(if (r.isSuccess) "已切到小说表盘" else "失败：${r.exceptionOrNull()?.message}")
            }
        }

        novelSpeed.text = "速度 ${speedIndex + 1}/10（${SPEED_NAMES[speedIndex]}）"
        main?.latestStatus()?.let { onStatus(it) }
    }

    private fun ctrl(action: String, v: Int? = null) {
        bg({ main?.api?.novelCtrl(action, v ?: 0) ?: "" }) { r ->
            if (r.isFailure) toast("失败：${r.exceptionOrNull()?.message}")
        }
        if (action == "speed") novelSpeed.text = "速度 ${v ?: 1}/10（${SPEED_NAMES[(v ?: 1) - 1]}）"
    }

    override fun onStatus(status: JSONObject) {
        val n = status.optJSONObject("novel") ?: return
        if (!n.optBoolean("ok")) {
            novelState.text = "设备里还没有小说文件"
            return
        }
        val size = n.optLong("size")
        val pos = n.optLong("pos")
        val percent = if (size > 0) (pos * 100 / size) else 0
        val paused = n.optBoolean("pause")
        novelState.text = "已装 ${size / 1024}KB · 读到 ${percent}% · " +
                (if (paused) "已暂停" else "滚动中") + " · 速度 ${n.optInt("speed")}/10"
        val sp = n.optInt("speed", 0)
        if (sp in 1..10) {
            speedIndex = sp - 1
            novelSpeed.text = "速度 $sp/10（${SPEED_NAMES[speedIndex]}）"
        }
    }
}