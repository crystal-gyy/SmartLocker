package com.example.smartlocker.ui;

import android.graphics.Color;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.util.Log;
import android.view.View;
import android.widget.Button;
import android.widget.TextView;
import android.widget.Toast;

import androidx.annotation.NonNull;
import androidx.appcompat.app.AppCompatActivity;
import androidx.swiperefreshlayout.widget.SwipeRefreshLayout;

import com.example.smartlocker.R;
import com.example.smartlocker.api.OneNETApi;
import com.example.smartlocker.api.OneNETApiImpl;
import com.example.smartlocker.model.HistoryPoint;
import com.example.smartlocker.model.LockerData;
import com.github.mikephil.charting.charts.LineChart;
import com.github.mikephil.charting.components.XAxis;
import com.github.mikephil.charting.data.Entry;
import com.github.mikephil.charting.data.LineData;
import com.github.mikephil.charting.data.LineDataSet;
import com.github.mikephil.charting.formatter.ValueFormatter;

import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Date;
import java.util.List;
import java.util.Locale;

/**
 * Main activity for Smart Locker Monitoring App.
 * Displays real-time temperature, humidity, item status,
 * remote lock control buttons, and history chart.
 */
public class MainActivity extends AppCompatActivity {
    private static final String TAG = "MainActivity";
    private static final long AUTO_REFRESH_INTERVAL = 5000; // 5 seconds

    private OneNETApi api;
    private final Handler mainHandler = new Handler(Looper.getMainLooper());

    /* View elements */
    private TextView tvTemperature, tvHumidity, tvItemStatus, tvLedStatus, tvConnectionStatus;
    private Button btnUnlock, btnLock, btnChartTemp, btnChartHumid;
    private LineChart lineChart;
    private SwipeRefreshLayout swipeRefresh;

    /* State */
    private LockerData currentData = new LockerData();
    private boolean isShowingTempChart = true;
    private final Runnable autoRefreshRunnable = new Runnable() {
        @Override
        public void run() {
            refreshData();
            mainHandler.postDelayed(this, AUTO_REFRESH_INTERVAL);
        }
    };

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main);

        api = new OneNETApiImpl();
        initViews();
        setupListeners();
        setupChart();
    }

    @Override
    protected void onResume() {
        super.onResume();
        refreshData();
        mainHandler.postDelayed(autoRefreshRunnable, AUTO_REFRESH_INTERVAL);
    }

    @Override
    protected void onPause() {
        super.onPause();
        mainHandler.removeCallbacks(autoRefreshRunnable);
    }

    private void initViews() {
        tvTemperature = findViewById(R.id.tv_temperature);
        tvHumidity = findViewById(R.id.tv_humidity);
        tvItemStatus = findViewById(R.id.tv_item_status);
        tvLedStatus = findViewById(R.id.tv_led_status);
        tvConnectionStatus = findViewById(R.id.tv_connection_status);
        btnUnlock = findViewById(R.id.btn_unlock);
        btnLock = findViewById(R.id.btn_lock);
        btnChartTemp = findViewById(R.id.btn_chart_temp);
        btnChartHumid = findViewById(R.id.btn_chart_humid);
        lineChart = findViewById(R.id.line_chart);
        swipeRefresh = findViewById(R.id.swipe_refresh);

        swipeRefresh.setColorSchemeColors(
                getColor(R.color.primary),
                getColor(R.color.secondary)
        );
    }

    private void setupListeners() {
        swipeRefresh.setOnRefreshListener(this::refreshData);

        btnUnlock.setOnClickListener(v -> sendUnlockCommand(true));
        btnLock.setOnClickListener(v -> sendUnlockCommand(false));

        btnChartTemp.setOnClickListener(v -> {
            isShowingTempChart = true;
            updateChartButtonStates();
            loadHistoryData("temp_value");
        });

        btnChartHumid.setOnClickListener(v -> {
            isShowingTempChart = false;
            updateChartButtonStates();
            loadHistoryData("humidity_value");
        });
    }

    private void updateChartButtonStates() {
        btnChartTemp.setAlpha(isShowingTempChart ? 1.0f : 0.5f);
        btnChartHumid.setAlpha(isShowingTempChart ? 0.5f : 1.0f);
    }

    /**
     * Refresh all data from OneNET
     */
    private void refreshData() {
        runOnUiThread(() -> swipeRefresh.setRefreshing(true));
        updateConnectionStatus(false);

        api.getLatestData(new OneNETApi.DataCallback<LockerData>() {
            @Override
            public void onSuccess(LockerData data) {
                currentData = data;
                runOnUiThread(() -> {
                    updateDataDisplay(data);
                    updateConnectionStatus(true);
                    swipeRefresh.setRefreshing(false);
                });
                Log.d(TAG, "Data refreshed: " + data);
            }

            @Override
            public void onError(String error) {
                Log.e(TAG, "Refresh failed: " + error);
                runOnUiThread(() -> {
                    swipeRefresh.setRefreshing(false);
                    Toast.makeText(MainActivity.this,
                            "Refresh failed: " + error, Toast.LENGTH_SHORT).show();
                });
            }
        });
    }

    /**
     * Update all UI elements with latest data
     */
    private void updateDataDisplay(LockerData data) {
        /* Temperature */
        tvTemperature.setText(String.format(Locale.CHINA, "%.1f", data.getTemperature()));

        /* Humidity */
        tvHumidity.setText(String.format(Locale.CHINA, "%.0f", data.getHumidity()));

        /* Item status */
        if (data.hasItem()) {
            tvItemStatus.setText(R.string.has_item);
            tvItemStatus.setBackgroundResource(R.drawable.badge_green);
        } else {
            tvItemStatus.setText(R.string.empty);
            tvItemStatus.setBackgroundResource(R.drawable.badge_gray);
        }

        /* LED / Lock status */
        if (data.isUnlocked()) {
            tvLedStatus.setText(R.string.lock_open);
            tvLedStatus.setTextColor(getColor(R.color.lock_open_color));
        } else {
            tvLedStatus.setText(R.string.lock_closed);
            tvLedStatus.setTextColor(getColor(R.color.lock_closed_color));
        }
    }

    /**
     * Update connection status indicator
     */
    private void updateConnectionStatus(boolean connected) {
        if (connected) {
            tvConnectionStatus.setText(R.string.connected);
            tvConnectionStatus.setBackgroundResource(R.drawable.badge_green);
        } else {
            tvConnectionStatus.setText(R.string.disconnected);
            tvConnectionStatus.setBackgroundResource(R.drawable.badge_red);
        }
    }

    /**
     * Send unlock/lock command via OneNET
     */
    private void sendUnlockCommand(boolean unlock) {
        btnUnlock.setEnabled(false);
        btnLock.setEnabled(false);

        api.sendUnlockCommand(unlock, new OneNETApi.DataCallback<Boolean>() {
            @Override
            public void onSuccess(Boolean result) {
                runOnUiThread(() -> {
                    btnUnlock.setEnabled(true);
                    btnLock.setEnabled(true);
                    if (unlock) {
                        Toast.makeText(MainActivity.this,
                                "Unlock command sent", Toast.LENGTH_SHORT).show();
                    } else {
                        Toast.makeText(MainActivity.this,
                                "Lock command sent", Toast.LENGTH_SHORT).show();
                    }
                    /* Refresh after a short delay to get updated LED status */
                    mainHandler.postDelayed(() -> refreshData(), 1500);
                });
            }

            @Override
            public void onError(String error) {
                runOnUiThread(() -> {
                    btnUnlock.setEnabled(true);
                    btnLock.setEnabled(true);
                    Toast.makeText(MainActivity.this,
                            "Command failed: " + error, Toast.LENGTH_SHORT).show();
                });
            }
        });
    }

    /**
     * Load and display history data on chart
     */
    private void loadHistoryData(String propertyId) {
        api.getHistory(propertyId, 6, new OneNETApi.DataCallback<List<HistoryPoint>>() {
            @Override
            public void onSuccess(List<HistoryPoint> points) {
                runOnUiThread(() -> updateChart(points));
            }

            @Override
            public void onError(String error) {
                Log.e(TAG, "History load failed: " + error);
            }
        });
    }

    /**
     * Setup LineChart appearance
     */
    private void setupChart() {
        lineChart.getDescription().setEnabled(false);
        lineChart.setTouchEnabled(true);
        lineChart.setDragEnabled(true);
        lineChart.setScaleEnabled(true);
        lineChart.setPinchZoom(true);
        lineChart.setDrawGridBackground(false);

        XAxis xAxis = lineChart.getXAxis();
        xAxis.setPosition(XAxis.XAxisPosition.BOTTOM);
        xAxis.setDrawGridLines(false);
        xAxis.setValueFormatter(new ValueFormatter() {
            private final SimpleDateFormat sdf = new SimpleDateFormat("HH:mm", Locale.CHINA);

            @Override
            public String getFormattedValue(float value) {
                return sdf.format(new Date((long) value));
            }
        });

        lineChart.getAxisLeft().setDrawGridLines(true);
        lineChart.getAxisRight().setEnabled(false);

        updateChartButtonStates();
        loadHistoryData("temp_value");
    }

    /**
     * Update chart data entries
     */
    private void updateChart(List<HistoryPoint> points) {
        List<Entry> entries = new ArrayList<>();
        int color;

        if (isShowingTempChart) {
            color = getColor(R.color.temp_color);
        } else {
            color = getColor(R.color.humid_color);
        }

        for (HistoryPoint point : points) {
            entries.add(new Entry(point.getTimestamp(), point.getValue()));
        }

        if (entries.isEmpty()) {
            lineChart.setData(null);
            lineChart.invalidate();
            return;
        }

        LineDataSet dataSet = new LineDataSet(entries, isShowingTempChart ? "Temperature" : "Humidity");
        dataSet.setColor(color);
        dataSet.setCircleColor(color);
        dataSet.setCircleRadius(3f);
        dataSet.setLineWidth(2f);
        dataSet.setValueTextSize(10f);
        dataSet.setMode(LineDataSet.Mode.CUBIC_BEZIER);
        dataSet.setDrawFilled(true);
        dataSet.setFillColor(color);
        dataSet.setFillAlpha(30);

        LineData lineData = new LineData(dataSet);
        lineChart.setData(lineData);
        lineChart.notifyDataSetChanged();
        lineChart.invalidate();
    }
}
