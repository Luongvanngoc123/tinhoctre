/*
 * HE THONG PHAT HIEN HUT THUOC TRONG TRUONG HOC
 * ESP32 + DHT11 + MQ2
 * 
 * Tinh nang:
 * 1. Captive Portal: Quet WiFi, chon mang, nhap mat khau
 * 2. Test ket noi server truoc khi luu
 * 3. Nhap token thiet bi tu dashboard
 * 4. Luu cau hinh vao bo nho (Preferences)
 * 5. Nut BOOT giu 3 giay de reset cau hinh
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <DHT.h>
#include <Preferences.h>
#include "config.h"

// ===== DOI TUONG TOAN CUC =====
DHT dht(DHTPIN, DHTTYPE);
WebServer server(80);
Preferences prefs;
WiFiClientSecure secureClient;

// ===== SETUP SSL =====
void setupSecureClient() {
  secureClient.setInsecure();           // Bo qua xac thuc chung chi
  secureClient.setHandshakeTimeout(15); // 15 giay cho SSL handshake
  secureClient.setTimeout(15);          // 15 giay timeout
}

// ===== BIEN TOAN CUC =====
String savedSSID = "";
String savedPassword = "";
String savedToken = "";
String savedServerURL = "";

unsigned long lastSendTime = 0;
bool isAuthenticated = false;
bool setupMode = false;

// ===== THUAT TOAN PHAT HIEN THONG MINH =====
#define AVG_SAMPLES     5       // So mau trung binh
#define RATE_THRESHOLD  300     // Tang >300 trong 10 giay = dang hut
#define RATE_WINDOW_MS  10000   // Cua so 10 giay
#define COOLDOWN_MS     300000  // 5 phut cooldown giua cac canh bao

int smokeHistory[AVG_SAMPLES] = {0};
int smokeIndex = 0;
bool smokeHistoryFull = false;
int previousSmoke = 0;
unsigned long previousSmokeTime = 0;
unsigned long lastAlertTime = 0;

// ===== GIAO DIEN CAPTIVE PORTAL =====
const char SETUP_PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Cai Dat Cam Bien Khoi</title>
<style>
*{margin:0;padding:0;box-sizing:border-box}
body{font-family:'Segoe UI',sans-serif;background:#0f172a;color:#e2e8f0;min-height:100vh;padding:16px}
.container{max-width:420px;margin:0 auto}
h1{text-align:center;font-size:22px;margin:12px 0;color:#38bdf8}
h2{font-size:16px;margin:16px 0 8px;color:#94a3b8}
.card{background:#1e293b;border-radius:12px;padding:16px;margin:12px 0;border:1px solid #334155}
.wifi-item{display:flex;justify-content:space-between;align-items:center;padding:10px;margin:4px 0;background:#0f172a;border-radius:8px;cursor:pointer;border:2px solid transparent;transition:.2s}
.wifi-item:hover,.wifi-item.selected{border-color:#38bdf8;background:#1e3a5f}
.wifi-item .name{font-weight:600;font-size:14px}
.wifi-item .info{font-size:12px;color:#64748b}
.signal{font-size:18px}
input,select{width:100%;padding:12px;background:#0f172a;border:1px solid #334155;border-radius:8px;color:#e2e8f0;font-size:14px;margin:6px 0}
input:focus{border-color:#38bdf8;outline:none}
.btn{width:100%;padding:14px;border:none;border-radius:10px;font-size:16px;font-weight:700;cursor:pointer;margin:8px 0;transition:.2s}
.btn-primary{background:linear-gradient(135deg,#0ea5e9,#38bdf8);color:#0f172a}
.btn-primary:hover{transform:translateY(-1px);box-shadow:0 4px 15px rgba(56,189,248,.3)}
.btn-scan{background:#334155;color:#e2e8f0}
.btn-scan:hover{background:#475569}
.btn:disabled{opacity:.5;cursor:not-allowed}
.status{padding:12px;border-radius:8px;margin:8px 0;font-size:14px;text-align:center;font-weight:600}
.status.ok{background:#064e3b;color:#34d399;border:1px solid #065f46}
.status.err{background:#450a0a;color:#f87171;border:1px solid #7f1d1d}
.status.loading{background:#1e3a5f;color:#38bdf8;border:1px solid #1e40af}
.step{display:flex;align-items:center;gap:8px;padding:8px;margin:4px 0;font-size:14px;color:#64748b}
.step.active{color:#38bdf8}
.step.done{color:#34d399}
.step-num{width:28px;height:28px;border-radius:50%;display:flex;align-items:center;justify-content:center;font-weight:700;font-size:13px;border:2px solid currentColor;flex-shrink:0}
.hidden{display:none}
label{font-size:13px;color:#94a3b8;margin-top:8px;display:block}
.logo{text-align:center;font-size:40px;margin:8px 0}
#wifiList{max-height:250px;overflow-y:auto}
.spinner{display:inline-block;width:16px;height:16px;border:2px solid #38bdf8;border-top-color:transparent;border-radius:50%;animation:spin .6s linear infinite;vertical-align:middle;margin-right:6px}
@keyframes spin{to{transform:rotate(360deg)}}
</style>
</head>
<body>
<div class="container">
<div class="logo">🚭</div>
<h1>Cai Dat Cam Bien Khoi</h1>

<!-- STEPS -->
<div class="card">
<div class="step active" id="s1"><div class="step-num">1</div>Chon mang WiFi</div>
<div class="step" id="s2"><div class="step-num">2</div>Ket noi & test server</div>
<div class="step" id="s3"><div class="step-num">3</div>Nhap token thiet bi</div>
</div>

<!-- STEP 1: WIFI -->
<div id="step1">
<div class="card">
<h2>Mang WiFi kha dung</h2>
<button class="btn btn-scan" onclick="scanWifi()">Quet lai mang WiFi</button>
<div id="wifiList"><div class="status loading"><span class="spinner"></span>Dang quet...</div></div>
</div>
<div class="card" id="passCard" class="hidden">
<label>Mat khau WiFi</label>
<input type="password" id="wifiPass" placeholder="Nhap mat khau WiFi">
<button class="btn btn-primary" onclick="connectWifi()">Ket noi WiFi</button>
<div id="wifiStatus"></div>
</div>
</div>

<!-- STEP 2: SERVER TEST (hidden) -->
<div id="step2" class="hidden">
<div class="card">
<h2>Server URL</h2>
<input type="text" id="serverUrl" value="%SERVER_URL%">
<button class="btn btn-primary" onclick="testServer()">Test ket noi server</button>
<div id="serverStatus"></div>
</div>
</div>

<!-- STEP 3: TOKEN (hidden) -->
<div id="step3" class="hidden">
<div class="card">
<h2>Token thiet bi</h2>
<p style="font-size:13px;color:#64748b;margin:4px 0">Lay token tu Dashboard > Quan ly thiet bi > Them thiet bi</p>
<input type="text" id="tokenInput" placeholder="VD: 17abd718-e506-4131-a154-...">
<button class="btn btn-primary" onclick="saveConfig()">Luu & Khoi dong</button>
<div id="tokenStatus"></div>
</div>
</div>

</div>
<script>
let selectedSSID='';

function scanWifi(){
  document.getElementById('wifiList').innerHTML='<div class="status loading"><span class="spinner"></span>Dang quet...</div>';
  fetch('/scan').then(r=>r.json()).then(d=>{
    let h='';
    if(!d.length){h='<div class="status err">Khong tim thay mang nao!</div>';}
    else{d.forEach(w=>{
      let sig=w.rssi>-50?'|||':w.rssi>-70?'||':'|';
      let lock=w.enc?'🔒':'🔓';
      h+=`<div class="wifi-item" onclick="selectWifi(this,'${w.ssid.replace(/'/g,"\\'")}')">
        <div><div class="name">${w.ssid}</div><div class="info">${lock} ${w.rssi}dBm Ch${w.ch}</div></div>
        <div class="signal">${sig}</div></div>`;
    });}
    document.getElementById('wifiList').innerHTML=h;
  }).catch(()=>{
    document.getElementById('wifiList').innerHTML='<div class="status err">Loi quet WiFi!</div>';
  });
}

function selectWifi(el,ssid){
  document.querySelectorAll('.wifi-item').forEach(e=>e.classList.remove('selected'));
  el.classList.add('selected');
  selectedSSID=ssid;
  document.getElementById('passCard').classList.remove('hidden');
  document.getElementById('wifiPass').focus();
}

function connectWifi(){
  if(!selectedSSID){alert('Chon mang WiFi truoc!');return;}
  let pass=document.getElementById('wifiPass').value;
  document.getElementById('wifiStatus').innerHTML='<div class="status loading"><span class="spinner"></span>Dang ket noi '+selectedSSID+' va test server...</div>';
  
  fetch('/connect',{method:'POST',headers:{'Content-Type':'application/json'},
    body:JSON.stringify({ssid:selectedSSID,password:pass})
  }).then(r=>r.json()).then(d=>{
    if(d.success){
      document.getElementById('s1').className='step done';
      let msg='WiFi OK (IP: '+d.ip+')';
      msg+=d.internetOk?' | Internet OK':' | Internet FAIL';
      if(d.serverOk){
        msg+=' | Server OK';
        document.getElementById('wifiStatus').innerHTML='<div class="status ok">'+msg+'</div>';
        document.getElementById('s2').className='step done';
        document.getElementById('s3').className='step active';
        document.getElementById('step3').classList.remove('hidden');
        document.getElementById('step3').scrollIntoView({behavior:'smooth'});
      } else {
        msg+=' | Server FAIL ('+d.serverError+')';
        document.getElementById('wifiStatus').innerHTML='<div class="status err">'+msg+'</div>';
        document.getElementById('s2').className='step active';
      }
    } else {
      document.getElementById('wifiStatus').innerHTML='<div class="status err">'+d.message+'</div>';
    }
  }).catch(()=>{
    document.getElementById('wifiStatus').innerHTML='<div class="status err">Loi ket noi!</div>';
  });
}

function testServer(){
  let url=document.getElementById('serverUrl').value;
  document.getElementById('serverStatus').innerHTML='<div class="status loading"><span class="spinner"></span>Dang test ket noi...</div>';
  
  fetch('/test-server',{method:'POST',headers:{'Content-Type':'application/json'},
    body:JSON.stringify({url:url})
  }).then(r=>r.json()).then(d=>{
    if(d.success){
      document.getElementById('serverStatus').innerHTML=`<div class="status ok">Ket noi server thanh cong!</div>`;
      document.getElementById('s2').className='step done';
      document.getElementById('s3').className='step active';
      document.getElementById('step3').classList.remove('hidden');
      document.getElementById('step3').scrollIntoView({behavior:'smooth'});
    } else {
      document.getElementById('serverStatus').innerHTML=`<div class="status err">${d.message}</div>`;
    }
  }).catch(()=>{
    document.getElementById('serverStatus').innerHTML='<div class="status err">Loi ket noi server!</div>';
  });
}

function saveConfig(){
  let token=document.getElementById('tokenInput').value.trim();
  if(!token){alert('Nhap token!');return;}
  let url=document.getElementById('serverUrl').value;
  document.getElementById('tokenStatus').innerHTML='<div class="status loading"><span class="spinner"></span>Dang xac thuc token...</div>';
  
  fetch('/save',{method:'POST',headers:{'Content-Type':'application/json'},
    body:JSON.stringify({token:token,url:url})
  }).then(r=>r.json()).then(d=>{
    if(d.success){
      document.getElementById('tokenStatus').innerHTML='<div class="status ok">Thanh cong! Thiet bi dang khoi dong lai...</div>';
      document.getElementById('s3').className='step done';
    } else {
      document.getElementById('tokenStatus').innerHTML=`<div class="status err">${d.message}</div>`;
    }
  }).catch(()=>{
    document.getElementById('tokenStatus').innerHTML='<div class="status err">Loi luu cau hinh!</div>';
  });
}

// Quet WiFi khi load
scanWifi();
</script>
</body>
</html>
)rawliteral";

// ===== DOC CAU HINH TU PREFERENCES =====
bool loadConfig() {
  prefs.begin("smoke-cfg", true); // readonly
  savedSSID = prefs.getString("ssid", "");
  savedPassword = prefs.getString("pass", "");
  savedToken = prefs.getString("token", "");
  savedServerURL = prefs.getString("server", SERVER_URL);
  prefs.end();
  
  Serial.println("Cau hinh da luu:");
  Serial.println("  SSID: " + (savedSSID.length() > 0 ? savedSSID : "(chua co)"));
  Serial.println("  Token: " + (savedToken.length() > 0 ? savedToken.substring(0, 8) + "..." : "(chua co)"));
  Serial.println("  Server: " + savedServerURL);
  
  return savedSSID.length() > 0 && savedToken.length() > 0;
}

// ===== LUU CAU HINH =====
void saveConfigToPrefs(String ssid, String pass, String token, String serverUrl) {
  prefs.begin("smoke-cfg", false);
  prefs.putString("ssid", ssid);
  prefs.putString("pass", pass);
  prefs.putString("token", token);
  prefs.putString("server", serverUrl);
  prefs.end();
  Serial.println("Da luu cau hinh!");
}

// ===== XOA CAU HINH =====
void clearConfig() {
  prefs.begin("smoke-cfg", false);
  prefs.clear();
  prefs.end();
  Serial.println("Da xoa cau hinh!");
}

// ===== CAPTIVE PORTAL: TRANG CHU =====
void handleRoot() {
  String page = FPSTR(SETUP_PAGE);
  page.replace("%SERVER_URL%", String(SERVER_URL));
  server.send(200, "text/html", page);
}

// ===== CAPTIVE PORTAL: QUET WIFI =====
void handleScan() {
  Serial.println("Dang quet WiFi...");
  int n = WiFi.scanNetworks();
  
  JsonDocument doc;
  JsonArray arr = doc.to<JsonArray>();
  
  for (int i = 0; i < n; i++) {
    JsonObject wifi = arr.add<JsonObject>();
    wifi["ssid"] = WiFi.SSID(i);
    wifi["rssi"] = WiFi.RSSI(i);
    wifi["ch"] = WiFi.channel(i);
    wifi["enc"] = (WiFi.encryptionType(i) != WIFI_AUTH_OPEN);
  }
  
  String json;
  serializeJson(doc, json);
  server.send(200, "application/json", json);
  Serial.println("Tim thay " + String(n) + " mang");
}

// ===== CAPTIVE PORTAL: KET NOI WIFI =====
void handleConnect() {
  JsonDocument doc;
  deserializeJson(doc, server.arg("plain"));
  
  String ssid = doc["ssid"].as<String>();
  String pass = doc["password"].as<String>();
  
  Serial.println("Dang ket noi " + ssid + "...");
  
  // Ngat AP tam thoi de ket noi WiFi
  WiFi.mode(WIFI_AP_STA);
  WiFi.begin(ssid.c_str(), pass.c_str());
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  Serial.println();
  
  JsonDocument res;
  if (WiFi.status() == WL_CONNECTED) {
    savedSSID = ssid;
    savedPassword = pass;
    res["success"] = true;
    res["ip"] = WiFi.localIP().toString();
    Serial.println("Da ket noi! IP: " + WiFi.localIP().toString());
    
    // 1. Test internet (Google)
    Serial.println("Test internet (Google)...");
    HTTPClient httpGoogle;
    httpGoogle.begin("http://www.google.com/generate_204");
    httpGoogle.setTimeout(5000);
    int googleCode = httpGoogle.GET();
    httpGoogle.end();
    
    bool internetOk = (googleCode > 0);
    res["internetOk"] = internetOk;
    Serial.println(internetOk ? "Internet OK!" : ("Internet FAIL: " + String(googleCode)));
    
    // 2. Test server API
    if (internetOk) {
      Serial.println("Test server: " + String(SERVER_URL));
      HTTPClient http;
      http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
      String testUrl = String(SERVER_URL) + "/api/status";
      if (testUrl.startsWith("https")) {
        secureClient.setInsecure();
        http.begin(secureClient, testUrl);
      } else {
        http.begin(testUrl);
      }
      http.setTimeout(10000);
      int httpCode = http.GET();
      http.end();
      
      if (httpCode >= 200 && httpCode < 400) {
        res["serverOk"] = true;
        savedServerURL = String(SERVER_URL);
        Serial.println("Server OK! Code: " + String(httpCode));
      } else {
        res["serverOk"] = false;
        res["serverError"] = httpCode;
        Serial.println("Server loi: " + String(httpCode));
      }
    } else {
      res["serverOk"] = false;
      res["serverError"] = "Khong co Internet";
    }
  } else {
    res["success"] = false;
    res["message"] = "Khong the ket noi. Kiem tra mat khau!";
    Serial.println("Ket noi that bai!");
  }
  
  String json;
  serializeJson(res, json);
  server.send(200, "application/json", json);
}

// ===== CAPTIVE PORTAL: TEST SERVER =====
void handleTestServer() {
  JsonDocument doc;
  deserializeJson(doc, server.arg("plain"));
  
  String url = doc["url"].as<String>();
  
  Serial.println("Test ket noi server: " + url);
  
  HTTPClient http;
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  String testUrl2 = url + "/api/status";
  if (testUrl2.startsWith("https")) {
    secureClient.setInsecure();
    http.begin(secureClient, testUrl2);
  } else {
    http.begin(testUrl2);
  }
  http.setTimeout(10000);
  int httpCode = http.GET();
  
  JsonDocument res;
  // Chap nhan 2xx va 3xx la server hoat dong
  if (httpCode >= 200 && httpCode < 400) {
    res["success"] = true;
    savedServerURL = url;
    Serial.println("Server OK! Code: " + String(httpCode));
  } else {
    res["success"] = false;
    if (httpCode < 0) {
      res["message"] = "Khong the ket noi server! Kiem tra URL";
    } else {
      res["message"] = "Server tra ve loi: " + String(httpCode);
    }
    Serial.println("Server loi: " + String(httpCode));
  }
  http.end();
  
  String json;
  serializeJson(res, json);
  server.send(200, "application/json", json);
}

// ===== CAPTIVE PORTAL: LUU CAU HINH =====
void handleSave() {
  JsonDocument doc;
  deserializeJson(doc, server.arg("plain"));
  
  String token = doc["token"].as<String>();
  String url = doc["url"].as<String>();
  
  Serial.println("Xac thuc token...");
  
  // Test token voi server
  HTTPClient http;
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  String authUrl = url + "/api/auth";
  if (authUrl.startsWith("https")) {
    secureClient.setInsecure();
    http.begin(secureClient, authUrl);
  } else {
    http.begin(authUrl);
  }
  http.addHeader("Content-Type", "application/json");
  
  JsonDocument authDoc;
  authDoc["token"] = token;
  String payload;
  serializeJson(authDoc, payload);
  
  int httpCode = http.POST(payload);
  
  JsonDocument res;
  if (httpCode == 200) {
    savedToken = token;
    savedServerURL = url;
    
    // Luu vao Preferences
    saveConfigToPrefs(savedSSID, savedPassword, savedToken, savedServerURL);
    
    res["success"] = true;
    Serial.println("Token hop le! Dang khoi dong lai...");
    
    String json;
    serializeJson(res, json);
    server.send(200, "application/json", json);
    
    delay(2000);
    ESP.restart();
  } else {
    res["success"] = false;
    res["message"] = "Token khong hop le! Ma loi: " + String(httpCode);
    Serial.println("Token khong hop le: " + String(httpCode));
    
    String json;
    serializeJson(res, json);
    server.send(200, "application/json", json);
  }
  http.end();
}

// ===== BAT CHE DO SETUP (CAPTIVE PORTAL) =====
void startSetupMode() {
  setupMode = true;
  
  Serial.println();
  Serial.println("========================================");
  Serial.println("  CHE DO CAI DAT - CAPTIVE PORTAL");
  Serial.println("========================================");
  Serial.println("  WiFi: " + String(AP_SSID));
  Serial.println("  Pass: " + String(AP_PASSWORD));
  Serial.println("  URL:  http://192.168.4.1");
  Serial.println("========================================");
  Serial.println();
  
  // Bat Access Point
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASSWORD, AP_CHANNEL);
  
  delay(500);
  Serial.println("AP IP: " + WiFi.softAPIP().toString());
  
  // Dinh tuyen web server
  server.on("/", handleRoot);
  server.on("/scan", HTTP_GET, handleScan);
  server.on("/connect", HTTP_POST, handleConnect);
  server.on("/test-server", HTTP_POST, handleTestServer);
  server.on("/save", HTTP_POST, handleSave);
  
  // Redirect captive portal
  server.onNotFound([]() {
    server.sendHeader("Location", "/");
    server.send(302, "text/plain", "");
  });
  
  server.begin();
  Serial.println("Web server da khoi dong!");
  
  // Nhap nhay LED bao hieu che do setup
  while (setupMode) {
    server.handleClient();
    
    // Nhap nhay LED cham
    static unsigned long lastBlink = 0;
    if (millis() - lastBlink > 500) {
      lastBlink = millis();
      digitalWrite(LED_PIN, !digitalRead(LED_PIN));
    }
    
    delay(1);
  }
}

// ===== KET NOI WIFI DA LUU =====
void connectSavedWiFi() {
  Serial.print("Dang ket noi WiFi: " + savedSSID);
  
  WiFi.mode(WIFI_STA);
  WiFi.begin(savedSSID.c_str(), savedPassword.c_str());
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
    digitalWrite(LED_PIN, !digitalRead(LED_PIN));
  }
  
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("Da ket noi! IP: " + WiFi.localIP().toString());
    digitalWrite(LED_PIN, HIGH);
  } else {
    Serial.println("Khong the ket noi WiFi! Vao che do cai dat...");
    startSetupMode();
  }
}

// ===== XAC THUC VOI SERVER =====
bool authenticateWithServer() {
  if (WiFi.status() != WL_CONNECTED) return false;
  
  HTTPClient http;
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  String authUrl2 = savedServerURL + "/api/auth";
  if (authUrl2.startsWith("https")) {
    secureClient.setInsecure();
    http.begin(secureClient, authUrl2);
  } else {
    http.begin(authUrl2);
  }
  http.addHeader("Content-Type", "application/json");
  
  JsonDocument doc;
  doc["token"] = savedToken;
  
  String payload;
  serializeJson(doc, payload);
  
  Serial.print("Dang xac thuc... ");
  int httpCode = http.POST(payload);
  
  if (httpCode == 200) {
    Serial.println("Thanh cong!");
    http.end();
    return true;
  } else {
    Serial.println("Loi: " + String(httpCode));
    http.end();
    return false;
  }
}

// ===== GUI DU LIEU CAM BIEN =====
void sendSensorData(float temperature, float humidity, int smokeLevel, bool smokeDetected) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Mat ket noi WiFi, thu lai...");
    connectSavedWiFi();
    return;
  }
  
  HTTPClient http;
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  String dataUrl = savedServerURL + "/api/data";
  if (dataUrl.startsWith("https")) {
    secureClient.setInsecure();
    http.begin(secureClient, dataUrl);
  } else {
    http.begin(dataUrl);
  }
  http.addHeader("Content-Type", "application/json");
  http.addHeader("Authorization", "Bearer " + savedToken);
  
  JsonDocument doc;
  doc["temperature"] = temperature;
  doc["humidity"] = humidity;
  doc["smoke_level"] = smokeLevel;
  doc["smoke_detected"] = smokeDetected;
  
  String payload;
  serializeJson(doc, payload);
  
  int httpCode = http.POST(payload);
  
  if (httpCode == 200 || httpCode == 201) {
    Serial.println("Da gui du lieu");
  } else {
    Serial.print("Loi gui: ");
    Serial.println(httpCode);
    if (httpCode == 401) {
      isAuthenticated = authenticateWithServer();
    }
  }
  http.end();
}

// ===== DOC CAM BIEN (THUAT TOAN THONG MINH) =====
void readAndSendSensors() {
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();
  int smokeRaw = analogRead(MQ2_AO_PIN);
  
  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("Loi doc DHT11!");
    humidity = -1;
    temperature = -1;
  }
  
  // 1. Bu do am cho MQ2 (do am cao -> gia tri doc thay doi)
  int smokeLevel = smokeRaw;
  if (humidity > 0 && humidity < 100) {
    smokeLevel = (int)(smokeRaw / (1.0 + 0.02 * (humidity - 65.0)));
  }
  
  // 2. Moving Average (trung binh 5 mau)
  smokeHistory[smokeIndex] = smokeLevel;
  smokeIndex = (smokeIndex + 1) % AVG_SAMPLES;
  if (smokeIndex == 0) smokeHistoryFull = true;
  
  int samplesCount = smokeHistoryFull ? AVG_SAMPLES : smokeIndex;
  int smokeAvg = 0;
  for (int i = 0; i < samplesCount; i++) {
    smokeAvg += smokeHistory[i];
  }
  smokeAvg = samplesCount > 0 ? smokeAvg / samplesCount : smokeLevel;
  
  // 3. Rate of Change (toc do tang)
  unsigned long now = millis();
  int smokeRate = 0;
  if (previousSmokeTime > 0 && (now - previousSmokeTime) < RATE_WINDOW_MS) {
    smokeRate = smokeAvg - previousSmoke;
  }
  previousSmoke = smokeAvg;
  previousSmokeTime = now;
  
  // 4. Quyet dinh canh bao thong minh
  bool smokeDetected = false;
  String alertReason = "";
  
  if (smokeAvg > SMOKE_THRESHOLD * 1.2) {
    // Muc cao chac chan -> canh bao
    smokeDetected = true;
    alertReason = "Muc khoi rat cao";
  } else if (smokeAvg > SMOKE_THRESHOLD && smokeRate > RATE_THRESHOLD) {
    // Vuot nguong + tang dot ngot -> dang hut
    smokeDetected = true;
    alertReason = "Khoi tang dot ngot";
  } else if (!digitalRead(MQ2_DO_PIN) && smokeAvg > SMOKE_THRESHOLD * 0.8) {
    // Cam bien digital bao + analog gan nguong
    smokeDetected = true;
    alertReason = "Cam bien DO bao dong";
  }
  
  // 5. Cooldown - tranh spam canh bao
  if (smokeDetected && lastAlertTime > 0 && (now - lastAlertTime) < COOLDOWN_MS) {
    smokeDetected = false; // Bo qua, chua het cooldown
    alertReason = "Cooldown (" + String((COOLDOWN_MS - (now - lastAlertTime)) / 1000) + "s)";
  }
  
  if (smokeDetected) {
    lastAlertTime = now;
  }
  
  // In ra Serial Monitor
  Serial.println("--------------------------");
  Serial.println("Nhiet do:  " + String(temperature) + " C");
  Serial.println("Do am:     " + String(humidity) + " %");
  Serial.println("Khoi raw:  " + String(smokeRaw));
  Serial.println("Khoi bu:   " + String(smokeLevel));
  Serial.println("Khoi TB:   " + String(smokeAvg) + "/4095" + 
    (smokeAvg > SMOKE_THRESHOLD ? " VUOT NGUONG!" : " OK"));
  Serial.println("Toc do:    " + String(smokeRate) + (smokeRate > RATE_THRESHOLD ? " TANG NHANH!" : ""));
  if (alertReason.length() > 0) {
    Serial.println("Ly do:     " + alertReason);
  }
  
  // Canh bao LED khi co khoi
  if (smokeDetected) {
    Serial.println(">>> CANH BAO: " + alertReason + " <<<");
    for (int i = 0; i < 5; i++) {
      digitalWrite(LED_PIN, HIGH);
      delay(100);
      digitalWrite(LED_PIN, LOW);
      delay(100);
    }
  }
  
  sendSensorData(temperature, humidity, smokeAvg, smokeDetected);
}

// ===== KIEM TRA NUT RESET =====
void checkResetButton() {
  if (digitalRead(RESET_BTN_PIN) == LOW) {
    unsigned long pressStart = millis();
    Serial.print("Giu nut BOOT 3 giay de reset...");
    
    while (digitalRead(RESET_BTN_PIN) == LOW) {
      if (millis() - pressStart >= RESET_HOLD_MS) {
        Serial.println("\nRESET CAU HINH!");
        
        // Nhap nhay LED nhanh bao hieu
        for (int i = 0; i < 10; i++) {
          digitalWrite(LED_PIN, !digitalRead(LED_PIN));
          delay(100);
        }
        
        clearConfig();
        delay(500);
        ESP.restart();
      }
      delay(10);
    }
    Serial.println(" Bo.");
  }
}

// ===== SETUP =====
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println();
  Serial.println("========================================");
  Serial.println("  HE THONG PHAT HIEN HUT THUOC");
  Serial.println("  ESP32 + DHT11 + MQ2");
  Serial.println("========================================");
  Serial.println();
  
  // Cau hinh chan
  pinMode(LED_PIN, OUTPUT);
  pinMode(MQ2_DO_PIN, INPUT);
  pinMode(RESET_BTN_PIN, INPUT_PULLUP);
  
  // Khoi dong DHT
  dht.begin();
  Serial.println("DHT11 OK (GPIO" + String(DHTPIN) + ")");
  Serial.println("MQ2 AO OK (GPIO" + String(MQ2_AO_PIN) + ")");
  Serial.println("MQ2 DO OK (GPIO" + String(MQ2_DO_PIN) + ")");
  
  // Setup SSL
  setupSecureClient();
  
  // Doc cau hinh da luu
  bool hasConfig = loadConfig();
  
  if (!hasConfig) {
    Serial.println("Chua co cau hinh! Bat che do cai dat...");
    startSetupMode();
    return;
  }
  
  // Doi MQ2 khoi dong
  Serial.println("Doi MQ2 khoi dong (20 giay)...");
  for (int i = 20; i > 0; i--) {
    Serial.print(String(i) + " ");
    delay(1000);
    digitalWrite(LED_PIN, !digitalRead(LED_PIN));
    checkResetButton(); // Cho phep reset trong luc doi
  }
  Serial.println();
  
  // Ket noi WiFi
  connectSavedWiFi();
  
  // Xac thuc
  if (WiFi.status() == WL_CONNECTED) {
    isAuthenticated = authenticateWithServer();
  }
}

// ===== LOOP =====
void loop() {
  // Kiem tra nut reset
  checkResetButton();
  
  // Kiem tra ket noi WiFi
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Mat WiFi, thu lai...");
    connectSavedWiFi();
    if (WiFi.status() == WL_CONNECTED) {
      isAuthenticated = authenticateWithServer();
    }
    delay(5000);
    return;
  }
  
  // Xac thuc lai neu can
  if (!isAuthenticated) {
    isAuthenticated = authenticateWithServer();
    if (!isAuthenticated) {
      Serial.println("Chua xac thuc, thu lai sau 10s...");
      delay(10000);
      return;
    }
  }
  
  // Gui du lieu theo chu ky
  if (millis() - lastSendTime >= SEND_INTERVAL) {
    lastSendTime = millis();
    readAndSendSensors();
  }
  
  delay(100);
}
