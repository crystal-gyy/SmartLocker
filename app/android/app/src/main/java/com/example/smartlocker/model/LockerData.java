package com.example.smartlocker.model;

/**
 * Data model for the smart locker current status.
 * Matches the OneNET 物模型 definition.
 */
public class LockerData {
    private float temperature;
    private float humidity;
    private int itemStatus;     // 0=empty, 1=has item
    private int ledStatus;      // 0=locked, 1=unlocked
    private long timestamp;

    public LockerData() {
        this.temperature = 0;
        this.humidity = 0;
        this.itemStatus = 0;
        this.ledStatus = 0;
        this.timestamp = System.currentTimeMillis();
    }

    public LockerData(float temperature, float humidity, int itemStatus, int ledStatus) {
        this.temperature = temperature;
        this.humidity = humidity;
        this.itemStatus = itemStatus;
        this.ledStatus = ledStatus;
        this.timestamp = System.currentTimeMillis();
    }

    // Getters and setters
    public float getTemperature() { return temperature; }
    public void setTemperature(float temperature) { this.temperature = temperature; }

    public float getHumidity() { return humidity; }
    public void setHumidity(float humidity) { this.humidity = humidity; }

    public int getItemStatus() { return itemStatus; }
    public void setItemStatus(int itemStatus) { this.itemStatus = itemStatus; }
    public boolean hasItem() { return itemStatus == 1; }

    public int getLedStatus() { return ledStatus; }
    public void setLedStatus(int ledStatus) { this.ledStatus = ledStatus; }
    public boolean isUnlocked() { return ledStatus == 1; }

    public long getTimestamp() { return timestamp; }
    public void setTimestamp(long timestamp) { this.timestamp = timestamp; }

    @Override
    public String toString() {
        return "LockerData{" +
                "temp=" + temperature +
                ", hum=" + humidity +
                ", item=" + itemStatus +
                ", led=" + ledStatus +
                '}';
    }
}
