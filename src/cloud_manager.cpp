#include "cloud_manager.h"
#include "config.h"
#include "storage.h"
#include "wifi_manager.h"
#include "relay.h"
#include "timer_schedule.h"
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

CloudManagerN2 cloudManager;
static String baseUrl(){ String s=storage.getString("cf_url"); s.trim(); while(s.endsWith("/"))s.remove(s.length()-1); return s; }
static String deviceId(){ return storage.getString("cf_device"); }
static String deviceToken(){ return storage.getString("cf_token"); }
void CloudManagerN2::begin(){ nextPollAt=millis()+2000; nextStateAt=millis()+5000; }
bool CloudManagerN2::requestJson(const String& method,const String& path,const String& body,String& output){
  String base=baseUrl(), id=deviceId(), token=deviceToken();
  if(base.length()==0||id.length()==0||token.length()==0||!wifiManager.connected())return false;
  WiFiClientSecure client;
  client.useBuiltinCACertBundle(); // Verify Cloudflare TLS chain against the ESP32 root CA bundle.
  HTTPClient http; String url=base+"/v1/devices/"+id+path;
  if(!http.begin(client,url))return false;
  http.addHeader("Content-Type","application/json"); http.addHeader("X-Device-Token",token);
  int code= method=="GET" ? http.GET() : http.POST(body);
  if(code>0)output=http.getString(); http.end(); return code>=200&&code<300;
}
void CloudManagerN2::acknowledge(const String& id,bool ok,const String& message){
  String out; String body="{\"ok\":"+String(ok?"true":"false")+",\"message\":\""+message+"\"}";
  requestJson("POST","/commands/"+id+"/ack",body,out);
}
void CloudManagerN2::pollCommands(){
  String raw; if(!requestJson("GET","/commands","",raw)){state="cloud_terputus";return;}
  JsonDocument doc; if(deserializeJson(doc,raw)){state="respons_cloud_tidak_valid";return;}
  JsonArray commands=doc["commands"].as<JsonArray>();
  String recent=storage.getString("cf_done_ids");
  for(JsonObject item:commands){
    String id=item["id"]|"";
    if(id.length() && (String("|")+recent+"|").indexOf(String("|")+id+"|")>=0){ acknowledge(id,true,"duplikat diabaikan"); continue; }
    JsonObject c=item["command"].as<JsonObject>(); String type=c["type"]|""; bool ok=false; String msg="perintah tidak dikenal";
    int ch=c["channel"]| -1;
    if(ch>=0&&ch<4){
      if(type=="relay" && c["state"].is<bool>()){ relay.setRelay(ch,c["state"].as<bool>(),SRC_CLOUD); ok=true; msg="relay diterapkan"; }
      else if(type=="timer") { String action=c["action"]|""; if(action=="cancel"){timerSchedule.cancelTimer(ch);ok=true;msg="timer dibatalkan";} else if(action=="start"){bool target=c["target"]|false; uint32_t sec=c["seconds"]|0; if(sec>0&&sec<=604800){timerSchedule.startTimer(ch,target,sec*1000UL);ok=true;msg="timer dimulai";}} }
      else if(type=="schedule"){bool en=c["enabled"]|false;int on=c["onMinute"]| -1,off=c["offMinute"]| -1;if(on>=0&&on<1440&&off>=0&&off<1440){timerSchedule.setSchedule(ch,en,on,off);ok=true;msg="jadwal disimpan";}}
    }
    if(id.length()){
      if(ok){
        recent += (recent.length()?"|":"") + id;
        // Keep the last 16 command IDs to prevent lease retries from restarting timers.
        int count=0; for(int i=recent.length()-1;i>=0;i--) if(recent[i]=='|') count++;
        while(count>=16){ int cut=recent.indexOf('|'); if(cut<0)break; recent.remove(0,cut+1); count--; }
        storage.putString("cf_done_ids",recent);
      }
      acknowledge(id,ok,msg);
    }
  }
  state="terhubung";
}
void CloudManagerN2::publishState(){
  JsonDocument d; JsonArray channels=d["channels"].to<JsonArray>();
  for(int i=0;i<4;i++){JsonObject c=channels.add<JsonObject>();c["relay"]=relay.getRelay(i);uint32_t rem=0;c["timerActive"]=timerSchedule.getTimerStatus(i,rem);c["remainingMs"]=rem;ChannelSchedule s=storage.getSchedule(i);c["scheduleEnabled"]=s.enabled;c["onMinute"]=s.onMinute;c["offMinute"]=s.offMinute;}
  String body;serializeJson(d,body);String out;if(!requestJson("POST","/state",body,out)&&state!="cloud_terputus")state="gagal_kirim_status";
}
void CloudManagerN2::update(){uint32_t now=millis();if(!wifiManager.connected())return;if((int32_t)(now-nextPollAt)>=0){nextPollAt=now+2000;pollCommands();}if((int32_t)(now-nextStateAt)>=0){nextStateAt=now+10000;publishState();}}
String CloudManagerN2::statusJson()const{String url=baseUrl();url.replace("\\","\\\\");url.replace("\"","\\\"");String dev=deviceId();return "{\"state\":\""+state+"\",\"configured\":"+String(url.length()>0&&dev.length()>0&&deviceToken().length()>0?"true":"false")+",\"url\":\""+url+"\",\"device\":\""+dev+"\"}";}
