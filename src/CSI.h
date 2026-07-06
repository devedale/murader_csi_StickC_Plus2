#pragma once

#ifndef CSI_H
#define CSI_H

#include "configs.h"
#include <Arduino.h>
#include "esp_wifi.h"
#include "esp_wifi_types.h"
#include "esp_timer.h"

#define CSI_STREAM_IDLE   0
#define CSI_STREAM_ACTIVE 1

#define CSI_SYNC0 0xAB
#define CSI_SYNC1 0xCD

class CsiModule {
  private:
    uint8_t  streamState;
    uint32_t packetCount;
    uint32_t lastPacketTime;
    uint32_t lastDisplayUpdate;
    bool     wifiOwned;
    uint8_t  operatingChannel;
    int8_t   peakRssi;

    void takeWiFi();
    void releaseWiFi();
    static void csiDataCallback(void *ctx, wifi_csi_info_t *data);
    void processCsiData(wifi_csi_info_t *data);
    void sendCsiBinary(wifi_csi_info_t *data);

  public:
    CsiModule();
    void setup();
    void start(uint8_t channel = 1);
    void stop();
    void main(uint32_t currentTime);
    bool isActive() { return streamState == CSI_STREAM_ACTIVE; }
    uint32_t getPacketCount() { return packetCount; }
    void setChannel(uint8_t ch) { operatingChannel = ch; }
};

#endif
