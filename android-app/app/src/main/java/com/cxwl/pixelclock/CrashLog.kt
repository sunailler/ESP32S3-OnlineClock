package com.cxwl.pixelclock

import android.content.Context
import java.io.File

/**
 * 崩溃存档：写到应用自己的外部目录（不需要存储权限），
 * 路径 /sdcard/Android/data/com.cxwl.pixelclock/files/last_crash.txt
 * 装到手机上真闪退时，把它读出来就知道是哪一行了。
 */
object CrashLog {

    fun file(ctx: Context): File {
        val dir = ctx.getExternalFilesDir(null) ?: ctx.filesDir
        return File(dir, "last_crash.txt")
    }

    fun write(ctx: Context, e: Throwable): File? = runCatching {
        val f = file(ctx)
        f.writeText(
            "time: " + java.text.SimpleDateFormat("yyyy-MM-dd HH:mm:ss", java.util.Locale.CHINA)
                .format(java.util.Date()) + "\n\n" + android.util.Log.getStackTraceString(e)
        )
        f
    }.getOrNull()

    fun read(ctx: Context): String? = runCatching {
        val f = file(ctx)
        if (f.exists()) f.readText() else null
    }.getOrNull()

    fun clear(ctx: Context) {
        runCatching { file(ctx).delete() }
    }
}