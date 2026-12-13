package com.cxwl.pixelapp

import android.app.Activity
import org.junit.Assert.assertNotNull
import org.junit.Test
import org.junit.runner.RunWith
import org.robolectric.Robolectric
import org.robolectric.RobolectricTestRunner
import org.robolectric.annotation.Config

@RunWith(RobolectricTestRunner::class)
@Config(sdk = [34])
class LaunchTest {

    @Test
    fun startsAndSwitchesAllTabs() {
        val controller = Robolectric.buildActivity(MainActivity::class.java).setup()
        val activity: Activity = controller.get()
        assertNotNull(activity)
        val main = activity as MainActivity
        for (i in MainActivity.TABS.indices) {
            main.select(i)
        }
        controller.pause().stop().destroy()
    }
}
