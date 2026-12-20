#pragma once
#include <Arduino.h>
class CloudManagerN2 {
public:
  void begin();
  void update();
  String statusJson() const;
private:
  uint32_t nextPollAt=0, nextStateAt=0;
  String state="konfigurasi_belum_lengkap";
  bool requestJson(const String& method,const String& path,const String& body,String& response);
  void pollCommands();
  void publishState();
  void acknowledge(const String& id,bool ok,const String& message);
};
extern CloudManagerN2 cloudManager;
