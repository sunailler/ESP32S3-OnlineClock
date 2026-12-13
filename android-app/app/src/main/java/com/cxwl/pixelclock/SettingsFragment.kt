package com.cxwl.pixelclock

import android.content.Context
import android.os.Bundle
import android.view.View
import android.widget.Button
import android.widget.EditText
import android.widget.TextView
import androidx.activity.result.contract.ActivityResultContracts
import androidx.fragment.app.Fragment
import org.json.JSONObject

class SettingsFragment : Fragment(R.layout.fragment_settings)  , Refreshable {

    private val main get() = activity as? MainActivity

    private lateinit var editBase: EditText
    private lateinit var editSsid: EditText
    private lateinit var editPass: EditText
    private lateinit var otaInfo: TextView
    private lateinit var btnOtaPull: Button

    private val pickBin =
        registerForActivityResult(ActivityResultContracts.GetContent()) { uri ->
            if (uri == null) return@registerForActivityResult
            otaInfo.text = "正在上传固件…（4MB 大概半分钟，别切后台）"
            btnOtaPull.isEnabled = false
            bg({
                val api = main?.api ?: error("界面已关闭")
                val bytes = Rgb565.readAll(requireContext(), uri)
                api.otaUpload(bytes)
                "上传完成 ${bytes.size / 1024}KB，设备正在校验并重启，约 20 秒后回来"
            }) { r ->
                otaInfo.text = r.getOrElse { "升级失败：${it.message}" }
            }
        }

    override fun onViewCreated(view: View, savedInstanceState: Bundle?) {
        editBase = view.findViewById(R.id.editBase)
        editSsid = view.findViewById(R.id.editSsid)
        editPass = view.findViewById(R.id.editPass)
        otaInfo = view.findViewById(R.id.otaInfo)
        btnOtaPull = view.findViewById(R.id.btnOtaPull)

        val crashText = view.findViewById<TextView>(R.id.crashText)
        val crash = CrashLog.read(requireContext())
        crashText.text = crash?.take(2000) ?: "没有记录"
        view.findViewById<Button>(R.id.btnClearCrash).setOnClickListener {
            CrashLog.clear(requireContext())
            crashText.text = "没有记录"
            toast("已清空")
        }

        val prefs = requireContext().getSharedPreferences("app", Context.MODE_PRIVATE)
        editBase.setText(prefs.getString("base", "192.168.124.2"))
        editSsid.setText(prefs.getString("ssid", ""))
        btnOtaPull.isEnabled = false

        view.findViewById<Button>(R.id.btnSaveBase).setOnClickListener {
            val b = editBase.text.toString()
            main?.reloadBase(b)
            toast("已切到 ${Api.normalize(b)}")
        }

        view.findViewById<Button>(R.id.btnTest).setOnClickListener {
            bg({
                val st = main?.api?.status() ?: error("界面已关闭")
                "连接成功 · 表盘 ${st.optInt("face")} · 空闲存储 ${st.optString("storage")}"
            }) { r ->
                toast(r.getOrElse { "连不上：${it.message}" })
            }
        }

        view.findViewById<Button>(R.id.btnSaveWifi).setOnClickListener {
            val ssid = editSsid.text.toString().trim()
            if (ssid.isEmpty()) {
                toast("先填 WiFi 名称")
                return@setOnClickListener
            }
            val fields = mutableMapOf("ssid" to ssid)
            val pass = editPass.text.toString()
            if (pass.isNotEmpty()) fields["pass"] = pass
            bg({ main?.api?.saveSettings(fields) ?: "" }) { r ->
                toast(r.getOrElse { "写入失败：${it.message}" })
                editPass.setText("")
            }
        }

        view.findViewById<Button>(R.id.btnOtaCheck).setOnClickListener {
            otaInfo.text = "正在问 GitHub…"
            bg({
                val api = main?.api ?: error("界面已关闭")
                val info = runCatching { api.otaInfo() }.getOrNull()
                val cur = info?.optString("version").orEmpty().ifBlank { info?.optString("fw").orEmpty() }
                val check = api.otaCheck()
                "本机版本 $cur\n仓库返回：$check"
            }) { r ->
                val text = r.getOrElse { "检查失败：${it.message}" }
                otaInfo.text = text
                btnOtaPull.isEnabled = r.isSuccess
            }
        }

        btnOtaPull.setOnClickListener {
            otaInfo.text = "已通知设备下载，正在安装…"
            btnOtaPull.isEnabled = false
            bg({ main?.api?.otaPull() ?: "" }) { r ->
                otaInfo.text = r.getOrElse { "启动失败：${it.message}" } +
                        "\n设备在后台下载，1 分钟左右自动重启，重启后刷新状态确认版本。"
            }
        }

        view.findViewById<Button>(R.id.btnOtaBin).setOnClickListener {
            pickBin.launch("application/octet-stream")
        }

        main?.latestStatus()?.let { onStatus(it) }
    }

    override fun onStatus(status: JSONObject) {
        val storage = status.optString("storage")
        if (storage.isNotBlank() && otaInfo.text.startsWith("读取中")) {
            otaInfo.text = "设备在线 · 空闲存储 $storage"
        }
    }
}