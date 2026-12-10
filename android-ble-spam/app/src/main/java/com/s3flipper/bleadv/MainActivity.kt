package com.s3flipper.bleadv

import android.Manifest
import android.app.Activity
import android.bluetooth.BluetoothAdapter
import android.bluetooth.BluetoothManager
import android.bluetooth.le.AdvertiseCallback
import android.bluetooth.le.AdvertiseData
import android.bluetooth.le.AdvertiseSettings
import android.bluetooth.le.BluetoothLeAdvertiser
import android.content.Context
import android.content.pm.PackageManager
import android.graphics.Color
import android.graphics.Typeface
import android.os.Build
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.os.ParcelUuid
import android.view.Gravity
import android.view.ViewGroup
import android.view.WindowManager
import android.widget.Button
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import android.widget.Toast
import java.util.Random

/**
 * 纯手机端 BLE 弹窗广播器：不依赖 ESP32 / 任何外设。
 * 只用系统 BluetoothLeAdvertiser，零第三方依赖。
 */
class MainActivity : Activity() {

    private enum class Mode(val label: String, val connectable: Boolean) {
        OFF("停止", false),
        APPLE_CONN("⚡ 耳机(可连接)", true),
        APPLE("🎧 耳机(纯广播)", false),
        ACTION("📺 电视/动作", false),
        WIN("🪟 Windows", true),
        GOOGLE("🤖 Fast Pair", true),
        SAMSUNG("📱 Samsung", true)
    }

    private var advertiser: BluetoothLeAdvertiser? = null
    private var adapter: BluetoothAdapter? = null
    private val handler = Handler(Looper.getMainLooper())
    private val rnd = Random()

    private lateinit var status: TextView
    private lateinit var log: TextView
    private val buttons = HashMap<Mode, Button>()

    private var mode = Mode.OFF
    private var sent = 0
    private var lastErr = ""
    private var startedAt = 0L
    private var advertising = false

    private val callback = object : AdvertiseCallback() {
        override fun onStartSuccess(settingsInEffect: AdvertiseSettings) {
            advertising = true
            sent++
            refreshStatus()
        }

        override fun onStartFailure(errorCode: Int) {
            advertising = false
            lastErr = errName(errorCode)
            refreshStatus()
        }
    }

    // ---------------------------------------------------------------- 生命周期
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        buildUi()

        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S) {
            val need = ArrayList<String>()
            if (checkSelfPermission(Manifest.permission.BLUETOOTH_ADVERTISE) != PackageManager.PERMISSION_GRANTED) {
                need.add(Manifest.permission.BLUETOOTH_ADVERTISE)
            }
            if (checkSelfPermission(Manifest.permission.BLUETOOTH_CONNECT) != PackageManager.PERMISSION_GRANTED) {
                need.add(Manifest.permission.BLUETOOTH_CONNECT)
            }
            if (need.isNotEmpty()) requestPermissions(need.toTypedArray(), 1) else setupBluetooth()
        } else {
            setupBluetooth()
        }
    }

    override fun onRequestPermissionsResult(requestCode: Int, permissions: Array<out String>, grantResults: IntArray) {
        super.onRequestPermissionsResult(requestCode, permissions, grantResults)
        if (grantResults.isNotEmpty() && grantResults[0] == PackageManager.PERMISSION_GRANTED) {
            setupBluetooth()
        } else {
            status.text = "缺少 BLUETOOTH_ADVERTISE 权限，无法广播"
        }
    }

    override fun onPause() {
        super.onPause()
        stopAll()
    }

    override fun onDestroy() {
        super.onDestroy()
        handler.removeCallbacksAndMessages(null)
    }

    // ---------------------------------------------------------------- 蓝牙
    private fun setupBluetooth() {
        val mgr = getSystemService(Context.BLUETOOTH_SERVICE) as BluetoothManager
        adapter = mgr.adapter
        if (adapter == null) {
            status.text = "这台设备没有蓝牙"
            return
        }
        val enabled = try {
            adapter!!.isEnabled
        } catch (e: SecurityException) {
            status.text = "缺少蓝牙权限（BLUETOOTH_CONNECT）"
            return
        }
        if (!enabled) {
            status.text = "请先在系统设置里打开蓝牙"
            return
        }
        advertiser = adapter!!.bluetoothLeAdvertiser
        if (advertiser == null) {
            status.text = "此机不支持 BLE 外设广播（部分机型阉割了）"
            return
        }
        status.text = "就绪：选一种模式开始"
    }

    private fun settingsFor(m: Mode): AdvertiseSettings =
        AdvertiseSettings.Builder()
            .setAdvertiseMode(AdvertiseSettings.ADVERTISE_MODE_LOW_LATENCY)
            .setTxPowerLevel(AdvertiseSettings.ADVERTISE_TX_POWER_HIGH)
            .setConnectable(m.connectable)
            .setTimeout(0)
            .build()

    private fun dataFor(m: Mode): AdvertiseData {
        val b = AdvertiseData.Builder()
            .setIncludeDeviceName(false)
            .setIncludeTxPowerLevel(false)

        when (m) {
            Mode.APPLE, Mode.APPLE_CONN -> {
                val p = Payloads.applePP(rnd)
                b.addManufacturerData(p.manufacturerId, p.manufacturerData!!)
            }
            Mode.ACTION -> {
                val p = Payloads.appleNA(rnd)
                b.addManufacturerData(p.manufacturerId, p.manufacturerData!!)
            }
            Mode.WIN -> {
                val p = Payloads.windowsPayload(rnd)
                b.addManufacturerData(p.manufacturerId, p.manufacturerData!!)
            }
            Mode.GOOGLE -> {
                val p = Payloads.fastPair(rnd)
                val uuid = ParcelUuid.fromString(p.serviceUuid!!)
                b.addServiceUuid(uuid)
                b.addServiceData(uuid, p.serviceData!!)
            }
            Mode.SAMSUNG -> {
                val p = if (rnd.nextBoolean()) Payloads.samsungWatch(rnd) else Payloads.samsungBuds(rnd)
                b.addManufacturerData(p.manufacturerId, p.manufacturerData!!)
            }
            Mode.OFF -> { }
        }
        return b.build()
    }

    // ---------------------------------------------------------------- 广播循环
    private val ticker = object : Runnable {
        override fun run() {
            if (mode == Mode.OFF) return
            restart()
            handler.postDelayed(this, 160)
        }
    }

    private fun restart() {
        val adv = advertiser ?: return
        val m = mode
        if (advertising) {
            try {
                adv.stopAdvertising(callback)
            } catch (_: Exception) {
            }
            advertising = false
        }
        // Android 的 stop 是异步的，给 30ms 让控制器收尾，再换新包
        handler.postDelayed({
            if (mode != m) return@postDelayed
            val data = try {
                dataFor(m)
            } catch (e: Exception) {
                lastErr = "构造失败: ${e.message}"
                refreshStatus()
                return@postDelayed
            }
            try {
                adv.startAdvertising(settingsFor(m), data, callback)
            } catch (e: Exception) {
                lastErr = "启动失败: ${e.message}"
                refreshStatus()
            }
        }, 30)
    }

    private fun start(m: Mode) {
        if (advertiser == null) {
            Toast.makeText(this, "蓝牙未就绪", Toast.LENGTH_SHORT).show()
            return
        }
        handler.removeCallbacks(ticker)
        mode = m
        sent = 0
        lastErr = ""
        startedAt = System.currentTimeMillis()
        highlight()
        handler.post(ticker)
    }

    private fun stopAll() {
        handler.removeCallbacks(ticker)
        mode = Mode.OFF
        advertising = false
        try {
            advertiser?.stopAdvertising(callback)
        } catch (_: Exception) {
        }
        highlight()
        refreshStatus()
    }

    // ---------------------------------------------------------------- UI
    private fun buildUi() {
        val root = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(36, 60, 36, 36)
            setBackgroundColor(Color.parseColor("#0B0F14"))
        }

        root.addView(TextView(this).apply {
            text = "BLE Popup"
            setTextColor(Color.parseColor("#35E0A1"))
            textSize = 24f
            setTypeface(Typeface.DEFAULT_BOLD)
        })

        root.addView(TextView(this).apply {
            text = "手机自身 BLE 广播 · 不需要开发板"
            setTextColor(Color.parseColor("#7D93A6"))
            textSize = 12f
            setPadding(0, 8, 0, 28)
        })

        fun addButton(m: Mode) {
            val btn = Button(this).apply {
                text = m.label
                textSize = 15f
                setOnClickListener { if (mode == m) stopAll() else start(m) }
            }
            buttons[m] = btn
            val lp = LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT
            )
            lp.bottomMargin = 18
            root.addView(btn, lp)
        }

        addButton(Mode.APPLE_CONN)
        addButton(Mode.APPLE)
        addButton(Mode.ACTION)
        addButton(Mode.WIN)
        addButton(Mode.GOOGLE)
        addButton(Mode.SAMSUNG)

        status = TextView(this).apply {
            text = "初始化…"
            setTextColor(Color.parseColor("#D9E4EF"))
            textSize = 14f
            setPadding(0, 16, 0, 8)
        }
        root.addView(status)

        log = TextView(this).apply {
            text = ""
            setTextColor(Color.parseColor("#7D93A6"))
            textSize = 11f
            setPadding(0, 0, 0, 0)
        }
        root.addView(log)

        val scroll = ScrollView(this)
        scroll.addView(root, ViewGroup.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT))
        setContentView(scroll)
    }

    private fun highlight() {
        for ((m, b) in buttons) {
            val on = (m == mode)
            b.setBackgroundColor(if (on) Color.parseColor("#35E0A1") else Color.parseColor("#152130"))
            b.setTextColor(if (on) Color.parseColor("#04120C") else Color.parseColor("#CFE0EF"))
        }
    }

    private fun refreshStatus() {
        val secs = if (startedAt == 0L) 0.0 else (System.currentTimeMillis() - startedAt) / 1000.0
        val rate = if (secs > 0.5) sent / secs else 0.0
        val state = when {
            mode == Mode.OFF -> "已停止"
            advertiser == null -> "蓝牙未就绪"
            else -> if (advertising) "广播中" else "重启中…"
        }
        status.text = String.format("%s · 已发 %d 包 · %.1f 包/秒", state, sent, rate)
        log.text = if (lastErr.isEmpty()) "" else "最近错误: $lastErr"
    }

    private fun errName(code: Int): String = when (code) {
        AdvertiseCallback.ADVERTISE_FAILED_DATA_TOO_LARGE -> "广播数据超过 31 字节"
        AdvertiseCallback.ADVERTISE_FAILED_TOO_MANY_ADVERTISERS -> "广播槽位被占用"
        AdvertiseCallback.ADVERTISE_FAILED_ALREADY_STARTED -> "已经在广播"
        AdvertiseCallback.ADVERTISE_FAILED_INTERNAL_ERROR -> "控制器内部错误"
        AdvertiseCallback.ADVERTISE_FAILED_FEATURE_UNSUPPORTED -> "本机不支持该广播"
        else -> "未知错误 $code"
    }
}
