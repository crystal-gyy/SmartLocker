package com.example.smartlocker.api;

import android.util.Log;

import com.example.smartlocker.model.HistoryPoint;
import com.example.smartlocker.model.LockerData;
import com.google.gson.Gson;
import com.google.gson.JsonArray;
import com.google.gson.JsonElement;
import com.google.gson.JsonObject;

import java.io.IOException;
import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Date;
import java.util.List;
import java.util.Locale;
import java.util.concurrent.TimeUnit;

import okhttp3.MediaType;
import okhttp3.OkHttpClient;
import okhttp3.Request;
import okhttp3.RequestBody;
import okhttp3.Response;

/**
 * OneNET REST API implementation using OkHttp.
 *
 * IMPORTANT: Before using this, you must configure your OneNET credentials:
 * - PRODUCT_ID: Your OneNET product ID
 * - DEVICE_NAME: Your device name
 * - API_KEY: Your OneNET API key (from the platform console)
 *
 * API Reference: https://open.iot.10086.cn/doc/v5/develop/manual/
 */
public class OneNETApiImpl implements OneNETApi {
    private static final String TAG = "OneNETApi";

    /* ========================================
     * TODO: Configure these with your OneNET credentials
     * ======================================== */
private static final String PRODUCT_ID = "1CdH5mH3hN";
private static final String DEVICE_NAME = "locker001";
private static final String API_KEY = "8Uv/24+RxwHr6/fPUw19q+0PiQe370dHzRnB81uJZ7U=";

    /* OneNET API base URLs */
    private static final String BASE_URL = "https://iot-api.heclouds.com";
    private static final String PROPERTY_GET_URL = BASE_URL +
            "/thingmodel/device-property/" + PRODUCT_ID + "/" + DEVICE_NAME;
    private static final String PROPERTY_SET_URL = BASE_URL +
            "/thingmodel/device-property/" + PRODUCT_ID + "/" + DEVICE_NAME;
    private static final String HISTORY_URL = BASE_URL +
            "/thingmodel/device-property/" + PRODUCT_ID + "/" + DEVICE_NAME + "/history";

    private static final MediaType JSON = MediaType.get("application/json; charset=utf-8");

    private final OkHttpClient client;
    private final Gson gson;

    public OneNETApiImpl() {
        this.client = new OkHttpClient.Builder()
                .connectTimeout(10, TimeUnit.SECONDS)
                .readTimeout(10, TimeUnit.SECONDS)
                .writeTimeout(10, TimeUnit.SECONDS)
                .build();
        this.gson = new Gson();
    }

    @Override
    public void getLatestData(DataCallback<LockerData> callback) {
        Request request = new Request.Builder()
                .url(PROPERTY_GET_URL)
                .addHeader("Authorization", API_KEY)
                .get()
                .build();

        executeRequest(request, new HttpCallback() {
            @Override
            public void onSuccess(String responseBody) {
                try {
                    LockerData data = parseLatestData(responseBody);
                    callback.onSuccess(data);
                } catch (Exception e) {
                    Log.e(TAG, "Parse error: " + e.getMessage());
                    callback.onError("Data parse failed: " + e.getMessage());
                }
            }

            @Override
            public void onError(String error) {
                callback.onError(error);
            }
        });
    }

    @Override
    public void sendUnlockCommand(boolean unlock, DataCallback<Boolean> callback) {
        /* Build JSON payload: {"led_control": {"value": 1 or 0}} */
        JsonObject params = new JsonObject();
        JsonObject ledValue = new JsonObject();
        ledValue.addProperty("value", unlock ? 1 : 0);
        params.add("led_control", ledValue);

        JsonObject root = new JsonObject();
        root.add("params", params);

        String json = gson.toJson(root);
        Log.d(TAG, "Sending unlock cmd: " + json);

        RequestBody body = RequestBody.create(json, JSON);
        Request request = new Request.Builder()
                .url(PROPERTY_SET_URL)
                .addHeader("Authorization", API_KEY)
                .put(body)
                .build();

        executeRequest(request, new HttpCallback() {
            @Override
            public void onSuccess(String responseBody) {
                Log.d(TAG, "Unlock response: " + responseBody);
                callback.onSuccess(true);
            }

            @Override
            public void onError(String error) {
                callback.onError(error);
            }
        });
    }

    @Override
    public void getHistory(String propertyId, int hours, DataCallback<List<HistoryPoint>> callback) {
        /* Calculate time range */
        long endTime = System.currentTimeMillis();
        long startTime = endTime - (long) hours * 3600 * 1000;

        SimpleDateFormat sdf = new SimpleDateFormat("yyyy-MM-dd'T'HH:mm:ss'Z'", Locale.US);
        String startStr = sdf.format(new Date(startTime));
        String endStr = sdf.format(new Date(endTime));

        String url = HISTORY_URL + "?property_id=" + propertyId
                + "&start_time=" + startStr + "&end_time=" + endStr;

        Request request = new Request.Builder()
                .url(url)
                .addHeader("Authorization", API_KEY)
                .get()
                .build();

        executeRequest(request, new HttpCallback() {
            @Override
            public void onSuccess(String responseBody) {
                try {
                    List<HistoryPoint> points = parseHistoryData(responseBody);
                    callback.onSuccess(points);
                } catch (Exception e) {
                    Log.e(TAG, "History parse error: " + e.getMessage());
                    callback.onError("History parse failed: " + e.getMessage());
                }
            }

            @Override
            public void onError(String error) {
                callback.onError(error);
            }
        });
    }

    /* ---- Private helpers ---- */

    private void executeRequest(Request request, HttpCallback callback) {
        new Thread(() -> {
            try {
                Response response = client.newCall(request).execute();
                String body = response.body() != null ? response.body().string() : "";
                if (response.isSuccessful()) {
                    callback.onSuccess(body);
                } else {
                    Log.e(TAG, "HTTP " + response.code() + ": " + body);
                    callback.onError("HTTP " + response.code() + ": " + body);
                }
            } catch (IOException e) {
                Log.e(TAG, "Network error: " + e.getMessage());
                callback.onError("Network error: " + e.getMessage());
            }
        }).start();
    }

    /**
     * Parse latest device data from OneNET response.
     * Expected response format:
     * {
     *   "code": 0,
     *   "msg": "ok",
     *   "data": {
     *     "temp_value": { "value": 25.5, "time": 1234567890 },
     *     "humidity_value": { "value": 60, "time": 1234567890 },
     *     "item_status": { "value": 1, "time": 1234567890 },
     *     "led_status": { "value": 0, "time": 1234567890 }
     *   }
     * }
     */
    private LockerData parseLatestData(String json) {
        LockerData data = new LockerData();

        try {
            JsonObject root = gson.fromJson(json, JsonObject.class);
            if (root == null) return data;

            if (root.has("data")) {
                JsonObject dataObj = root.getAsJsonObject("data");

                if (dataObj.has("temp_value")) {
                    float temp = dataObj.getAsJsonObject("temp_value")
                            .get("value").getAsFloat();
                    data.setTemperature(temp);
                }
                if (dataObj.has("humidity_value")) {
                    float hum = dataObj.getAsJsonObject("humidity_value")
                            .get("value").getAsFloat();
                    data.setHumidity(hum);
                }
                if (dataObj.has("item_status")) {
                    int item = dataObj.getAsJsonObject("item_status")
                            .get("value").getAsInt();
                    data.setItemStatus(item);
                }
                if (dataObj.has("led_status")) {
                    int led = dataObj.getAsJsonObject("led_status")
                            .get("value").getAsInt();
                    data.setLedStatus(led);
                }
            }
        } catch (Exception e) {
            Log.e(TAG, "Error parsing latest data: " + e.getMessage());
        }

        return data;
    }

    /**
     * Parse history data from OneNET response.
     */
    private List<HistoryPoint> parseHistoryData(String json) {
        List<HistoryPoint> points = new ArrayList<>();

        try {
            JsonObject root = gson.fromJson(json, JsonObject.class);
            if (root == null || !root.has("data")) return points;

            JsonObject dataObj = root.getAsJsonObject("data");
            if (dataObj.has("points")) {
                JsonArray pointArray = dataObj.getAsJsonArray("points");
                for (JsonElement element : pointArray) {
                    JsonObject point = element.getAsJsonObject();
                    long timestamp = point.get("time").getAsLong() * 1000;  // to ms
                    float value = point.get("value").getAsFloat();
                    points.add(new HistoryPoint(timestamp, value));
                }
            }
        } catch (Exception e) {
            Log.e(TAG, "Error parsing history data: " + e.getMessage());
        }

        return points;
    }

    private interface HttpCallback {
        void onSuccess(String responseBody);
        void onError(String error);
    }
}
