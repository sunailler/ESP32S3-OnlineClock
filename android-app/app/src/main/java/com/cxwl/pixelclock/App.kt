package com.cxwl.pixelclock

import android.app.Application

class App : Application() {

    override fun onCreate() {
        super.onCreate()
        val prev = Thread.getDefaultUncaughtExceptionHandler()
        Thread.setDefaultUncaughtExceptionHandler { thread, e ->
            runCatching { CrashLog.write(this, e) }
            prev?.uncaughtException(thread, e)
        }
    }
}