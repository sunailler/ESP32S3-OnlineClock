package com.cxwl.pixelclock

import android.os.Bundle
import android.view.View
import android.widget.Button
import android.widget.LinearLayout
import android.widget.SeekBar
import android.widget.TextView
import androidx.fragment.app.Fragment
import org.json.JSONObject

class ClockFragment : Fragment(R.layout.fragment_clock)  , Refreshable {

    private val main get() = activity as? MainActivity

    private lateinit var faceNow: TextView
    private lateinit var brightLabel: TextView
    private lateinit var brightBar: SeekBar
    private lateinit var carouselLabel: TextView
    private lateinit var carouselBar: SeekBar
    private var faceButtons = mutableListOf<Button>()

    override fun onViewCreated(view: View, savedInstanceState: Bundle?) {
        faceNow = view.findViewById(R.id.faceNow)
        brightLabel = view.findViewById(R.id.brightLabel)
        brightBar = view.findViewById(R.id.brightBar)
        carouselLabel = view.findViewById(R.id.carouselLabel)
        carouselBar = view.findViewById(R.id.carouselBar)

        buildFaceGrid(view.findViewById(R.id.faceGrid))

        brightBar.setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
            override fun onProgressChanged(sb: SeekBar?, progress: Int, fromUser: Boolean) {
                brightLabel.text = "当前亮度 ${24 + progress}"
            }

            override fun onStartTrackingTouch(sb: SeekBar?) {}
            override fun onStopTrackingTouch(sb: SeekBar?) {
                val value = 24 + (sb?.progress ?: 0)
                bg({ main?.api?.form("/save", mapOf("bright" to value.toString())) ?: "" }) { r ->
                    toast(r.getOrNull()?.let { "亮度已设为 $value" } ?: "设置失败：${r.exceptionOrNull()?.message}")
                }
            }
        })

        carouselBar.setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
            override fun onProgressChanged(sb: SeekBar?, progress: Int, fromUser: Boolean) {
                carouselLabel.text = "每张停留 ${"%.1f".format((500 + progress * 250) / 1000f)} 秒"
            }

            override fun onStartTrackingTouch(sb: SeekBar?) {}
            override fun onStopTrackingTouch(sb: SeekBar?) {}
        })

        view.findViewById<Button>(R.id.btnCarousel).setOnClickListener {
            val ms = 500 + carouselBar.progress * 250
            bg({ main?.api?.carousel(ms) ?: "" }) { r ->
                toast(r.getOrElse { "失败：${it.message}" })
            }
        }

        view.findViewById<Button>(R.id.btnNext).setOnClickListener {
            bg({ main?.api?.nextFace() ?: "" }) { r -> if (r.isFailure) toast("失败：${r.exceptionOrNull()?.message}") }
        }

        view.findViewById<Button>(R.id.btnPrev).setOnClickListener {
            // 协议只有 next，没有 prev；往前退就是切到 (当前-1+10)%10
            val face = main?.latestStatus()?.optInt("face", 0) ?: 0
            val target = (face - 1 + MainActivity.FACES.size) % MainActivity.FACES.size
            bg({ main?.api?.showFace(target) ?: "" }) { r ->
                if (r.isFailure) toast("失败：${r.exceptionOrNull()?.message}")
            }
        }

        view.findViewById<Button>(R.id.btnReboot).setOnClickListener {
            bg({ main?.api?.reboot() ?: "" }) { r ->
                toast(if (r.isSuccess) "已发送重启命令" else "失败：${r.exceptionOrNull()?.message}")
            }
        }

        main?.latestStatus()?.let { onStatus(it) }
    }

    private fun buildFaceGrid(container: LinearLayout) {
        container.removeAllViews()
        val names = MainActivity.FACES
        var i = 0
        while (i < names.size) {
            val row = LinearLayout(requireContext()).apply {
                orientation = LinearLayout.HORIZONTAL
                layoutParams = LinearLayout.LayoutParams(
                    LinearLayout.LayoutParams.MATCH_PARENT,
                    LinearLayout.LayoutParams.WRAP_CONTENT
                )
            }
            for (j in 0 until 2) {
                if (i + j >= names.size) {
                    row.addView(View(requireContext()), LinearLayout.LayoutParams(0, 1, 1f))
                    continue
                }
                val idx = i + j
                val b = Button(requireContext()).apply {
                    text = names[idx]
                    textSize = 13f
                    isAllCaps = false
                    layoutParams = LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f)
                    setOnClickListener { pick(idx) }
                }
                faceButtons.add(b)
                row.addView(b)
            }
            container.addView(row)
            i += 2
        }
    }

    private fun pick(face: Int) {
        bg({ main?.api?.showFace(face) ?: "" }) { r ->
            if (r.isSuccess) {
                toast("已切到${MainActivity.FACES.getOrElse(face) { "" }}")
                markFace(face)
            } else {
                toast("切换失败：${r.exceptionOrNull()?.message}")
            }
        }
    }

    private fun markFace(face: Int) {
        faceNow.text = "当前：${MainActivity.FACES.getOrElse(face) { "?" }}"
        faceButtons.forEachIndexed { i, b ->
            b.alpha = if (i == face) 1f else 0.55f
        }
    }

    override fun onStatus(status: JSONObject) {
        markFace(status.optInt("face", 0))
    }
}