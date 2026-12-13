package com.cxwl.pixelclock

import android.graphics.BitmapFactory
import android.net.Uri
import android.os.Bundle
import android.view.View
import android.widget.ArrayAdapter
import android.widget.Button
import android.widget.ImageView
import android.widget.Spinner
import android.widget.TextView
import androidx.activity.result.contract.ActivityResultContracts
import androidx.fragment.app.Fragment
import org.json.JSONObject

class MediaFragment : Fragment(R.layout.fragment_media)  , Refreshable {

    private val main get() = activity as? MainActivity

    private lateinit var slotHint: TextView
    private lateinit var imgPreview: ImageView
    private lateinit var animHint: TextView
    private lateinit var gifInfo: TextView
    private lateinit var btnUploadAnim: Button
    private lateinit var fitSpinner: Spinner
    private lateinit var animFitSpinner: Spinner
    private lateinit var animSlotSpinner: Spinner

    private var pickedImages: List<Uri> = emptyList()
    private var animBin: ByteArray? = null

    private val pickImages =
        registerForActivityResult(ActivityResultContracts.GetMultipleContents()) { uris ->
            if (uris.isNullOrEmpty()) return@registerForActivityResult
            pickedImages = uris
            loadPreview(uris.first())
            toast("选了 ${uris.size} 张，点「上传到空位」")
        }

    private val pickGif =
        registerForActivityResult(ActivityResultContracts.GetContent()) { uri ->
            if (uri == null) return@registerForActivityResult
            animBin = null
            btnUploadAnim.isEnabled = false
            gifInfo.text = "正在拆帧…"
            val fit = fitOf(animFitSpinner)
            bg({
                val bytes = Rgb565.readAll(requireContext(), uri)
                val anim = Rgb565.gifToAnim(bytes, fit)
                animBin = Rgb565.buildAnimBin(anim)
                "帧数 ${anim.frames.size} · ${anim.fps}fps · ${anim.durationMs / 1000f}s · ${animBin!!.size / 1024}KB"
            }) { r ->
                if (r.isSuccess) {
                    gifInfo.text = r.getOrNull()
                    btnUploadAnim.isEnabled = true
                } else {
                    gifInfo.text = "拆帧失败"
                    toast("拆帧失败：${r.exceptionOrNull()?.message}")
                }
            }
        }

    override fun onViewCreated(view: View, savedInstanceState: Bundle?) {
        slotHint = view.findViewById(R.id.slotHint)
        imgPreview = view.findViewById(R.id.imgPreview)
        animHint = view.findViewById(R.id.animHint)
        gifInfo = view.findViewById(R.id.gifInfo)
        btnUploadAnim = view.findViewById(R.id.btnUploadAnim)
        fitSpinner = view.findViewById(R.id.fitSpinner)
        animFitSpinner = view.findViewById(R.id.animFitSpinner)
        animSlotSpinner = view.findViewById(R.id.animSlotSpinner)

        val fits = Rgb565.Fit.values().map { it.label }
        fitSpinner.adapter = ArrayAdapter(requireContext(), android.R.layout.simple_spinner_dropdown_item, fits)
        animFitSpinner.adapter = ArrayAdapter(requireContext(), android.R.layout.simple_spinner_dropdown_item, fits)
        animSlotSpinner.adapter = ArrayAdapter(
            requireContext(), android.R.layout.simple_spinner_dropdown_item,
            listOf("动图 1", "动图 2", "动图 3")
        )

        btnUploadAnim.isEnabled = false

        view.findViewById<Button>(R.id.btnPickImages).setOnClickListener { pickImages.launch("image/*") }
        view.findViewById<Button>(R.id.btnPickGif).setOnClickListener { pickGif.launch("image/*") }

        view.findViewById<Button>(R.id.btnUploadImages).setOnClickListener { uploadImages() }
        btnUploadAnim.setOnClickListener { uploadAnim() }

        view.findViewById<Button>(R.id.btnPlayAnim).setOnClickListener {
            val slot = animSlotSpinner.selectedItemPosition
            bg({ main?.api?.showAnim(slot) ?: "" }) { r ->
                toast(if (r.isSuccess) "播放动图 ${slot + 1}" else "失败：${r.exceptionOrNull()?.message}")
            }
        }

        view.findViewById<Button>(R.id.btnDeleteAnim).setOnClickListener {
            val slot = animSlotSpinner.selectedItemPosition
            bg({ main?.api?.deleteAnim(slot) ?: "" }) { r ->
                toast(if (r.isSuccess) "已删除动图 ${slot + 1}" else "失败：${r.exceptionOrNull()?.message}")
            }
        }

        main?.latestStatus()?.let { onStatus(it) }
    }

    private fun fitOf(spinner: Spinner): Rgb565.Fit =
        Rgb565.Fit.values().getOrElse(spinner.selectedItemPosition) { Rgb565.Fit.CONTAIN }

    private fun loadPreview(uri: Uri) {
        bg({
            val bytes = Rgb565.readAll(requireContext(), uri)
            val src = BitmapFactory.decodeByteArray(bytes, 0, bytes.size) ?: error("图片读不出来")
            val panel = Rgb565.scaleToPanel(src, fitOf(fitSpinner))
            panel
        }) { r ->
            r.getOrNull()?.let { imgPreview.setImageBitmap(it) }
        }
    }

    private fun uploadImages() {
        if (pickedImages.isEmpty()) {
            toast("先选图片")
            return
        }
        val fit = fitOf(fitSpinner)
        bg({
            val api = main?.api ?: error("界面已关闭")
            val st = api.status()
            val slots = st.optJSONArray("slots") ?: error("状态里没有槽位")
            val empty = (0 until slots.length()).filter { !slots.optBoolean(it, false) }
            if (empty.isEmpty()) error("8 个位置都满了，先删一张")
            if (pickedImages.size > empty.size) error("空位只有 ${empty.size} 个，选了 ${pickedImages.size} 张")
            var ok = 0
            pickedImages.forEachIndexed { i, uri ->
                val bytes = Rgb565.readAll(requireContext(), uri)
                val rgb = Rgb565.imageTo565(bytes, fit)
                api.uploadSlide(empty[i], rgb)
                ok++
            }
            "上传了 $ok 张，已写入空位"
        }) { r ->
            toast(r.getOrElse { "上传失败：${it.message}" })
            pickedImages = emptyList()
        }
    }

    private fun uploadAnim() {
        val bin = animBin ?: return
        val slot = animSlotSpinner.selectedItemPosition
        btnUploadAnim.isEnabled = false
        gifInfo.text = "正在上传 ${bin.size / 1024}KB…"
        bg({
            val api = main?.api ?: error("界面已关闭")
            api.uploadAnim(slot, bin)
            runCatching { api.showAnim(slot) }
            "上传完成，已切到动图 ${slot + 1}"
        }) { r ->
            gifInfo.text = r.getOrElse { "上传失败：${it.message}" }
            btnUploadAnim.isEnabled = true
        }
    }

    override fun onStatus(status: JSONObject) {
        val slots = status.optJSONArray("slots")
        if (slots != null) {
            val used = (0 until slots.length()).count { slots.optBoolean(it, false) }
            slotHint.text = "已有 $used 张，空位 ${slots.length() - used} 个"
        }
        val anims = status.optJSONArray("anims")
        if (anims != null) {
            val sb = StringBuilder("动图：")
            for (i in 0 until anims.length()) {
                val a = anims.optJSONObject(i) ?: continue
                sb.append("${i + 1}=")
                sb.append(
                    if (a.optBoolean("ok")) "${a.optInt("frames")}帧/${a.optInt("fps")}fps/${a.optInt("kb")}KB"
                    else "空"
                )
                if (i < anims.length() - 1) sb.append("  ")
            }
            animHint.text = sb.toString()
        }
    }
}