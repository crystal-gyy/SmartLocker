package com.example.smartlocker.api;

import com.example.smartlocker.model.HistoryPoint;
import com.example.smartlocker.model.LockerData;

import java.util.List;

/**
 * API service interface for OneNET cloud platform.
 * Implementation uses OkHttp + Gson for REST API calls.
 */
public interface OneNETApi {
    /**
     * Get the latest device data (temperature, humidity, item status, LED status)
     */
    void getLatestData(DataCallback<LockerData> callback);

    /**
     * Send unlock command to device
     * @param unlock true = unlock (LED on), false = lock (LED off)
     */
    void sendUnlockCommand(boolean unlock, DataCallback<Boolean> callback);

    /**
     * Get historical data for chart display
     * @param propertyId data property identifier (e.g., "temp_value", "humidity_value")
     * @param hours number of hours of history to retrieve
     */
    void getHistory(String propertyId, int hours, DataCallback<List<HistoryPoint>> callback);

    interface DataCallback<T> {
        void onSuccess(T data);
        void onError(String errorMessage);
    }
}
