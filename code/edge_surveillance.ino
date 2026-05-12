#include "esp_camera.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include "board_config.h"
#include "secrets.h"

// Azure Blob Storage
String baseUrl =
"https://surveillancedata007.blob.core.windows.net/capturesedge";

// Upload cooldown and motion threshold
unsigned long lastUpload = 0;

int cooldown = 5000;

long threshold = 10000;

void setup() {

  Serial.begin(115200);

  // Connect WiFi
  WiFi.begin(ssid, password);

  Serial.print("Connecting WiFi");

  while (WiFi.status() != WL_CONNECTED) {

    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi Connected");

  // Camera configuration
  camera_config_t config;

  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;

  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;

  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;

  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;

  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;

  config.xclk_freq_hz = 20000000;

  config.pixel_format = PIXFORMAT_JPEG;

  // High-quality image settings
  if(psramFound()) {

    config.frame_size = FRAMESIZE_SVGA;
    config.jpeg_quality = 8;
    config.fb_count = 2;

  } else {

    config.frame_size = FRAMESIZE_VGA;
    config.jpeg_quality = 10;
    config.fb_count = 1;
  }

  // Initialize camera
  if (esp_camera_init(&config) != ESP_OK) {

    Serial.println("Camera Init Failed");
    return;
  }

  Serial.println("System Ready");
}

void loop() {

  camera_fb_t * fb = esp_camera_fb_get();

  if(!fb) return;

  static long lastIntensity = 0;

  long currentIntensity = 0;

  // Lightweight motion detection
  for(size_t i = 0; i < fb->len; i += 20) {

    currentIntensity += fb->buf[i];
  }

  // Compare current frame with previous frame
  if(lastIntensity != 0 &&
     abs(currentIntensity - lastIntensity) > threshold) {

    // Cooldown to avoid duplicate uploads
    if(millis() - lastUpload > cooldown) {

      Serial.println("Motion Detected");

      // Unique image filename
      String fileName =
      "EDGE_" + String(millis()) + ".jpg";

      // Full Azure upload URL
      String serverUrl =
      baseUrl + "/" + fileName + sasToken;

      HTTPClient http;

      http.begin(serverUrl);

      http.addHeader(
      "Content-Type",
      "image/jpeg");

      http.addHeader(
      "x-ms-blob-type",
      "BlockBlob");

      // Upload image
      int response =
      http.PUT(fb->buf, fb->len);

      Serial.print("Upload Status: ");

      Serial.println(response);

      http.end();

      lastUpload = millis();
    }
  }

  // Update previous frame signature
  lastIntensity = currentIntensity;

  esp_camera_fb_return(fb);

  delay(1000);
}