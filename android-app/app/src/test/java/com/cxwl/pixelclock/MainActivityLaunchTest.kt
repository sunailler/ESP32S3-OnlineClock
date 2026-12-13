package com.cxwl.pixelclock

import org.junit.Assert.assertNotNull
import org.junit.Test
import org.junit.runner.RunWith
import org.robolectric.Robolectric
import org.robolectric.RobolectricTestRunner
import org.robolectric.annotation.Config

@RunWith(RobolectricTestRunner::class)
@Config(sdk = [34])
class MainActivityLaunchTest {

    @Test
    fun launchesWithoutCrash() {
        val controller = Robolectric.buildActivity(MainActivity::class.java).create()
        assertNotNull(controller.get())
    }

    @Test
    fun eachTabInflates() {
        val c = Robolectric.buildActivity(MainActivity::class.java).create()
        val act = c.get()
        for (id in intArrayOf(R.id.tab_clock, R.id.tab_media, R.id.tab_novel, R.id.tab_settings)) {
            val view = act.findViewById<android.view.View>(R.id.bottomNav)
            if (view is com.google.android.material.bottomnavigation.BottomNavigationView) {
                view.selectedItemId = id
            }
            org.robolectric.shadows.ShadowLooper.idleMainLooper()
        }
    }
}