#pragma once
#include <esp_crt_bundle.h>
#include <esp_http_client.h>

// Outbound HTTPS only. The network task never owns the motor or touches the web server.
struct RelayConfig { char host[128]; char key[65]; };
struct RelayJob {
  uint32_t epoch;
  char id[37], path[32], form[600];
  int64_t expires;
};
static QueueHandle_t relayJobs;
static TaskHandle_t relayThread;
static String relayBody;
static int relayStatus;


bool readRelay(RelayConfig &config) {
  Preferences p;
  if (!p.begin("feeder",true)) return false;
  bool valid = p.getBytesLength("relay") == sizeof(config) &&
               p.getBytes("relay",&config,sizeof(config)) == sizeof(config);
  p.end();
  return valid && config.host[0] && config.key[0];
}

void apiRelaySetup() {
  if (remoteCall || wifiState != WIFI_AP_ON) return fail("Use local setup");
  String host = server.arg("host"), token = server.arg("key");
  host.trim(); host.toLowerCase(); token.trim();
  if (host.startsWith("https://")) host.remove(0,8);
  if (host.endsWith("/")) host.remove(host.length()-1);
  bool clear = server.arg("clear") == "1";
  RelayConfig cfgRelay = {};
  if (!clear) {
    if (!host.endsWith(".workers.dev") || host.length() >= sizeof(cfgRelay.host) || token.length()!=64)
      return fail("Use the workers.dev address and 64 character device key");
    for (size_t i=0; i<host.length(); ++i)
      if (!isalnum(host[i]) && host[i]!='-' && host[i]!='.') return fail("Invalid host");
    for (size_t i=0; i<token.length(); ++i) if (!isxdigit(token[i])) return fail("Invalid key");
    strlcpy(cfgRelay.host,host.c_str(),sizeof(cfgRelay.host));
    strlcpy(cfgRelay.key,token.c_str(),sizeof(cfgRelay.key));
  }
  Preferences p;
  if (!p.begin("feeder",false)) return fail("Storage unavailable");
  bool saved = p.putBytes("relay",&cfgRelay,sizeof(cfgRelay)) == sizeof(cfgRelay);
  p.end();
  if (!saved) return fail("Could not save pairing");
  relayEnabled = !clear;
  networkEpoch.fetch_add(1);
  ok(clear ? "Remote access removed" : "Paired. Exit local control to connect.");
}

// The ESP-IDF CA bundle checks both the certificate chain and server hostname.
int exchangeRelay(const RelayConfig &conf, const String &path, const String &payload, String &out) {
  String url = String("https://")+conf.host+path;
  esp_http_client_config_t spec = {};
  spec.url=url.c_str();
  spec.crt_bundle_attach=esp_crt_bundle_attach;
  spec.timeout_ms=15000;
  spec.disable_auto_redirect=true;
  auto client=esp_http_client_init(&spec);
  if (!client) return -1;
  String auth=String("Bearer ")+conf.key;
  esp_http_client_set_header(client,"Authorization",auth.c_str());
  esp_http_client_set_header(client,"Content-Type","application/json");
  esp_http_client_set_method(client,HTTP_METHOD_POST);
  int status=-1;
  if (esp_http_client_open(client,payload.length())==ESP_OK &&
      (!payload.length() || esp_http_client_write(client,payload.c_str(),payload.length())==(int)payload.length())) {
    esp_http_client_fetch_headers(client);
    status=esp_http_client_get_status_code(client);
    if (status==200) {
      char buf[800];
      int count=esp_http_client_read_response(client,buf,sizeof(buf)-1);
      if (count<=0 || count>=int(sizeof(buf)-1) || !esp_http_client_is_complete_data_received(client)) status=-1;
      else { buf[count]=0; out=buf; }
    }
  }
  esp_http_client_close(client);
  esp_http_client_cleanup(client);
  return status;
}

std::atomic<bool> relayActive{false};
void relayTask(void*) {
  RelayConfig conf = {};
  uint32_t generation=UINT32_MAX;
  for (;;) {
    relayActive.store(false);
    vTaskDelay(pdMS_TO_TICKS(200));
    if (!relayOnline.load()) continue;
    relayActive.store(true);
    uint32_t epoch=networkEpoch.load();
    if (generation!=epoch) {
      conf = {};
      if (!readRelay(conf)) conf.host[0]=0;
      generation=epoch;
    }
    if (!conf.host[0]) { vTaskDelay(pdMS_TO_TICKS(1500)); continue; }
    String packet;
    int status=exchangeRelay(conf,"/bridge/poll","",packet);
    if (status==204) continue;
    if (status!=200) { vTaskDelay(pdMS_TO_TICKS(5000)); continue; }
    if (networkEpoch.load()!=epoch || !relayOnline.load()) continue;
    RelayJob job = {};
    int a=packet.indexOf('\n'), b=packet.indexOf('\n',a+1), c=packet.indexOf('\n',b+1);
    if (a!=36 || b<=a || c<=b || c-b>32 || packet.length()-c>sizeof(job.form)) continue;
    job.epoch=epoch;
    packet.substring(0,a).toCharArray(job.id,sizeof(job.id));
    job.expires=atoll(packet.substring(a+1,b).c_str());
    packet.substring(b+1,c).toCharArray(job.path,sizeof(job.path));
    packet.substring(c+1).toCharArray(job.form,sizeof(job.form));
    if (xQueueSend(relayJobs,&job,0)!=pdTRUE) continue;
    ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
    if (networkEpoch.load()!=epoch || !relayOnline.load()) continue;
    String unused;
    // Results are never retried as commands, even after an ambiguous disconnect.
    exchangeRelay(conf,String("/bridge/result/")+job.id+"/"+relayStatus,relayBody,unused);
  }
}

void startRelay() {
  RelayConfig conf = {};
  relayEnabled=readRelay(conf);
  relayJobs=xQueueCreate(1,sizeof(RelayJob));
  if (relayJobs && xTaskCreate(relayTask,"relay",12288,nullptr,1,&relayThread)!=pdPASS)
    logEvent("Remote connection task unavailable");
}

void relayLoop() {
  RelayJob job;
  if (!relayJobs || xQueueReceive(relayJobs,&job,0)!=pdTRUE) return;
  remoteCall=true;
  remoteArgs=String("&")+job.form+"&";
  remoteCode=0; remoteResult="";
  String path(job.path);
  int64_t now=time(nullptr);
  if (!relayOnline.load() || job.epoch!=networkEpoch.load() || WiFi.status()!=WL_CONNECTED ||
      !clockValid() || now>=job.expires || job.expires-now>12)
    fail("Request expired or disconnected");
  else if (path=="/api/status") apiStatus();
  else if (path=="/api/history/clear") apiClearHistory();
  else if (path=="/api/log") apiLog();
  else if (path=="/api/feed") apiFeed();
  else if (path=="/api/stop") apiStop();
  else if (path=="/api/meals") apiMeals();
  else if (path=="/api/clockcheck") apiClockCheck();
  else if (path=="/api/power") apiPower();
  else if (path=="/api/mode") apiMode();
  else if (path=="/api/settings") apiSettings();
  else if (path=="/api/clear") apiClear();
  else fail("Local setup required");
  remoteCall=false;
  relayBody=remoteResult;
  relayStatus=remoteCode;
  xTaskNotifyGive(relayThread);
}
