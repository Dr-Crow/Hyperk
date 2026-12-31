#include "Arduino.h"
#include "main.h"
#include "dual_direct_policy.h"
#include <iostream>
namespace WebServerProvider{void setupWebServer(){httpCalls++;}}
namespace Mdns{void startMDNS(){mdnsCalls++;}}
namespace Manager{void scheduleApplyConfig(){} void scheduleReboot(uint32_t){} void cancelScheduledReboot(){} void processEvents(){managerCalls++;}}
namespace UdpReceiver{void handleDDP(WiFiUDP& u){assert(u.bound);receivedCalls++;} void handleRealTime(WiFiUDP&u){assert(u.bound);receivedCalls++;} void handleRAW(WiFiUDP&u){assert(u.bound);receivedCalls++;}}
namespace Config{bool loadConfig(){return true;} unsigned int getSeriaPortSpeed(){return 1500000;} bool getWifiCredentials(const char*&s,const char*&p){s="test";p="test";return creds;}}
namespace SerialPort{void init(unsigned int){} uint32_t getFreeSerialPortStack(){return 0;}}
namespace Leds{void applyLedConfig(){}}
namespace WifiRecovery{void registerEventHandler(){stockRecoveryCalls++;}void processWiFiRecovery(){stockRecoveryCalls++;}}
void setup(); void loop();
int main(int argc,char**argv) {
 assert(argc==2);std::string scenario=argv[1];
 DualDirect::Retry t;assert(t.due(UINT32_MAX-10,20));assert(!t.due(5,20));assert(t.due(10,20));t.reset();assert(t.due(10,20));
 const IPAddress direct(10,254,254,2);
 assert(DualDirect::overlaps(0x0afeff02u,0xfffffffcu,0x0afeff80u,0xffffff00u));
 assert(!DualDirect::overlaps(0x0afeff02u,0xfffffffcu,0xc0a81401u,0xffffff00u));
 DualDirect::StreamPolicy wrap(DualDirect::Link::Ethernet,true,1000);
 assert(wrap.select(UINT32_MAX-1000,false,true)==DualDirect::Link::WiFi);
 assert(wrap.select(UINT32_MAX-500,true,true)==DualDirect::Link::WiFi);
 assert(wrap.select(498,true,true)==DualDirect::Link::WiFi);
 assert(wrap.select(499,true,true)==DualDirect::Link::Ethernet);
 if(scenario=="stock") {
  setup();loop();assert(ETH.starts==1&&ETH.configs==0&&beginCalls==0&&binds.size()==3&&httpCalls==1&&mdnsCalls==1);for(auto&b:binds)assert(b.first==IPAddress());
 } else if(scenario=="dual") {
  setup();loop();assert(ETH.configs==1&&ETH.priority==10&&beginCalls==1&&binds.size()==3&&httpCalls==1&&mdnsCalls==1);for(auto&b:binds)assert(b.first==direct);
  wifiUp=true;loop();const int n=receivedCalls;ethLink=false;loop();assert(udpStops==3&&receivedCalls==n&&beginCalls==1&&reconnectCalls==0);
  ethLink=true;loop();assert(binds.size()==6&&receivedCalls==n+3&&beginCalls==1);
  wifiUp=false;clock_ms=14999;loop();assert(reconnectCalls==0);clock_ms=15000;loop();assert(reconnectCalls==1&&ETH.configs==1&&ETH.starts==1);clock_ms=15001;loop();assert(reconnectCalls==1&&managerCalls>0&&stockRecoveryCalls==0&&apCalls==0);
 } else if(scenario=="late") {
  ethInitOK=false;setup();assert(beginCalls==1&&binds.empty());wifiUp=true;loop();assert(mdnsCalls==1);
  ethInitOK=true;configFails=1;clock_ms=10000;loop();assert(ETH.configs==1&&binds.empty());assert(!ETH.started()&&ETH.ends==1);clock_ms=19999;loop();assert(ETH.configs==1);clock_ms=20000;bindFails=1;loop();assert(ETH.configs==2&&binds.size()==3&&WiFi.STA.dns[0]==IPAddress(1,1,1,1)&&receivedCalls==0&&udpStops==3);clock_ms=21000;loop();assert(binds.size()==6&&receivedCalls==3&&beginCalls==1); ETH.gw=IPAddress(1,2,3,4);loop();assert(!ETH.started()&&ETH.ends==2&&udpStops==6);
 } else if(scenario=="no-creds") {
  creds=false;setup();loop();assert(binds.size()==3&&beginCalls==0&&apCalls==0&&httpCalls==1);
 } else if(scenario=="ethernet-fallback") {
  ethLink=false;wifiUp=true;setup();loop();assert(httpCalls==1&&binds.size()==3);
  for(auto&b:binds)assert(b.first==WiFi.ip);
  ethLink=true;clock_ms=100;loop();assert(binds.size()==3);
  ethLink=false;clock_ms=4999;loop();assert(binds.size()==3);
  ethLink=true;clock_ms=5000;loop();clock_ms=9999;loop();assert(binds.size()==3);
  clock_ms=10000;loop();assert(binds.size()==6&&udpStops==3&&binds.back().first==direct);
  ethLink=false;loop();assert(binds.size()==9&&udpStops==6&&binds.back().first==WiFi.ip);
  wifiUp=false;loop();assert(udpStops==9&&binds.size()==9);
  wifiUp=true;loop();assert(binds.size()==12&&binds.back().first==WiFi.ip);
  WiFi.ip=IPAddress(192,168,20,12);loop();assert(udpStops==12&&binds.size()==15&&binds.back().first==WiFi.ip);
 } else if(scenario=="wifi-only") {
  setup();loop();assert(httpCalls==1&&mdnsCalls==1&&binds.empty());
  wifiUp=true;loop();assert(binds.size()==3&&binds.back().first==WiFi.ip);
  ethLink=false;loop();assert(binds.size()==3&&udpStops==0);
  wifiUp=false;ethLink=true;loop();assert(udpStops==3&&binds.size()==3);
 } else if(scenario=="wifi-fallback") {
  setup();loop();assert(binds.size()==3&&binds.back().first==direct);
  wifiUp=true;clock_ms=100;loop();clock_ms=5099;loop();assert(binds.size()==3);
  WiFi.ip=IPAddress(192,168,20,12);clock_ms=5100;loop();assert(binds.size()==3);
  clock_ms=10099;loop();assert(binds.size()==3);
  clock_ms=10100;loop();assert(binds.size()==6&&binds.back().first==WiFi.ip&&udpStops==3);
  wifiUp=false;loop();assert(binds.size()==9&&binds.back().first==direct&&udpStops==6);
 } else if(scenario=="overlap") {
  setup();loop();assert(binds.size()==3);
  wifiUp=true;WiFi.ip=IPAddress(10,254,254,8);loop();
  assert(!ETH.started()&&udpStops==3&&binds.size()==3);
  clock_ms=10000;loop();assert(!ETH.started()&&ETH.starts==1);
  WiFi.ip=IPAddress(192,168,20,10);loop();
  assert(ETH.started()&&binds.size()==6&&binds.back().first==direct);
 } else if(scenario=="neither") {
  creds=false;ethLink=false;setup();loop();assert(httpCalls==1&&binds.empty()&&apCalls==0);
  ethLink=true;loop();assert(binds.empty()&&mdnsCalls==1); // ethernet management only
 } else assert(false);
 std::cout<<scenario<<" passed\n";
}
