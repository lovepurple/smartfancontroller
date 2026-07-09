#include "WebApi.h"

#include <ArduinoJson.h>
#include <ESP.h>
#include <ESP8266WiFi.h>
#include <Updater.h>

WebApi::WebApi(AppConfig &config, ConfigStore &store, FanController &controller)
    : _server(80), _config(config), _store(store), _controller(controller) {
}

void WebApi::begin(JsonProvider statusProvider, ConfigChangedCallback configChangedCallback) {
  _statusProvider = statusProvider;
  _configChangedCallback = configChangedCallback;

  _server.on("/", HTTP_GET, [this]() { redirect("/api/"); });
  _server.on("/api", HTTP_GET, [this]() { redirect("/api/"); });
  _server.on("/api/", HTTP_GET, [this]() { handleApiIndex(); });
  _server.on("/api/wifi", HTTP_GET, [this]() { handleWifiPage(); });
  _server.on("/api/control", HTTP_GET, [this]() { handleControlPage(); });
  _server.on("/api/reset", HTTP_GET, [this]() { handleResetPage(); });
  _server.on("/api/update", HTTP_GET, [this]() { handleUpdatePage(); });
  _server.on("/api/v1/status", HTTP_GET, [this]() { handleStatus(); });
  _server.on("/api/v1/config", HTTP_GET, [this]() { handleConfigGet(); });
  _server.on("/api/v1/config", HTTP_PUT, [this]() { handleConfigPut(); });
  _server.on("/api/v1/fan", HTTP_POST, [this]() { handleFanPost(); });
  _server.on("/api/v1/wifi/scan", HTTP_GET, [this]() { handleWifiScanGet(); });
  _server.on("/api/v1/wifi", HTTP_POST, [this]() { handleWifiPost(); });
  _server.on("/api/v1/control", HTTP_POST, [this]() { handleControlPost(); });
  _server.on("/api/v1/reset", HTTP_POST, [this]() { handleResetPost(); });
  _server.on("/api/v1/restart", HTTP_POST, [this]() { handleRestartPost(); });
  _server.on("/api/v1/update", HTTP_POST, [this]() { handleUpdatePost(); }, [this]() { handleUpdateUpload(); });
  _server.onNotFound([this]() { sendError(404, "not found"); });
  _server.begin();
}

void WebApi::loop() {
  _server.handleClient();
}

void WebApi::sendHtml(int code, const String &html) {
  _server.sendHeader("Access-Control-Allow-Origin", "*");
  _server.send(code, "text/html; charset=utf-8", html);
}

void WebApi::sendJson(int code, const String &json) {
  _server.sendHeader("Access-Control-Allow-Origin", "*");
  _server.send(code, "application/json", json);
}

void WebApi::sendError(int code, const String &message) {
  StaticJsonDocument<128> doc;
  doc["error"] = message;
  String body;
  serializeJson(doc, body);
  sendJson(code, body);
}

void WebApi::redirect(const String &location) {
  _server.sendHeader("Location", location);
  _server.send(302, "text/plain", "");
}

String WebApi::htmlHeader(const String &title) const {
  String html;
  html.reserve(1800);
  html += F("<!doctype html><html lang=\"zh-CN\"><head><meta charset=\"utf-8\">");
  html += F("<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">");
  html += F("<title>");
  html += escapeHtml(title);
  html += F("</title><style>");
  html += F("body{margin:0;font-family:-apple-system,BlinkMacSystemFont,Segoe UI,sans-serif;background:#f6f7f9;color:#18212f}");
  html += F("main{max-width:760px;margin:0 auto;padding:16px}.top{display:flex;justify-content:space-between;align-items:center;gap:12px}");
  html += F("h1{font-size:24px;margin:10px 0 6px}h2{font-size:18px;margin:22px 0 10px}.muted{color:#667085;font-size:14px}");
  html += F(".nav{display:flex;gap:8px;flex-wrap:wrap;margin:14px 0}.nav a,.btn{display:inline-block;background:#1f6feb;color:#fff;text-decoration:none;border:0;border-radius:6px;padding:10px 12px;font-size:15px}");
  html += F(".btn.secondary{background:#475467}.btn.danger{background:#c3352b}.btn:disabled{background:#98a2b3}");
  html += F(".panel{background:#fff;border:1px solid #d0d5dd;border-radius:8px;padding:14px;margin:12px 0}.row{display:grid;grid-template-columns:130px 1fr;gap:8px;margin:8px 0}");
  html += F("label{font-size:14px;color:#344054}input,select{box-sizing:border-box;width:100%;padding:10px;border:1px solid #cbd5e1;border-radius:6px;font-size:16px;background:#fff}");
  html += F("table{width:100%;border-collapse:collapse;background:#fff}th,td{text-align:left;border-bottom:1px solid #eaecf0;padding:9px 6px;font-size:14px}");
  html += F("code{background:#eef2f6;padding:2px 5px;border-radius:4px}.api a{color:#1f6feb}.ok{color:#067647}.warn{color:#b54708}");
  html += F("@media(max-width:560px){main{padding:12px}.row{grid-template-columns:1fr}.nav a,.btn{width:100%;box-sizing:border-box;text-align:center}}");
  html += F("</style></head><body><main>");
  html += F("<div class=\"top\"><div><h1>");
  html += escapeHtml(title);
  html += F("</h1><div class=\"muted\">SmartFanController ");
  html += escapeHtml(_config.deviceId);
  html += F("</div></div></div>");
  html += F("<div class=\"nav\"><a href=\"/api/\">API</a><a href=\"/api/wifi\">Wi-Fi 配网</a><a href=\"/api/control\">控制参数</a><a href=\"/api/update\">OTA 更新</a><a href=\"/api/reset\">数据重置</a></div>");
  return html;
}

String WebApi::htmlFooter() const {
  return F("</main></body></html>");
}

String WebApi::escapeHtml(const String &value) const {
  String escaped;
  escaped.reserve(value.length());
  for (size_t i = 0; i < value.length(); ++i) {
    const char c = value[i];
    if (c == '&') {
      escaped += F("&amp;");
    } else if (c == '<') {
      escaped += F("&lt;");
    } else if (c == '>') {
      escaped += F("&gt;");
    } else if (c == '"') {
      escaped += F("&quot;");
    } else {
      escaped += c;
    }
  }
  return escaped;
}

String WebApi::checked(bool value) const {
  return value ? F(" checked") : F("");
}

String WebApi::encryptionName(uint8_t encryptionType) const {
  switch (encryptionType) {
    case ENC_TYPE_NONE:
      return F("OPEN");
    case ENC_TYPE_WEP:
      return F("WEP");
    case ENC_TYPE_TKIP:
      return F("WPA");
    case ENC_TYPE_CCMP:
      return F("WPA2");
    case ENC_TYPE_AUTO:
      return F("AUTO");
    default:
      return F("UNKNOWN");
  }
}

void WebApi::handleApiIndex() {
  String html = htmlHeader(F("API 与控制台"));
  html += F("<div class=\"panel\"><h2>当前状态</h2><div id=\"status\" class=\"muted\">正在读取...</div></div>");
  html += F("<div class=\"panel\"><h2>页面入口</h2><table class=\"api\"><tr><th>入口</th><th>用途</th></tr>");
  html += F("<tr><td><a href=\"/api/wifi\">/api/wifi</a></td><td>手机配网，扫描 SSID 并保存密码</td></tr>");
  html += F("<tr><td><a href=\"/api/control\">/api/control</a></td><td>设置自动/手动模式和温控参数</td></tr>");
  html += F("<tr><td><a href=\"/api/update\">/api/update</a></td><td>上传 firmware.bin 进行局域网 OTA 更新</td></tr>");
  html += F("<tr><td><a href=\"/api/reset\">/api/reset</a></td><td>恢复默认配置，用于换网或重新初始化</td></tr>");
  html += F("</table></div>");
  html += F("<div class=\"panel\"><h2>REST API</h2><table class=\"api\"><tr><th>方法</th><th>路径</th><th>说明</th></tr>");
  html += F("<tr><td>GET</td><td><a href=\"/api/v1/status\">/api/v1/status</a></td><td>查看温度、风扇、Wi-Fi、MQTT 状态</td></tr>");
  html += F("<tr><td>GET</td><td><a href=\"/api/v1/config\">/api/v1/config</a></td><td>查看当前配置，不返回密码明文</td></tr>");
  html += F("<tr><td>PUT</td><td><code>/api/v1/config</code></td><td>JSON 更新完整配置</td></tr>");
  html += F("<tr><td>POST</td><td><code>/api/v1/fan</code></td><td>JSON 设置自动/手动风扇模式</td></tr>");
  html += F("<tr><td>GET</td><td><a href=\"/api/v1/wifi/scan\">/api/v1/wifi/scan</a></td><td>扫描附近 Wi-Fi</td></tr>");
  html += F("<tr><td>POST</td><td><code>/api/v1/wifi</code></td><td>表单保存 Wi-Fi 配置</td></tr>");
  html += F("<tr><td>POST</td><td><code>/api/v1/control</code></td><td>表单保存控制参数</td></tr>");
  html += F("<tr><td>POST</td><td><code>/api/v1/reset</code></td><td>恢复默认配置</td></tr>");
  html += F("<tr><td>POST</td><td><code>/api/v1/restart</code></td><td>重启设备</td></tr>");
  html += F("<tr><td>POST</td><td><code>/api/v1/update</code></td><td>multipart/form-data 上传固件并重启</td></tr>");
  html += F("</table></div>");
  html += F("<script>fetch('/api/v1/status').then(r=>r.json()).then(s=>{document.getElementById('status').innerHTML='温度: '+(s.temperatureC===null?'无传感器':s.temperatureC+' C')+'<br>风扇: '+s.fanDuty+'% / '+s.mode+'<br>地址: '+s.wifi.ip+'<br>Wi-Fi: '+s.wifi.ssid;}).catch(()=>document.getElementById('status').textContent='读取失败');</script>");
  html += htmlFooter();
  sendHtml(200, html);
}

void WebApi::handleWifiPage() {
  String html = htmlHeader(F("Wi-Fi 配网"));
  html += F("<div class=\"panel\"><p class=\"muted\">点击“扫描 Wi-Fi”，选择 SSID，输入密码后保存。保存后请点重启，设备会连接新的 Wi-Fi。</p>");
  html += F("<button class=\"btn secondary\" id=\"scanBtn\" onclick=\"scanWifi()\">扫描 Wi-Fi</button><div id=\"scan\" style=\"margin-top:10px\"></div></div>");
  html += F("<form class=\"panel\" method=\"post\" action=\"/api/v1/wifi\"><h2>保存 Wi-Fi</h2>");
  html += F("<div class=\"row\"><label for=\"ssid\">SSID</label><input id=\"ssid\" name=\"ssid\" required value=\"");
  html += escapeHtml(_config.wifi.ssid);
  html += F("\"></div><div class=\"row\"><label for=\"password\">密码</label><input id=\"password\" name=\"password\" type=\"password\" placeholder=\"开放网络可留空\"></div>");
  html += F("<div class=\"row\"><label for=\"timeout\">连接超时 ms</label><input id=\"timeout\" name=\"connectTimeoutMs\" type=\"number\" min=\"3000\" max=\"60000\" value=\"");
  html += String(_config.wifi.connectTimeoutMs);
  html += F("\"></div><button class=\"btn\" type=\"submit\">保存 Wi-Fi 配置</button></form>");
  html += F("<form class=\"panel\" method=\"post\" action=\"/api/v1/restart\"><h2>重启并连接</h2><p class=\"muted\">保存配置后重启。若连接失败，设备会重新开启 SmartFan AP。</p><button class=\"btn\" type=\"submit\">重启设备</button></form>");
  html += F("<script>function esc(s){return String(s).replace(/[&<>\\\"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','\\\"':'&quot;'}[c]));}function pick(s){document.getElementById('ssid').value=s;document.getElementById('password').focus();}function scanWifi(){let b=document.getElementById('scanBtn'),d=document.getElementById('scan');b.disabled=true;d.textContent='扫描中...';fetch('/api/v1/wifi/scan').then(r=>r.json()).then(j=>{let h='<table><tr><th>SSID</th><th>信号</th><th>加密</th><th></th></tr>';j.networks.forEach(n=>{h+='<tr><td>'+esc(n.ssid)+'</td><td>'+n.rssi+'</td><td>'+n.encryption+'</td><td><button class=\"btn secondary\" onclick=\"pick(\\''+String(n.ssid).replace(/['\\\\]/g,'\\\\$&')+'\\')\" type=\"button\">选择</button></td></tr>';});d.innerHTML=h+'</table>';}).catch(()=>d.textContent='扫描失败').finally(()=>b.disabled=false);}</script>");
  html += htmlFooter();
  sendHtml(200, html);
}

void WebApi::handleControlPage() {
  String html = htmlHeader(F("控制参数"));
  html += F("<div class=\"panel\"><h2>当前状态</h2><div id=\"status\" class=\"muted\">正在读取...</div></div>");
  html += F("<form class=\"panel\" method=\"post\" action=\"/api/v1/control\"><h2>风扇控制</h2>");
  html += F("<div class=\"row\"><label for=\"mode\">模式</label><select id=\"mode\" name=\"mode\"><option value=\"auto\"");
  html += _config.control.mode == "auto" ? F(" selected") : F("");
  html += F(">自动</option><option value=\"manual\"");
  html += _config.control.mode == "manual" ? F(" selected") : F("");
  html += F(">手动</option></select></div>");
  html += F("<div class=\"row\"><label for=\"manualDuty\">手动占空比 %</label><input id=\"manualDuty\" name=\"manualDuty\" type=\"number\" min=\"0\" max=\"100\" value=\"");
  html += String(_config.control.manualDuty);
  html += F("\"></div><div class=\"row\"><label for=\"minTempC\">最低温度 C</label><input id=\"minTempC\" name=\"minTempC\" type=\"number\" step=\"0.1\" value=\"");
  html += String(_config.control.minTempC, 1);
  html += F("\"></div><div class=\"row\"><label for=\"maxTempC\">最高温度 C</label><input id=\"maxTempC\" name=\"maxTempC\" type=\"number\" step=\"0.1\" value=\"");
  html += String(_config.control.maxTempC, 1);
  html += F("\"></div><div class=\"row\"><label for=\"minDuty\">最低占空比 %</label><input id=\"minDuty\" name=\"minDuty\" type=\"number\" min=\"0\" max=\"100\" value=\"");
  html += String(_config.control.minDuty);
  html += F("\"></div><div class=\"row\"><label for=\"maxDuty\">最高占空比 %</label><input id=\"maxDuty\" name=\"maxDuty\" type=\"number\" min=\"0\" max=\"100\" value=\"");
  html += String(_config.control.maxDuty);
  html += F("\"></div><div class=\"row\"><label for=\"sensorFailDuty\">传感器失败占空比 %</label><input id=\"sensorFailDuty\" name=\"sensorFailDuty\" type=\"number\" min=\"0\" max=\"100\" value=\"");
  html += String(_config.control.sensorFailDuty);
  html += F("\"></div><div class=\"row\"><label for=\"sensorIntervalMs\">温度读取间隔 ms</label><input id=\"sensorIntervalMs\" name=\"sensorIntervalMs\" type=\"number\" min=\"500\" max=\"60000\" value=\"");
  html += String(_config.control.sensorIntervalMs);
  html += F("\"></div><button class=\"btn\" type=\"submit\">保存控制参数</button></form>");
  html += F("<script>fetch('/api/v1/status').then(r=>r.json()).then(s=>{document.getElementById('status').innerHTML='温度: '+(s.temperatureC===null?'无传感器':s.temperatureC+' C')+'<br>风扇占空比: '+s.fanDuty+'%<br>模式: '+s.mode;});</script>");
  html += htmlFooter();
  sendHtml(200, html);
}

void WebApi::handleResetPage() {
  String html = htmlHeader(F("数据重置"));
  html += F("<div class=\"panel\"><h2>恢复默认配置</h2><p>这会清除已保存的 Wi-Fi、MQTT 和控制参数。重启后如果没有 Wi-Fi 配置，设备会重新开启 SmartFan AP。</p>");
  html += F("<p class=\"muted\">用于换网、密码填错或需要重新初始化配置的场景。</p>");
  html += F("<form method=\"post\" action=\"/api/v1/reset\" onsubmit=\"return confirm('确定要恢复默认配置吗？');\"><button class=\"btn danger\" type=\"submit\">恢复默认配置</button></form></div>");
  html += htmlFooter();
  sendHtml(200, html);
}

void WebApi::handleUpdatePage() {
  String html = htmlHeader(F("OTA 更新"));
  html += F("<div class=\"panel\"><h2>上传固件</h2>");
  html += F("<p class=\"muted\">只上传 PlatformIO 构建出的 <code>firmware/.pio/build/esp01_1m/firmware.bin</code>。上传成功后设备会自动重启。</p>");
  html += F("<form method=\"post\" action=\"/api/v1/update\" enctype=\"multipart/form-data\" onsubmit=\"document.getElementById('uploadBtn').disabled=true;document.getElementById('uploadBtn').textContent='上传中...';\">");
  html += F("<div class=\"row\"><label for=\"firmware\">固件文件</label><input id=\"firmware\" name=\"firmware\" type=\"file\" accept=\".bin,application/octet-stream\" required></div>");
  html += F("<button id=\"uploadBtn\" class=\"btn\" type=\"submit\">上传并更新</button></form></div>");
  html += F("<div class=\"panel\"><h2>注意</h2><p class=\"muted\">OTA 写入期间不要断电，不要刷新页面。1MB ESP-01 空间有限，如果固件过大，上传会失败，需要继续使用 USB-TTL 烧录。</p></div>");
  html += htmlFooter();
  sendHtml(200, html);
}

void WebApi::handleStatus() {
  sendJson(200, _statusProvider ? _statusProvider() : "{}");
}

void WebApi::handleConfigGet() {
  sendJson(200, _store.toJson(_config, false));
}

void WebApi::handleConfigPut() {
  const String body = _server.arg("plain");
  String error;
  if (!_store.updateFromJson(_config, body, error)) {
    sendError(400, error.length() > 0 ? error : "failed to save config");
    return;
  }

  _controller.applyConfig();
  if (_configChangedCallback) {
    _configChangedCallback();
  }
  sendJson(200, _store.toJson(_config, false));
}

void WebApi::handleFanPost() {
  StaticJsonDocument<256> doc;
  const DeserializationError error = deserializeJson(doc, _server.arg("plain"));
  if (error) {
    sendError(400, error.c_str());
    return;
  }

  const String mode = doc["mode"] | "";
  if (mode == "manual") {
    _controller.setManual(doc["duty"] | _config.control.manualDuty);
  } else if (mode == "auto") {
    _controller.setAuto();
  } else {
    sendError(400, "mode must be auto or manual");
    return;
  }

  _store.save(_config);
  sendJson(200, _statusProvider ? _statusProvider() : "{}");
}

void WebApi::handleWifiScanGet() {
  if (WiFi.getMode() == WIFI_AP) {
    WiFi.mode(WIFI_AP_STA);
  }

  const int count = WiFi.scanNetworks(false, true);
  StaticJsonDocument<2048> doc;
  JsonArray networks = doc.createNestedArray("networks");
  for (int i = 0; i < count && i < 20; ++i) {
    JsonObject network = networks.createNestedObject();
    network["ssid"] = WiFi.SSID(i);
    network["rssi"] = WiFi.RSSI(i);
    network["encryption"] = encryptionName(WiFi.encryptionType(i));
  }
  WiFi.scanDelete();

  String body;
  serializeJson(doc, body);
  sendJson(200, body);
}

void WebApi::handleWifiPost() {
  const String ssid = _server.arg("ssid");
  if (ssid.length() == 0) {
    sendError(400, "ssid is required");
    return;
  }

  _config.wifi.ssid = ssid;
  _config.wifi.password = _server.arg("password");
  if (_server.hasArg("connectTimeoutMs")) {
    _config.wifi.connectTimeoutMs = _server.arg("connectTimeoutMs").toInt();
    if (_config.wifi.connectTimeoutMs < 3000) {
      _config.wifi.connectTimeoutMs = 3000;
    }
  }

  if (!_store.save(_config)) {
    sendError(500, "failed to save wifi config");
    return;
  }

  String html = htmlHeader(F("Wi-Fi 已保存"));
  html += F("<div class=\"panel\"><h2>已保存</h2><p>SSID 已保存为 <code>");
  html += escapeHtml(_config.wifi.ssid);
  html += F("</code>。</p><p class=\"muted\">点击下面按钮重启，设备会尝试连接该 Wi-Fi。连接失败时会回到 SmartFan AP。</p>");
  html += F("<form method=\"post\" action=\"/api/v1/restart\"><button class=\"btn\" type=\"submit\">现在重启</button></form></div>");
  html += htmlFooter();
  sendHtml(200, html);
}

void WebApi::handleControlPost() {
  _config.control.mode = _server.arg("mode") == "manual" ? "manual" : "auto";
  _config.control.manualDuty = _server.arg("manualDuty").toInt();
  _config.control.minTempC = _server.arg("minTempC").toFloat();
  _config.control.maxTempC = _server.arg("maxTempC").toFloat();
  _config.control.minDuty = _server.arg("minDuty").toInt();
  _config.control.maxDuty = _server.arg("maxDuty").toInt();
  _config.control.sensorFailDuty = _server.arg("sensorFailDuty").toInt();
  _config.control.sensorIntervalMs = _server.arg("sensorIntervalMs").toInt();
  if (_config.control.sensorIntervalMs < 500) {
    _config.control.sensorIntervalMs = 500;
  }

  _controller.applyConfig();
  if (!_store.save(_config)) {
    sendError(500, "failed to save control config");
    return;
  }

  redirect("/api/control");
}

void WebApi::handleResetPost() {
  if (!_store.reset(_config)) {
    sendError(500, "failed to reset config");
    return;
  }
  _controller.applyConfig();

  String html = htmlHeader(F("已恢复默认配置"));
  html += F("<div class=\"panel\"><h2>已恢复默认配置</h2><p>配置已重置。重启后设备会重新进入首次配网流程。</p>");
  html += F("<form method=\"post\" action=\"/api/v1/restart\"><button class=\"btn\" type=\"submit\">现在重启</button></form></div>");
  html += htmlFooter();
  sendHtml(200, html);
}

void WebApi::handleRestartPost() {
  if (_server.header("Accept").indexOf("text/html") >= 0) {
    sendHtml(200, F("<!doctype html><html lang=\"zh-CN\"><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width,initial-scale=1\"><body><p>设备正在重启...</p></body></html>"));
  } else {
    sendJson(200, "{\"ok\":true,\"restarting\":true}");
  }
  delay(250);
  ESP.restart();
}

void WebApi::handleUpdatePost() {
  if (_updateOk) {
    sendHtml(200, F("<!doctype html><html lang=\"zh-CN\"><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width,initial-scale=1\"><body><p>固件更新成功，设备正在重启...</p></body></html>"));
    delay(500);
    ESP.restart();
    return;
  }

  String html = htmlHeader(F("OTA 更新失败"));
  html += F("<div class=\"panel\"><h2>更新失败</h2><p>");
  html += escapeHtml(_updateError.length() > 0 ? _updateError : F("固件写入失败"));
  html += F("</p><p class=\"muted\">请确认上传的是当前环境构建出的 firmware.bin，并检查固件大小是否超过 OTA 可用空间。</p>");
  html += F("<a class=\"btn secondary\" href=\"/api/update\">返回 OTA 更新</a></div>");
  html += htmlFooter();
  sendHtml(500, html);
}

void WebApi::handleUpdateUpload() {
  HTTPUpload &upload = _server.upload();

  if (upload.status == UPLOAD_FILE_START) {
    _updateOk = false;
    _updateError = "";

    const uint32_t maxSketchSpace = (ESP.getFreeSketchSpace() - 0x1000) & 0xFFFFF000;
    if (!Update.begin(maxSketchSpace)) {
      _updateError = F("无法开始 OTA，flash 空间不足或 Update 初始化失败");
      Update.printError(Serial);
      return;
    }

    Serial.print(F("OTA update start: "));
    Serial.println(upload.filename);
    return;
  }

  if (upload.status == UPLOAD_FILE_WRITE) {
    if (_updateError.length() > 0) {
      return;
    }

    if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
      _updateError = F("固件数据写入失败");
      Update.printError(Serial);
    }
    return;
  }

  if (upload.status == UPLOAD_FILE_END) {
    if (_updateError.length() > 0) {
      return;
    }

    if (!Update.end(true)) {
      _updateError = F("固件校验或结束写入失败");
      Update.printError(Serial);
      return;
    }

    _updateOk = true;
    Serial.print(F("OTA update complete, size="));
    Serial.println(upload.totalSize);
    return;
  }

  if (upload.status == UPLOAD_FILE_ABORTED) {
    _updateError = F("上传被中断");
    Serial.println(F("OTA update aborted"));
  }
}
