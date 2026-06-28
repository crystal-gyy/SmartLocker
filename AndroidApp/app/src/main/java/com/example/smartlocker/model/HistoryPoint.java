package com.example.smartlocker.model;

/**
 * A single data point from the history (for chart display).
 */
public class HistoryPoint {
    private long timestamp;
    private float value;

    public HistoryPoint(long timestamp, float value) {
        this.timestamp = timestamp;
        this.value = value;
    }

    public long getTimestamp() { return timestamp; }
    public float getValue() { return value; }
}
