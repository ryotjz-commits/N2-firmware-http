#include "cloudflare_manager.h"
#include "config.h"
#include "storage.h"
#include "relay.h"
#include "wifi_manager.h"
#include "timer_schedule.h"
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

CloudflareManagerN2 cloudflareManager;
static String devicePath(){ return String("/api/devices/")+DEVICE_ID; }
void CloudflareManagerN2::begin(){ state="menunggu_wifi_dan_konfigurasi"; }
bool CloudflareManagerN2::connected() const { return online; }
String CloudflareManagerN2::statusJson() const {
  String j="{\"state\":\""+state+"\",\"connected\":"+(online?"true":"false")+",\"deviceId\":\""+String(DEVICE_ID)+"\",\"error\":\""+lastError+"\"}"; return j;
}
bool CloudflareManagerN2::request(const String& method,const String& path,const String& body,String& output,int& code){
  String key=storage.getString("cf_key"); key.trim();
  if(!key.length()){state="api_key_belum_diisi";online=false;return false;}
  if(WiFi.status()!=WL_CONNECTED){state="menunggu_wifi";online=false;return false;}
  WiFiClientSecure client;
  // Catatan: HTTPS terenkripsi, namun validasi sertifikat dinonaktifkan agar
  // kompatibel dengan ESP32 core yang berbeda. Untuk produksi, pasang CA root.
  client.setInsecure();
  HTTPClient http;
  http.setConnectTimeout(1200);
  http.setTimeout(1800);
  String url=String(CLOUDFLARE_BASE_URL)+path;
  if(!http.begin(client,url)){state="gagal_memulai_https";online=false;return false;}
  http.addHeader("X-Device-Key",key); http.addHeader("Content-Type","application/json");
  if(method=="GET") code=http.GET(); else if(method=="POST") code=http.POST(body); else if(method=="PUT") code=http.PUT(body); else code=-1;
  output=(code>0)?http.getString():""; http.end();
  if(code>=200 && code<300){online=true;state="terhubung";lastError="";return true;}
  online=false;state="http_error";lastError=String(code);return false;
}
void CloudflareManagerN2::pollCommand(){
  String out; int code=0;
  if(!request("GET",devicePath()+"/commands/next","",out,code))return;
  JsonDocument doc; if(deserializeJson(doc,out)) {lastError="json_command_invalid";return;}
  JsonVariant cmd=doc["command"]; if(cmd.isNull())return;
  long id=cmd["id"]|0; int ch=cmd["channel"]| -1; int value=cmd["state"]| -1;
  if(id<1 || ch<0 || ch>=RELAY_COUNT || (value!=0 && value!=1)) {lastError="command_fields_invalid";return;}
  relay.setRelay((uint8_t)ch,value==1,SRC_CLOUDFLARE);
  String ack="{\"commandId\":"+String(id)+"}"; String ackOut; int ackCode=0;
  request("POST",devicePath()+"/commands/ack",ack,ackOut,ackCode);
}
void CloudflareManagerN2::sendTelemetry(){
  String body="{\"channels\":[";
  for(uint8_t i=0;i<RELAY_COUNT;i++){
    if(i)body+=",";
    String name=storage.getString((String("chname")+i).c_str(),String("Relay ")+String(i+1));
    name.replace("\\","\\\\"); name.replace("\"","\\\"");
    body+="{\"relay\":"+String(relay.getRelay(i)?1:0)+",\"name\":\""+name+"\"}";
  }
  body+="]}"; String out; int code=0; request("POST",devicePath()+"/telemetry",body,out,code);
}
void CloudflareManagerN2::syncSchedules(){
  String out; int code=0;
  if(!request("GET",devicePath()+"/automation/schedules","",out,code))return;
  JsonDocument doc; if(deserializeJson(doc,out)){lastError="json_schedule_invalid";return;}
  JsonArray arr=doc["schedules"].as<JsonArray>();
  for(JsonObject row:arr){
    int ch=row["channel"]| -1; int en=row["enabled"]|0; int on=row["onMinute"]|0; int off=row["offMinute"]|0;
    if(ch<0||ch>=RELAY_COUNT||on<0||on>1439||off<0||off>1439)continue;
    ChannelSchedule old=storage.getSchedule((uint8_t)ch);
    if(old.enabled!=(en==1)||old.onMinute!=(uint16_t)on||old.offMinute!=(uint16_t)off)
      timerSchedule.setSchedule((uint8_t)ch,en==1,(uint16_t)on,(uint16_t)off);
  }
}
void CloudflareManagerN2::update(){
  if(!storage.getString("cf_key").length()){
    online=false; state="api_key_belum_diisi"; wasWifiConnected=false; schedulesStarted=false; return;
  }
  if(WiFi.status()!=WL_CONNECTED){
    online=false; state="menunggu_wifi"; wasWifiConnected=false; schedulesStarted=false;
    nextPollAt=nextTelemetryAt=nextScheduleAt=0;
    return;
  }

  const uint32_t now=millis();
  // Beri waktu 5 detik setelah asosiasi Wi-Fi agar DHCP/DNS/router stabil.
  if(!wasWifiConnected){
    wasWifiConnected=true; wifiConnectedAt=now; schedulesStarted=false;
    online=false; state="menstabilkan_koneksi"; return;
  }
  if(!schedulesStarted){
    if((uint32_t)(now-wifiConnectedAt)<5000UL) return;
    // Sebar request awal. Jangan menjalankan 3 HTTPS handshake dalam satu loop.
    nextPollAt=now+1500UL;
    nextTelemetryAt=now+7000UL;
    nextScheduleAt=now+12000UL;
    schedulesStarted=true;
    state="menunggu_sinkronisasi_cloudflare";
    return;
  }

  // Maksimal SATU transaksi HTTPS per pemanggilan update agar dashboard lokal
  // tetap mendapat giliran melayani request browser.
  if((int32_t)(now-nextPollAt)>=0){
    nextPollAt=now+4000UL;
    pollCommand();
    return;
  }
  if((int32_t)(now-nextTelemetryAt)>=0){
    nextTelemetryAt=now+20000UL;
    sendTelemetry();
    return;
  }
  if((int32_t)(now-nextScheduleAt)>=0){
    nextScheduleAt=now+60000UL;
    syncSchedules();
    return;
  }
}
