#include "src/config.h"
#include "src/storage.h"
#include "src/relay.h"
#include "src/button.h"
#include "src/wifi_manager.h"
#include "src/web_dashboard.h"
#include "src/cloud_manager.h"
#include "src/timer_schedule.h"

void setup() {
  Serial.begin(115200);
  storage.begin();
  relay.begin();                 // Safe boot: all active-LOW relays are forced OFF
  button.begin();
  wifiManager.begin();
  webDashboard.begin();
  timerSchedule.begin();
  cloudManager.begin();
}

void loop() {
  button.update();
  wifiManager.update();
  webDashboard.update();
  cloudManager.update();
  timerSchedule.update();
}
