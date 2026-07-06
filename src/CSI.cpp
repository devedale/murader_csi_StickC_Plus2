#include "CSI.h"
#include "WiFiScan.h"

#ifdef HAS_SCREEN
  #include "Display.h"
  extern Display display_obj;
#endif

CsiModule::CsiModule() {
  streamState = CSI_STREAM_IDLE;
  packetCount = 0;
  lastPacketTime = 0;
  lastDisplayUpdate = 0;
  wifiOwned = false;
  operatingChannel = 1;
  peakRssi = -128;
}

void CsiModule::setup() {
  streamState = CSI_STREAM_IDLE;
  packetCount = 0;
}

void CsiModule::takeWiFi() {
  if (wifiOwned) return;

  if (wifi_scan_obj.wifi_initialized) {
    if (wifi_scan_obj.currentScanMode != WIFI_SCAN_OFF) {
      wifi_scan_obj.StopScan(wifi_scan_obj.currentScanMode);
    }
    esp_wifi_stop();
    esp_wifi_deinit();
    wifi_scan_obj.wifi_initialized = false;
    delay(100);
  }

  wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
  cfg.csi_enable = true;

  esp_err_t ret = esp_wifi_init(&cfg);
  if (ret != ESP_OK) {
    Serial.printf("[CSI] wifi_init failed: %d\n", ret);
    return;
  }

#ifdef HAS_IDF_3
  esp_event_loop_create_default();
#endif

  esp_wifi_set_mode(WIFI_MODE_STA);
  esp_wifi_start();
  esp_wifi_set_channel(operatingChannel, WIFI_SECOND_CHAN_NONE);
  esp_wifi_set_promiscuous(true);

  wifi_csi_config_t csi_cfg = {
    .lltf_en = true,
    .htltf_en = true,
    .stbc_htltf2_en = false,
    .ltf_merge_en = true,
    .channel_filter_en = false,
    .manu_scale = false,
    .shift = 0,
  };

  esp_wifi_set_csi_rx_cb(&csiDataCallback, this);
  esp_wifi_set_csi_config(&csi_cfg);
  esp_wifi_set_csi(true);

  wifiOwned = true;
  Serial.printf("[CSI] WiFi initialized on ch %u, CSI enabled\n", operatingChannel);
}

void CsiModule::releaseWiFi() {
  if (!wifiOwned) return;

  esp_wifi_set_csi(false);
  esp_wifi_set_csi_rx_cb(NULL, NULL);
  esp_wifi_set_promiscuous(false);
  esp_wifi_stop();
  esp_wifi_deinit();

  wifiOwned = false;
  wifi_scan_obj.wifi_initialized = false;

  Serial.println("[CSI] WiFi released");
}

void CsiModule::start(uint8_t channel) {
  if (streamState == CSI_STREAM_ACTIVE) return;

  operatingChannel = channel;
  packetCount = 0;
  peakRssi = -128;

  takeWiFi();
  streamState = CSI_STREAM_ACTIVE;

#ifdef HAS_SCREEN
  display_obj.clearScreen();
  display_obj.tft.setTextSize(1);
  display_obj.tft.setTextColor(TFT_GREEN, TFT_BLACK);
  display_obj.tft.drawCentreString("CSI Streaming", TFT_WIDTH / 2, TFT_HEIGHT / 4, 1);
  display_obj.tft.drawCentreString("ON", TFT_WIDTH / 2, TFT_HEIGHT / 4 + 12, 1);
  display_obj.tft.setTextColor(TFT_WHITE, TFT_BLACK);
#endif
}

void CsiModule::stop() {
  if (streamState == CSI_STREAM_IDLE) return;

  streamState = CSI_STREAM_IDLE;
  releaseWiFi();

  Serial.printf("[CSI] Capture stopped. Total packets: %u, Peak RSSI: %d\n", packetCount, peakRssi);

#ifdef HAS_SCREEN
  display_obj.clearScreen();
  display_obj.tft.setTextColor(TFT_RED, TFT_BLACK);
  display_obj.tft.drawCentreString("CSI Streaming", TFT_WIDTH / 2, TFT_HEIGHT / 4, 1);
  display_obj.tft.drawCentreString("OFF", TFT_WIDTH / 2, TFT_HEIGHT / 4 + 12, 1);
  display_obj.tft.setTextColor(TFT_WHITE, TFT_BLACK);
  delay(1000);
#endif
}

void CsiModule::csiDataCallback(void *ctx, wifi_csi_info_t *data) {
  if (ctx == NULL || data == NULL) return;
  CsiModule *self = static_cast<CsiModule *>(ctx);
  self->processCsiData(data);
}

void CsiModule::processCsiData(wifi_csi_info_t *data) {
  packetCount++;
  lastPacketTime = millis();

  if (data->rx_ctrl.rssi > peakRssi) {
    peakRssi = data->rx_ctrl.rssi;
  }

  sendCsiBinary(data);
}

void CsiModule::sendCsiBinary(wifi_csi_info_t *data) {
  uint16_t csiLen = data->len;
  uint32_t now = lastPacketTime;

  Serial.write(CSI_SYNC0);
  Serial.write(CSI_SYNC1);

  Serial.write((uint8_t)(now & 0xFF));
  Serial.write((uint8_t)((now >> 8) & 0xFF));
  Serial.write((uint8_t)((now >> 16) & 0xFF));
  Serial.write((uint8_t)((now >> 24) & 0xFF));

  Serial.write((uint8_t)(packetCount & 0xFF));
  Serial.write((uint8_t)((packetCount >> 8) & 0xFF));
  Serial.write((uint8_t)((packetCount >> 16) & 0xFF));
  Serial.write((uint8_t)((packetCount >> 24) & 0xFF));

  Serial.write((uint8_t)data->rx_ctrl.channel);
  Serial.write((uint8_t)data->rx_ctrl.rssi);
  Serial.write((uint8_t)data->rx_ctrl.rate);
  Serial.write((uint8_t)data->rx_ctrl.sig_mode);

  Serial.write((uint8_t)(csiLen & 0xFF));
  Serial.write((uint8_t)((csiLen >> 8) & 0xFF));

  Serial.write(data->buf, csiLen);
}

void CsiModule::main(uint32_t currentTime) {
  if (streamState != CSI_STREAM_ACTIVE) return;

  if (currentTime - lastDisplayUpdate > 300) {
    lastDisplayUpdate = currentTime;

#ifdef HAS_SCREEN
    display_obj.tft.setTextColor(TFT_WHITE, TFT_BLACK);
    display_obj.tft.setCursor(0, TFT_HEIGHT / 2 + 10);
    display_obj.tft.printf("Pkts: %u", packetCount);
    display_obj.tft.setCursor(0, TFT_HEIGHT / 2 + 22);
    display_obj.tft.printf("RSSI: %d dBm", peakRssi);
    display_obj.tft.setCursor(0, TFT_HEIGHT / 2 + 34);
    display_obj.tft.printf("Ch: %u", operatingChannel);
#endif
  }
}
