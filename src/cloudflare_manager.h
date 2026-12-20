#pragma once
#include <Arduino.h>
class CloudflareManagerN2 {
public:
  void begin();
  void update();
  String statusJson() const;
  bool connected() const;
private:
  uint32_t nextPollAt=0, nextTelemetryAt=0, nextScheduleAt=0;
  uint32_t wifiConnectedAt=0;
  bool wasWifiConnected=false;
  bool schedulesStarted=false;
  bool online=false;
  String state="belum_dikonfigurasi";
  String lastError="";
  bool request(const String& method,const String& path,const String& body,String& output,int& code);
  void pollCommand();
  void sendTelemetry();
  void syncSchedules();
};
extern CloudflareManagerN2 cloudflareManager;
