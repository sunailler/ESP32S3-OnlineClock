package com.cxwl.pixelapp

import android.content.Context
import android.graphics.Color
import android.graphics.drawable.GradientDrawable
import android.util.TypedValue
import android.view.Gravity
import android.view.View
import android.widget.Button
import android.widget.LinearLayout
import android.widget.TextView

object C {
    const val BG = 0xFF0B1220.toInt()
    const val CARD = 0xFF141E30.toInt()
    const val LINE = 0xFF24324A.toInt()
    const val TEXT = 0xFFF1F5F9.toInt()
    const val SUB = 0xFF94A3B8.toInt()
    const val ACCENT = 0xFF22D3EE.toInt()
    const val AMBER = 0xFFF59E0B.toInt()
    const val OK = 0xFF34D399.toInt()
    const val ERR = 0xFFF87171.toInt()
}

fun Context.dp(v: Int): Int = TypedValue.applyDimension(
    TypedValue.COMPLEX_UNIT_DIP, v.toFloat(), resources.displayMetrics
).toInt()

fun Context.dpF(v: Float): Float = TypedValue.applyDimension(
    TypedValue.COMPLEX_UNIT_DIP, v, resources.displayMetrics
)

fun rounded(fill: Int, stroke: Int = 0, radius: Int = 16): GradientDrawable {
    val d = GradientDrawable()
    d.shape = GradientDrawable.RECTANGLE
    d.cornerRadius = radius.toFloat()
    d.setColor(fill)
    if (stroke != 0) d.setStroke(1, stroke)
    return d
}

fun Context.title(text: String): TextView = TextView(this).apply {
    this.text = text
    setTextColor(C.TEXT)
    setTextSize(TypedValue.COMPLEX_UNIT_SP, 20f)
    setPadding(0, dp(6), 0, dp(6))
    typeface = android.graphics.Typeface.DEFAULT_BOLD
}

fun Context.subtitle(text: String): TextView = TextView(this).apply {
    this.text = text
    setTextColor(C.SUB)
    setTextSize(TypedValue.COMPLEX_UNIT_SP, 12.5f)
    setPadding(0, 0, 0, dp(8))
}

fun Context.body(text: String): TextView = TextView(this).apply {
    this.text = text
    setTextColor(C.TEXT)
    setTextSize(TypedValue.COMPLEX_UNIT_SP, 13.5f)
    setPadding(0, dp(2), 0, dp(2))
}

fun Context.card(): LinearLayout = LinearLayout(this).apply {
    orientation = LinearLayout.VERTICAL
    background = rounded(C.CARD, C.LINE, dp(14))
    setPadding(dp(14), dp(12), dp(14), dp(12))
}

fun Context.row(): LinearLayout = LinearLayout(this).apply {
    orientation = LinearLayout.HORIZONTAL
    gravity = Gravity.CENTER_VERTICAL
}

fun Context.button(text: String, accent: Boolean = false, onClick: (View) -> Unit): Button =
    Button(this).apply {
        this.text = text
        isAllCaps = false
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 13f)
        setTextColor(if (accent) 0xFF04121A.toInt() else C.TEXT)
        background = rounded(if (accent) C.ACCENT else 0xFF1D2B44.toInt(), C.LINE, dp(10))
        minHeight = 0
        minWidth = 0
        setPadding(dp(14), dp(9), dp(14), dp(9))
        stateListAnimator = null
        setOnClickListener { onClick(it) }
    }

fun Context.vgap(h: Int): View = View(this).apply {
    layoutParams = LinearLayout.LayoutParams(1, dp(h))
}

fun Context.hgap(w: Int): View = View(this).apply {
    layoutParams = LinearLayout.LayoutParams(dp(w), 1)
}