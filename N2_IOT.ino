#include "src/config.h"
#include "src/storage.h"
#include "src/relay.h"
#include "src/button.h"
#include "src/wifi_manager.h"
#include "src/web_dashboard.h"
#include "src/cloudflare_manager.h"
#include "src/timer_schedule.h"

void setup() {
  Serial.begin(115200);
  storage.begin();
  relay.begin();                 // Restore output sebelum jaringan dimulai
  button.begin();
  wifiManager.begin();
  webDashboard.begin();
  cloudflareManager.begin();
  timerSchedule.begin();
}

void loop() {
  button.update();
  wifiManager.update();
  webDashboard.update();
  cloudflareManager.update();
  timerSchedule.update();
}
