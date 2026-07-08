#include "../../wled00/wled.h"

/*
  A3ds Pairing Usermod for WLED

  Purpose:
  - Adds A3ds-specific pairing and identity endpoints.
  - Keeps WLED core features intact.
  - Allows Kodular + HTML WebView to discover and control WLED through JSON API.

  Custom endpoints:
  - GET /a3ds/info
  - GET /a3ds/pair
  - GET /a3ds/status
  - GET /a3ds/qr

  Main WLED endpoints remain available:
  - GET /json
  - GET/POST /json/state
  - GET /json/info
  - GET /json/eff
  - GET /json/pal
*/

class A3dsPairingUsermod : public Usermod
{
private:
  bool enabled = true;
  bool endpointsRegistered = false;

  String projectName = "A3ds LED Controller";
  String deviceName = "A3ds WLED Device";
  String devicePrefix = "A3DS";
  String firmwareChannel = "A3ds-WLED";

  String jsonEscape(const String &value)
  {
    String out = "";
    for (uint16_t i = 0; i < value.length(); i++)
    {
      char c = value.charAt(i);
      switch (c)
      {
      case '"':
        out += "\\\"";
        break;
      case '\\':
        out += "\\\\";
        break;
      case '\n':
        out += "\\n";
        break;
      case '\r':
        out += "\\r";
        break;
      case '\t':
        out += "\\t";
        break;
      default:
        out += c;
        break;
      }
    }
    return out;
  }

  String compactMac()
  {
    String mac = WiFi.macAddress();
    mac.replace(":", "");
    mac.toUpperCase();
    return mac;
  }

  String buildDeviceId()
  {
    String mac = compactMac();

    if (mac.length() >= 6)
    {
      return devicePrefix + "-" + mac.substring(mac.length() - 6);
    }

    return devicePrefix + "-DEVICE";
  }

  String localBaseUrl()
  {
    IPAddress ip = WiFi.localIP();

    if (ip.toString() == "0.0.0.0")
    {
      ip = WiFi.softAPIP();
    }

    return "http://" + ip.toString();
  }

  String commonPayload()
  {
    String base = localBaseUrl();
    String id = buildDeviceId();

    String json = "{";
    json += "\"type\":\"A3DS_WLED_DEVICE\",";
    json += "\"project\":\"" + jsonEscape(projectName) + "\",";
    json += "\"firmware_channel\":\"" + jsonEscape(firmwareChannel) + "\",";
    json += "\"device_id\":\"" + jsonEscape(id) + "\",";
    json += "\"device_name\":\"" + jsonEscape(deviceName) + "\",";
    json += "\"mac\":\"" + jsonEscape(WiFi.macAddress()) + "\",";
    json += "\"base_url\":\"" + jsonEscape(base) + "\",";
    json += "\"a3ds_info\":\"" + jsonEscape(base + "/a3ds/info") + "\",";
    json += "\"a3ds_pair\":\"" + jsonEscape(base + "/a3ds/pair") + "\",";
    json += "\"a3ds_status\":\"" + jsonEscape(base + "/a3ds/status") + "\",";
    json += "\"a3ds_qr\":\"" + jsonEscape(base + "/a3ds/qr") + "\",";
    json += "\"wled_json\":\"" + jsonEscape(base + "/json") + "\",";
    json += "\"wled_state\":\"" + jsonEscape(base + "/json/state") + "\",";
    json += "\"wled_info\":\"" + jsonEscape(base + "/json/info") + "\",";
    json += "\"wled_effects\":\"" + jsonEscape(base + "/json/eff") + "\",";
    json += "\"wled_palettes\":\"" + jsonEscape(base + "/json/pal") + "\",";
    json += "\"api_mode\":\"WLED_JSON_API\",";
    json += "\"app\":\"Kodular_HTML_WebView\",";
    json += "\"license_note\":\"Based on WLED open-source firmware\"";
    json += "}";

    return json;
  }

  void sendJson(AsyncWebServerRequest *request, const String &json)
  {
    AsyncWebServerResponse *response = request->beginResponse(200, "application/json", json);
    response->addHeader("Cache-Control", "no-store");
    response->addHeader("Access-Control-Allow-Origin", "*");
    response->addHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    response->addHeader("Access-Control-Allow-Headers", "Content-Type");
    request->send(response);
  }

public:
  void setup() override
  {
    if (!enabled || endpointsRegistered)
    {
      return;
    }

    endpointsRegistered = true;

    server.on("/a3ds/info", HTTP_GET, [this](AsyncWebServerRequest *request)
    {
      String json = "{";
      json += "\"ok\":true,";
      json += "\"endpoint\":\"/a3ds/info\",";
      json += "\"project\":\"" + jsonEscape(projectName) + "\",";
      json += "\"device_id\":\"" + jsonEscape(buildDeviceId()) + "\",";
      json += "\"device_name\":\"" + jsonEscape(deviceName) + "\",";
      json += "\"firmware_channel\":\"" + jsonEscape(firmwareChannel) + "\",";
      json += "\"wled_version\":\"" + String(VERSION) + "\",";
      json += "\"base_url\":\"" + jsonEscape(localBaseUrl()) + "\",";
      json += "\"uptime_ms\":" + String(millis()) + ",";
      json += "\"message\":\"A3ds pairing usermod active\"";
      json += "}";

      sendJson(request, json);
    });

    server.on("/a3ds/pair", HTTP_GET, [this](AsyncWebServerRequest *request)
    {
      sendJson(request, commonPayload());
    });

    server.on("/a3ds/qr", HTTP_GET, [this](AsyncWebServerRequest *request)
    {
      sendJson(request, commonPayload());
    });

    server.on("/a3ds/status", HTTP_GET, [this](AsyncWebServerRequest *request)
    {
      String json = "{";
      json += "\"ok\":true,";
      json += "\"endpoint\":\"/a3ds/status\",";
      json += "\"device_id\":\"" + jsonEscape(buildDeviceId()) + "\",";
      json += "\"ip\":\"" + jsonEscape(WiFi.localIP().toString()) + "\",";
      json += "\"ap_ip\":\"" + jsonEscape(WiFi.softAPIP().toString()) + "\",";
      json += "\"mac\":\"" + jsonEscape(WiFi.macAddress()) + "\",";
      json += "\"base_url\":\"" + jsonEscape(localBaseUrl()) + "\",";
      json += "\"uptime_ms\":" + String(millis()) + ",";
      json += "\"connected\":true,";
      json += "\"wled_json_available\":true";
      json += "}";

      sendJson(request, json);
    });
  }

  void loop() override
  {
    // Reserved for future A3ds logic:
    // - pairing token
    // - cloud sync
    // - MQTT status
    // - device group
  }

  void addToJsonInfo(JsonObject &root) override
  {
    JsonObject user = root["u"];

    if (user.isNull())
    {
      user = root.createNestedObject("u");
    }

    JsonArray a3ds = user.createNestedArray("A3ds");
    a3ds.add(projectName);
    a3ds.add(buildDeviceId());
    a3ds.add("Kodular ready");
  }

  void addToJsonState(JsonObject &root) override
  {
    JsonObject a3ds = root.createNestedObject("a3ds");
    a3ds["device_id"] = buildDeviceId();
    a3ds["device_name"] = deviceName;
    a3ds["base_url"] = localBaseUrl();
    a3ds["pairing"] = true;
  }

  void addToConfig(JsonObject &root) override
  {
    JsonObject top = root.createNestedObject("A3ds Pairing");
    top["enabled"] = enabled;
    top["project_name"] = projectName;
    top["device_name"] = deviceName;
    top["device_prefix"] = devicePrefix;
    top["firmware_channel"] = firmwareChannel;
  }

  bool readFromConfig(JsonObject &root) override
  {
    JsonObject top = root["A3ds Pairing"];

    if (top.isNull())
    {
      return true;
    }

    enabled = top["enabled"] | enabled;
    projectName = top["project_name"] | projectName;
    deviceName = top["device_name"] | deviceName;
    devicePrefix = top["device_prefix"] | devicePrefix;
    firmwareChannel = top["firmware_channel"] | firmwareChannel;

    return true;
  }

  uint16_t getId() override
  {
    return 0xA3D5;
  }
};

static A3dsPairingUsermod a3dsPairingUsermod;
REGISTER_USERMOD(a3dsPairingUsermod);