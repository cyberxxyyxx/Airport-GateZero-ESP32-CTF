#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <WiFiUdp.h>
#include <LittleFS.h>
#include <SHA2Builder.h>
#include <ArduinoJson.h>
#include <Preferences.h>

// ============================================================
// AEROPORT HAPPYLAND CTF - ESP32-WROOM-32
// Access Point offline. Pagini HTML/CSS/TXT servite din LittleFS.
// ============================================================

// Wi-Fi
const char* AP_SSID = "Zmlyc3RmbGFnRVNQMzI=";
const char* AP_PASSWORD = "firstflagESP32";

// CTF accounts
const char* CTF3_USERNAME = "airport.admin";
const char* CTF3_PASSWORD = "poloPassat2024";

const char* ADMIN_USERNAME = "admin@cyberesp32.ctf";
const char* ADMIN_PASSWORD = "ctfxxcongrats";

// CTF09 MFA and CTF10 final Wi-Fi network.
const char* FINAL_MFA_USERNAME = "superadmin";
const char* FINAL_MFA_PASSWORD = "hackingesp32ctf";
const char* FINAL_AP_SSID = "ESP32-CTF-Airport-GateZero";
const char* FINAL_AP_PASSWORD = "lovecyber2038";
Preferences ctfPreferences;
bool finalMissionMode = false;

// LittleFS files
const char* RECORDS_FILE = "/registrations.csv";
const char* EVENTS_FILE = "/events.log";

// UDP heartbeat
const uint32_t HEARTBEAT_INTERVAL_MS = 60000;
const uint16_t HEARTBEAT_PORT = 5001;

IPAddress apIP(192, 168, 4, 1);
IPAddress apMask(255, 255, 255, 0);
IPAddress heartbeatDestination(192, 168, 4, 255);

DNSServer dnsServer;
WebServer server(80);
WiFiUDP udp;

bool fsReady = false;
String adminToken;

// Small in-memory session table for the isolated passenger demo.
struct PassengerSession {
  String token;
  String email;
  uint32_t lastSeen;
  bool active;
};
const uint8_t MAX_PASSENGER_SESSIONS = 6;
PassengerSession passengerSessions[MAX_PASSENGER_SESSIONS];

uint32_t lastHeartbeat = 0;
uint32_t heartbeatCount = 0;

// ------------------------------------------------------------
// SHA-256
// Uses ESP32 Arduino core's SHA2Builder library.
// ------------------------------------------------------------
String sha256Hex(const String& value) {
  SHA256Builder sha256;
  sha256.begin();
  sha256.add(value.c_str());
  sha256.calculate();
  return sha256.toString();
}

// ------------------------------------------------------------
// MIME type for files stored in LittleFS
// ------------------------------------------------------------
String contentType(const String& path) {
  if (path.endsWith(".html")) return "text/html; charset=utf-8";
  if (path.endsWith(".css"))  return "text/css; charset=utf-8";
  if (path.endsWith(".js"))   return "application/javascript";
  if (path.endsWith(".txt") || path.endsWith(".log")) return "text/plain; charset=utf-8";
  if (path.endsWith(".jpg") || path.endsWith(".jpeg")) return "image/jpeg";
  if (path.endsWith(".png"))  return "image/png";
  return "application/octet-stream";
}

// ------------------------------------------------------------
// Serve one file from LittleFS
// ------------------------------------------------------------
void sendFile(const String& path) {
  if (!fsReady) {
    server.send(503, "text/plain", "LittleFS unavailable. Upload the data folder.");
    return;
  }

  if (path.indexOf("..") >= 0) {
    server.send(400, "text/plain", "Bad path");
    return;
  }

  File file = LittleFS.open(path, FILE_READ);

  if (!file || file.isDirectory()) {
    if (file) file.close();
    server.send(404, "text/plain", "Not found");
    return;
  }

  server.streamFile(file, contentType(path));
  file.close();
}

// ------------------------------------------------------------
// Local event log
// ------------------------------------------------------------
void logEvent(const String& eventName, const String& detail) {
  if (!fsReady) return;

  File file = LittleFS.open(EVENTS_FILE, FILE_APPEND);
  if (file) {
    file.printf("%lu,%s,%s\n",
                (unsigned long)millis(),
                eventName.c_str(),
                detail.c_str());
    file.close();
  }
}

// ------------------------------------------------------------
// Passenger account lookup is implemented immediately below.
bool findPassengerHash(const String& email, String& storedHash);

// Create the predefined demo accounts if they are missing.
// Passwords are stored as SHA-256 hashes, not plaintext.
// ------------------------------------------------------------
void seedRecords() {
  if (!fsReady) return;

  // Create the file if missing, then ensure the five fixed demo accounts exist.
  if (!LittleFS.exists(RECORDS_FILE)) {
    File file = LittleFS.open(RECORDS_FILE, FILE_WRITE);
    if (!file) return;
    file.println("email,password_sha256");
    file.printf("%s,%s\n", ADMIN_USERNAME, sha256Hex(ADMIN_PASSWORD).c_str());
    file.close();
  }

  const char* emails[] = {
    "john@cyberdemo.ctf",
    "david@cyberdemo.ctf",
    "sarah@cyberdemo.ctf",
    "michael@cyberdemo.ctf",
    "emma@cyberdemo.ctf"
  };
  const char* passwords[] = {
    "John2026!", "David2026!", "Sarah2026!", "Michael2026!", "Emma2026!"
  };

  for (int i = 0; i < 5; i++) {
    String existing;
    if (!findPassengerHash(emails[i], existing)) {
      File file = LittleFS.open(RECORDS_FILE, FILE_APPEND);
      if (file) {
        file.printf("%s,%s\n", emails[i], sha256Hex(passwords[i]).c_str());
        file.close();
      }
    }
  }
}

// ------------------------------------------------------------
// Check Admin session cookie
// ------------------------------------------------------------
bool adminOK() {
  String cookie = server.header("Cookie");

  return adminToken.length() > 0 &&
         cookie.indexOf("AH_SESSION=" + adminToken) >= 0;
}

// ------------------------------------------------------------
// Passenger account lookup and session helpers
// ------------------------------------------------------------
bool findPassengerHash(const String& email, String& storedHash) {
  if (!fsReady) return false;

  File file = LittleFS.open(RECORDS_FILE, FILE_READ);
  if (!file) return false;

  bool firstLine = true;
  bool found = false;

  while (file.available()) {
    String line = file.readStringUntil('\n');
    line.trim();
    if (line.length() == 0) continue;

    if (firstLine) {
      firstLine = false;
      continue;
    }

    int comma = line.indexOf(',');
    if (comma < 0) continue;

    String recordEmail = line.substring(0, comma);
    String recordHash = line.substring(comma + 1);
    recordEmail.trim();
    recordEmail.toLowerCase();
    recordHash.trim();

    // Admin credentials are deliberately not accepted by Passenger Login.
    if (recordEmail == email && recordEmail != ADMIN_USERNAME) {
      storedHash = recordHash;
      found = true;
      break;
    }
  }

  file.close();
  return found;
}

bool passengerEmailExists(const String& email) {
  String ignored;
  return findPassengerHash(email, ignored);
}

String makeSessionToken() {
  String token;
  for (uint8_t i = 0; i < 4; i++) {
    token += String((uint32_t)esp_random(), HEX);
  }
  return token;
}

int passengerSessionIndex() {
  String cookie = server.header("Cookie");
  int marker = cookie.indexOf("PH_SESSION=");
  if (marker < 0) return -1;

  int start = marker + 11;
  int end = cookie.indexOf(';', start);
  if (end < 0) end = cookie.length();
  String token = cookie.substring(start, end);
  token.trim();
  if (token.length() == 0) return -1;

  uint32_t now = millis();
  for (uint8_t i = 0; i < MAX_PASSENGER_SESSIONS; i++) {
    if (passengerSessions[i].active &&
        passengerSessions[i].token == token) {
      // Expire idle sessions after 30 minutes.
      if ((uint32_t)(now - passengerSessions[i].lastSeen) > 1800000UL) {
        passengerSessions[i].active = false;
        passengerSessions[i].token = "";
        passengerSessions[i].email = "";
        return -1;
      }
      passengerSessions[i].lastSeen = now;
      return i;
    }
  }
  return -1;
}

bool passengerOK() {
  return passengerSessionIndex() >= 0;
}

bool requirePassengerApi() {
  if (passengerOK()) return true;
  server.send(401, "application/json",
    "{\"ok\":false,\"message\":\"Registration required.\"}");
  return false;
}

String currentPassengerEmail() {
  int index = passengerSessionIndex();
  if (index < 0) return "";
  return passengerSessions[index].email;
}

void createPassengerSession(const String& email) {
  int slot = -1;
  for (uint8_t i = 0; i < MAX_PASSENGER_SESSIONS; i++) {
    if (!passengerSessions[i].active) {
      slot = i;
      break;
    }
  }
  if (slot < 0) {
    // Recycle the oldest session when the small demo table is full.
    uint32_t oldestAge = 0;
    for (uint8_t i = 0; i < MAX_PASSENGER_SESSIONS; i++) {
      uint32_t age = millis() - passengerSessions[i].lastSeen;
      if (slot < 0 || age > oldestAge) {
        slot = i;
        oldestAge = age;
      }
    }
  }

  passengerSessions[slot].token = makeSessionToken();
  passengerSessions[slot].email = email;
  passengerSessions[slot].lastSeen = millis();
  passengerSessions[slot].active = true;

  server.sendHeader(
    "Set-Cookie",
    "PH_SESSION=" + passengerSessions[slot].token +
    "; HttpOnly; SameSite=Lax; Path=/; Max-Age=1800"
  );
}

void clearPassengerSession() {
  int index = passengerSessionIndex();
  if (index >= 0) {
    passengerSessions[index].active = false;
    passengerSessions[index].token = "";
    passengerSessions[index].email = "";
  }
  server.sendHeader(
    "Set-Cookie",
    "PH_SESSION=; Max-Age=0; Path=/; HttpOnly; SameSite=Lax"
  );
}

// ------------------------------------------------------------
// Passenger registration
// POST /api/register
// ------------------------------------------------------------
void registerPassenger() {
  String email = server.arg("email");
  String password = server.arg("password");
  String consent = server.arg("consent");

  email.trim();
  email.toLowerCase();
  if (email.indexOf('@') < 0 && email.length() > 0) email += "@cyberdemo.ctf";

  if (!fsReady) {
    server.send(503, "text/plain", "Registration storage unavailable.");
    return;
  }

  if (!email.endsWith("@cyberdemo.ctf") ||
      password.length() < 8 ||
      password.length() > 64 ||
      consent != "yes") {
    server.send(400, "text/plain",
                "Use a fictional @cyberdemo.ctf email, password 8-64 chars and consent.");
    return;
  }

  if (passengerEmailExists(email)) {
    password = "";
    server.send(409, "text/plain", "This demo email is already registered. Use Passenger Login.");
    return;
  }

  File file = LittleFS.open(RECORDS_FILE, FILE_APPEND);

  if (!file) {
    password = "";
    server.send(500, "text/plain", "Could not save registration.");
    return;
  }

  file.printf("%s,%s\n",
              email.c_str(),
              sha256Hex(password).c_str());
  file.close();

  password = "";

  logEvent("PARTICIPANT_REGISTERED", email);

  // Registration is also the participant's login: issue a session cookie.
  createPassengerSession(email);

  server.sendHeader("Location", "/dashboard", true);
  server.send(303, "text/plain", "Registered");
}

// ------------------------------------------------------------
// Passenger authentication API
// POST /api/passenger/login
// ------------------------------------------------------------
void passengerLogin() {
  String email = server.arg("email");
  String password = server.arg("password");
  email.trim();
  email.toLowerCase();
  // The login form accepts the short passenger username (e.g. john).
  if (email.indexOf('@') < 0 && email.length() > 0) email += "@cyberdemo.ctf";

  if (!fsReady) {
    server.send(503, "application/json",
      "{\"ok\":false,\"message\":\"Passenger storage unavailable.\"}");
    return;
  }

  if (!email.endsWith("@cyberdemo.ctf") ||
      password.length() < 1 || password.length() > 64) {
    logEvent("PASSENGER_LOGIN_FAILED", email);
    server.send(400, "application/json",
      "{\"ok\":false,\"message\":\"Invalid demo credentials format.\"}");
    return;
  }

  String storedHash;
  bool found = findPassengerHash(email, storedHash);
  String submittedHash = sha256Hex(password);
  password = "";

  if (!found || storedHash != submittedHash) {
    logEvent("PASSENGER_LOGIN_FAILED", email);
    server.send(401, "application/json",
      "{\"ok\":false,\"message\":\"Email or password is incorrect.\"}");
    return;
  }

  createPassengerSession(email);
  logEvent("PASSENGER_LOGIN_SUCCESS", email);
  server.send(200, "application/json",
    "{\"ok\":true,\"message\":\"Passenger authenticated.\"}");
}

// Forward declaration: passengerMe() uses this helper before its definition.
bool loadJsonFile(const char* path, JsonDocument& doc);

// GET /api/passenger/me
extern const char* PASSENGERS_DB;

void passengerMe() {
  String email = currentPassengerEmail();
  if (email.length() == 0) {
    server.send(401, "application/json",
      "{\"ok\":false,\"message\":\"Passenger login required.\"}");
    return;
  }

  DynamicJsonDocument db(8192);
  if (!loadJsonFile(PASSENGERS_DB, db)) {
    server.send(500, "application/json", "{\"error\":\"database_read_failed\"}");
    return;
  }
  for (JsonObject p : db["passengers"].as<JsonArray>()) {
    if (String((const char*)(p["email"] | "")) == email) {
      String passengerJson;
      serializeJson(p, passengerJson);
      server.send(200, "application/json",
        "{\"ok\":true,\"passenger\":" + passengerJson + "}");
      return;
    }
  }
  server.send(404, "application/json", "{\"ok\":false,\"message\":\"Passenger profile not found.\"}");
}

// POST /api/passenger/logout
void passengerLogout() {
  String email = currentPassengerEmail();
  if (email.length() > 0) logEvent("PASSENGER_LOGOUT", email);
  clearPassengerSession();
  server.send(200, "application/json",
    "{\"ok\":true,\"message\":\"Passenger logged out.\"}");
}

// ------------------------------------------------------------
// CTF 3 login endpoint
// POST /registration
// ------------------------------------------------------------
void ctf3Login() {
  String username = server.arg("username");
  String password = server.arg("password");

  if (username == CTF3_USERNAME && password == CTF3_PASSWORD) {
    logEvent("CTF3_LOGIN_SUCCESS", username);

    server.sendHeader("Location", "/ctf3-complete", true);
    server.send(303, "text/plain", "Access granted");
    return;
  }

  logEvent("CTF3_LOGIN_FAILED", username);

  server.send(200, "text/html; charset=utf-8",
              "<!doctype html><html><body>"
              "<h2>Authentication failed</h2>"
              "<a href='/registration'>Try again</a>"
              "</body></html>");
}

// ------------------------------------------------------------
// Admin login
// POST /admin/login
// ------------------------------------------------------------
void adminLogin() {
  String username = server.arg("username");
  String password = server.arg("password");

  if (username == ADMIN_USERNAME && password == ADMIN_PASSWORD) {
    adminToken = String((uint32_t)esp_random(), HEX) +
                 String((uint32_t)esp_random(), HEX);

    logEvent("ADMIN_LOGIN_SUCCESS", username);

    server.sendHeader(
      "Set-Cookie",
      "AH_SESSION=" + adminToken + "; HttpOnly; SameSite=Lax; Path=/"
    );

    server.sendHeader("Location", "/admin/dashboard", true);
    server.send(303, "text/plain", "Authenticated");
    return;
  }

  logEvent("ADMIN_LOGIN_FAILED", username);

  server.send(401, "text/plain",
              "Authentication failed. Investigate Registration Records.");
}

// ------------------------------------------------------------
// Registration records - hash evidence for CTF 5
// GET /registration/records
// ------------------------------------------------------------
void registrationRecords() {
  if (!fsReady) {
    server.send(503, "text/plain", "LittleFS unavailable.");
    return;
  }

  File file = LittleFS.open(RECORDS_FILE, FILE_READ);

  if (!file) {
    server.send(404, "text/plain", "Database not found");
    return;
  }

  String html =
    "<!doctype html><html><head>"
    "<meta charset='utf-8'>"
    "<meta name='viewport' content='width=device-width,initial-scale=1'>"
    "<link rel='stylesheet' href='/style.css'>"
    "<title>Registration Records</title></head><body>"
    "<main class='wrap'><h1>Registration Records</h1>"
    "<p>CTF 5 evidence: password SHA-256 hashes.</p>"
    "<div class='tablewrap'><table>"
    "<tr><th>Email</th><th>Password SHA-256</th></tr>";

  bool firstLine = true;

  while (file.available()) {
    String line = file.readStringUntil('\n');
    line.trim();

    if (line.length() == 0) continue;

    if (firstLine) {
      firstLine = false;
      continue;
    }

    int comma = line.indexOf(',');
    if (comma < 0) continue;

    html += "<tr><td>";
    html += line.substring(0, comma);
    html += "</td><td class='hash'>";
    html += line.substring(comma + 1);
    html += "</td></tr>";
  }

  file.close();

  html +=
    "</table></div>"
    "<p>Recover the first record offline, then return to "
    "<a href='/admin'>/admin</a>.</p>"
    "</main></body></html>";

  server.send(200, "text/html; charset=utf-8", html);
}

// ------------------------------------------------------------
// CTF13 JSON database stored privately in LittleFS (not web-served).
// Requires ArduinoJson 7.x.
// ------------------------------------------------------------
const char* PASSENGERS_DB = "/private/passengers.json";
const char* FLIGHTS_DB = "/private/flights.json";
const char* MANIFESTS_DB = "/private/manifests.json";
const char* PAYMENT_METHODS_DB = "/private/passenger_payments.json";
const char* TRANSACTIONS_DB = "/private/transactions.json";
const char* TICKETS_DB = "/private/tickets.json";
const char* CTF_PROGRESS_DB = "/private/ctf_progress.json";

bool writeDefaultFile(const char* path, const char* content) {
  if (LittleFS.exists(path)) return true;
  File f = LittleFS.open(path, FILE_WRITE);
  if (!f) return false;
  size_t n = f.print(content);
  f.close();
  return n > 0;
}

bool initCTFDatabase() {
  if (!fsReady) return false;
  if (!LittleFS.exists("/private")) LittleFS.mkdir("/private");
  bool a = writeDefaultFile(PASSENGERS_DB,
    R"json({"passengers":[{"id":1001,"name":"Andrei Popescu","username":"john","email":"john@cyberdemo.ctf","date_of_birth":"1992-03-14","nationality":"Romanian","residence":"Arad, Romania","passport_ref":"DEMO-RO-1001","flight":"HL102"},{"id":1002,"name":"Lukas Schneider","username":"david","email":"david@cyberdemo.ctf","date_of_birth":"1988-11-02","nationality":"German","residence":"Munich, Germany","passport_ref":"DEMO-DE-1002","flight":"HL205"},{"id":9143,"name":"Camille Laurent","username":"sarah","email":"sarah@cyberdemo.ctf","date_of_birth":"1995-06-27","nationality":"French","residence":"Lyon, France","passport_ref":"DEMO-FR-1003","flight":"HL310"},{"id":1004,"name":"Oliver Thompson","username":"michael","email":"michael@cyberdemo.ctf","date_of_birth":"1990-01-19","nationality":"British","residence":"London, United Kingdom","passport_ref":"DEMO-UK-1004","flight":"HL404"},{"id":1005,"name":"Matteo Rossi","username":"emma","email":"emma@cyberdemo.ctf","date_of_birth":"1998-09-08","nationality":"Italian","residence":"Milan, Italy","passport_ref":"DEMO-IT-1005","flight":"HL205"}]})json");
  bool b = writeDefaultFile(FLIGHTS_DB,
    R"json({"flights":[{"flight_id":"HL102","origin":"Arad (ARW)","destination":"Bucharest (OTP)","departure":"08:30","status":"Boarding","gate":"G04","price_eur":89.00},{"flight_id":"HL205","origin":"Bucharest (OTP)","destination":"Milan (MXP)","departure":"09:45","status":"Available","gate":"G07","price_eur":249.00},{"flight_id":"HL310","origin":"Bucharest (OTP)","destination":"Paris (CDG)","departure":"12:20","status":"On Time","gate":"G02","price_eur":219.00},{"flight_id":"HL404","origin":"Bucharest (OTP)","destination":"London (LHR)","departure":"16:10","status":"Investigation Required","gate":"G09","price_eur":279.00}]})json");
  bool c = writeDefaultFile(MANIFESTS_DB,
    R"json({"manifests":[{"passenger_id":1001,"name":"Andrei Popescu","flight":"HL102","destination":"Bucharest","seat":"12A","boarding_group":"A","gate":"G04","status":"Checked In"},{"passenger_id":1002,"name":"Lukas Schneider","flight":"HL205","destination":"Vienna","seat":"14C","boarding_group":"B","gate":"G07","status":"Boarding"},{"passenger_id":9143,"name":"Camille Laurent","flight":"HL310","destination":"Paris","seat":"08B","boarding_group":"C","gate":"G02","status":"On Time"},{"passenger_id":1004,"name":"Oliver Thompson","flight":"HL404","destination":"London","seat":"15A","boarding_group":"A","gate":"G09","status":"Delayed"},{"passenger_id":1005,"name":"Matteo Rossi","flight":"HL205","destination":"Vienna","seat":"11F","boarding_group":"B","gate":"G07","status":"Boarding"},{"passenger_id":9931,"name":"Daniel Morgan","flight":"HL520","destination":"Amsterdam","seat":"21C","boarding_group":"D","gate":"G12","status":"Investigation Required","investigation_note":"SECURITY NOTICE: Passenger record flagged for additional verification. Review the passenger activity record. NEXT STEP: Use Gobuster to enumerate files ending in .log under /logs/. Submit the discovered filename to complete this mission."}]})json");
  return a && b && c;
}

bool initPaymentAndTicketData() {
  if (!fsReady) return false;
  if (!LittleFS.exists("/private")) LittleFS.mkdir("/private");
  bool a = writeDefaultFile(PAYMENT_METHODS_DB,
    R"json({"payment_methods":[{"passenger_id":1001,"brand":"VISA","last4":"4243","expiry":"08/28","token":"pm_demo_1001","status":"ACTIVE","cardholder":"JOHN PASSENGER"},{"passenger_id":9143,"brand":"MASTERCARD","last4":"7788","expiry":"10/29","token":"pm_demo_9143","status":"ACTIVE","cardholder":"CAMILLE LAURENT"}]})json");
  bool b = writeDefaultFile(TRANSACTIONS_DB,
    R"json({"transactions":[]})json");
  bool c = writeDefaultFile(TICKETS_DB,
    R"json({"tickets":[{"id":"PASS-2026-001","title":"Passenger data access issue","passenger":"John / HL1001","description":"Passenger reports that information in the account does not appear to belong entirely to him.","status":"OPEN","severity":"HIGH"},{"id":"PAY-2026-002","title":"Payment processing failure","passenger":"John / HL1001","description":"Passenger John searched and selected Bucharest (OTP) to London (LHR), flight HL404. Review the saved demo payment method and capture the HTTP payment request in Wireshark to identify the synthetic card identifier.","status":"LOCKED","severity":"HIGH"}]})json");
  bool d = writeDefaultFile(CTF_PROGRESS_DB, R"json({"completed":0,"results":[]})json");
  return a && b && c && d;
}


bool loadJsonFile(const char* path, JsonDocument& doc);
bool saveJsonFile(const char* path, JsonDocument& doc);

// Ensure the latest CTF 07/08 scenario is present even when older LittleFS
// JSON files already exist. Only synthetic training records are used.
void ensureInvestigationScenarioData() {
  // Migrate older installations that still store Camille under sequential ID 1003.
  DynamicJsonDocument passengers(8192);
  if (loadJsonFile(PASSENGERS_DB, passengers)) {
    for (JsonObject row : passengers["passengers"].as<JsonArray>()) {
      if (String((const char*)(row["name"] | "")) == "Camille Laurent") row["id"] = 9143;
    }
    saveJsonFile(PASSENGERS_DB, passengers);
  }

  DynamicJsonDocument manifests(8192);
  if (loadJsonFile(MANIFESTS_DB, manifests)) {
    for (JsonObject row : manifests["manifests"].as<JsonArray>()) {
      if (String((const char*)(row["name"] | "")) == "Camille Laurent") row["passenger_id"] = 9143;
      int manifestId = (int)(row["passenger_id"] | -1);
      if (manifestId == 9143) {
        row.remove("investigation_note");
      } else if (manifestId == 9931) {
        row["investigation_note"] = "SECURITY NOTICE: Passenger record flagged for additional verification. Review the passenger activity record. NEXT STEP: Use Gobuster to enumerate files ending in .log under /logs/. Submit the discovered filename to complete this mission.";
      }
    }
    saveJsonFile(MANIFESTS_DB, manifests);
  }

  DynamicJsonDocument payments(8192);
  if (loadJsonFile(PAYMENT_METHODS_DB, payments)) {
    bool foundCamille = false;
    for (JsonObject row : payments["payment_methods"].as<JsonArray>()) {
      if ((int)(row["passenger_id"] | -1) == 1001) {
        row["last4"] = "4243";
        row["token"] = "pm_demo_1001";
      }
      if (String((const char*)(row["cardholder"] | "")) == "CAMILLE LAURENT") {
        row["passenger_id"] = 9143;
        row["token"] = "pm_demo_9143";
      }
      if ((int)(row["passenger_id"] | -1) == 9143) foundCamille = true;
    }
    if (!foundCamille) {
      JsonObject row = payments["payment_methods"].as<JsonArray>().add<JsonObject>();
      row["passenger_id"] = 9143;
      row["brand"] = "MASTERCARD";
      row["last4"] = "7788";
      row["expiry"] = "10/29";
      row["token"] = "pm_demo_9143";
      row["status"] = "ACTIVE";
      row["cardholder"] = "CAMILLE LAURENT";
    }
    saveJsonFile(PAYMENT_METHODS_DB, payments);
  }

  DynamicJsonDocument flights(8192);
  if (loadJsonFile(FLIGHTS_DB, flights)) {
    for (JsonObject row : flights["flights"].as<JsonArray>()) {
      if (String((const char*)(row["flight_id"] | "")) == "HL404") {
        row["origin"] = "Bucharest (OTP)";
        row["destination"] = "London (LHR)";
        row["departure"] = "16:10";
        row["status"] = "Investigation Required";
        row["gate"] = "G09";
        row["price_eur"] = 279.00;
      }
    }
    saveJsonFile(FLIGHTS_DB, flights);
  }

  DynamicJsonDocument tickets(4096);
  if (loadJsonFile(TICKETS_DB, tickets)) {
    for (JsonObject row : tickets["tickets"].as<JsonArray>()) {
      if (String((const char*)(row["id"] | "")) == "PAY-2026-002") {
        row["description"] = "Passenger John searched and selected Bucharest (OTP) to London (LHR), flight HL404. Review the saved demo payment method and capture the HTTP payment request in Wireshark to identify the synthetic card identifier.";
      }
    }
    saveJsonFile(TICKETS_DB, tickets);
  }

  // Create the exposed log if the LittleFS upload did not include it.
  if (!LittleFS.exists("/logs")) LittleFS.mkdir("/logs");
  {
    // Refresh this synthetic challenge log on boot so migrated IDs stay consistent.
    File logFile = LittleFS.open("/logs/event.log", FILE_WRITE);
    if (logFile) {
      logFile.print("AIRPORT GATEZERO - EVENT LOG\nCLASSIFICATION: SYNTHETIC CTF TRAINING DATA ONLY\nCASE: AZA-PAY-1001\n\n[2026-12-15 14:02:11] PASSENGER_LOGIN username=john passenger_id=1001 status=SUCCESS\n[2026-12-15 14:03:04] FLIGHT_SEARCH passenger_id=1001 origin=Bucharest_OTP destination=London_LHR\n[2026-12-15 14:03:19] FLIGHT_SELECTED passenger_id=1001 flight_id=HL404 destination=London_LHR amount_eur=279.00\n[2026-12-15 14:03:42] BOOKING_CREATED passenger_id=1001 booking_status=PENDING flight_id=HL404\n[2026-12-15 14:04:02] SAVED_PAYMENT_METHOD passenger_id=1001 brand=VISA_DEMO cardholder=JOHN_PASSENGER masked_pan=****_****_****_4243 status=ACTIVE\n[2026-12-15 14:04:15] PAYMENT_CAPTURE_REQUIRED passenger_id=1001 endpoint=POST_/api/payment/process content_type=application/json\n[2026-12-15 14:04:16] SOC_NOTE: Capture the local HTTP demo payment request in Wireshark and inspect the JSON field named card_demo_number. The 16-digit value is synthetic, intentionally not a valid payment card, and is transmitted only inside this offline CTF.\n\nNEXT STEP: Log in to Passenger Portal as john, select flight HL404 (Bucharest to London), open the demo payment dialog and submit the booking. In Wireshark inspect the POST /api/payment/process request and recover card_demo_number. Do not use real payment-card data.\n");
      logFile.close();
    }
  }

  writeDefaultFile("/logs/operations.log",
    "AIRPORT OPERATIONS LOG\n[2026-12-12 17:05:00] Gate G02 status=OPEN\n[2026-12-12 17:12:00] Flight HL310 status=ON_TIME\n[2026-12-12 17:20:00] No operational incidents reported.\n");

  writeDefaultFile("/logs/security_audit.log",
    "SECURITY AUDIT - INTERNAL\nCASE: HL-INV-9143\n[2026-12-12 18:44:10] RELATED_ACCOUNT john passenger_id=1001\n[2026-12-12 18:44:32] PAYMENT_REVIEW_REQUIRED\nNEXT LEAD: John has a saved DEMO payment method. Capture his HTTP payment request with Wireshark and inspect the card_demo_number field. The value is synthetic training data only.\n");
}

bool loadJsonFile(const char* path, JsonDocument& doc) {
  File f = LittleFS.open(path, FILE_READ);
  if (!f) return false;
  DeserializationError err = deserializeJson(doc, f);
  f.close();
  return !err;
}

bool saveJsonFile(const char* path, JsonDocument& doc) {
  String temp = String(path) + ".tmp";
  File f = LittleFS.open(temp, FILE_WRITE);
  if (!f) return false;
  if (serializeJson(doc, f) == 0) { f.close(); LittleFS.remove(temp); return false; }
  f.close();
  LittleFS.remove(path);
  return LittleFS.rename(temp, path);
}

void sendJsonFile(const char* path) {
  DynamicJsonDocument doc(8192);
  if (!loadJsonFile(path, doc)) { server.send(500, "application/json", "{\"error\":\"database_read_failed\"}"); return; }
  String out; serializeJson(doc, out);
  server.send(200, "application/json", out);
}

bool parseRequestJson(DynamicJsonDocument& doc) {
  if (!server.hasArg("plain")) return false;
  return !deserializeJson(doc, server.arg("plain"));
}

void adminDatabaseGet() {
  if (!adminOK()) { server.send(401, "application/json", "{\"error\":\"admin_auth_required\"}"); return; }
  DynamicJsonDocument out(16384), p(4096), f(4096), m(4096);
  if (!loadJsonFile(PASSENGERS_DB,p) || !loadJsonFile(FLIGHTS_DB,f) || !loadJsonFile(MANIFESTS_DB,m)) { server.send(500,"application/json","{\"error\":\"database_read_failed\"}"); return; }
  out["passengers"] = p["passengers"];
  out["flights"] = f["flights"];
  out["manifests"] = m["manifests"];
  String json; serializeJson(out,json); server.send(200,"application/json",json);
}

void adminDatabaseUpdate() {
  if (!adminOK()) { server.send(401,"application/json","{\"error\":\"admin_auth_required\"}"); return; }
  DynamicJsonDocument in(12288);
  if (!parseRequestJson(in)) { server.send(400,"application/json","{\"error\":\"invalid_json\"}"); return; }
  const char* dataset = in["dataset"] | "";
  const char* action = in["action"] | "";
  JsonArray rows = in["records"].as<JsonArray>();
  const char* path = nullptr; const char* key = nullptr;
  if (!strcmp(dataset,"passengers")) { path=PASSENGERS_DB; key="passengers"; }
  else if (!strcmp(dataset,"flights")) { path=FLIGHTS_DB; key="flights"; }
  else if (!strcmp(dataset,"manifests")) { path=MANIFESTS_DB; key="manifests"; }
  else { server.send(400,"application/json","{\"error\":\"unknown_dataset\"}"); return; }
  if (strcmp(action,"replace") != 0 || rows.isNull()) { server.send(400,"application/json","{\"error\":\"use_action_replace_with_records\"}"); return; }
  DynamicJsonDocument db(8192); db[key].set(rows);
  if (!saveJsonFile(path,db)) { server.send(500,"application/json","{\"error\":\"database_write_failed\"}"); return; }
  logEvent("ADMIN_DATABASE_UPDATED",dataset);
  server.send(200,"application/json","{\"ok\":true,\"message\":\"Database saved to LittleFS\"}");
}

void adminDatabaseReset() {
  if (!adminOK()) { server.send(401,"application/json","{\"error\":\"admin_auth_required\"}"); return; }
  LittleFS.remove(PASSENGERS_DB); LittleFS.remove(FLIGHTS_DB); LittleFS.remove(MANIFESTS_DB);
  bool ok=initCTFDatabase(); logEvent("ADMIN_DATABASE_RESET","CTF13 demo data");
  server.send(ok?200:500,"application/json",ok?"{\"ok\":true,\"message\":\"Demo database restored\"}":"{\"error\":\"reset_failed\"}");
}

void resolveIdorTicketAndUnlockPayment();
void setCtfCompleted(uint8_t stage);
uint8_t getCtfCompleted();

// ------------------------------------------------------------
// CTF 13 - API Investigation
// Synthetic passenger data only. /api/manifest intentionally has
// no object-level authorization to demonstrate IDOR/BOLA.
// ------------------------------------------------------------
void apiStatus() {
  if (!requirePassengerApi()) return;
  server.send(200, "application/json",
    "{\"airport\":\"HappyLand\",\"status\":\"operational\","
    "\"api_version\":\"1.0\",\"device\":\"ESP32-AIRPORT-01\","
    "\"network_mode\":\"offline-lab\"}");
}

void apiFlights() {
  if (!requirePassengerApi()) return;
  DynamicJsonDocument db(4096);
  if (!loadJsonFile(FLIGHTS_DB, db)) {
    server.send(500, "application/json", "{\"error\":\"flight_database_read_failed\"}");
    return;
  }
  for (JsonObject f : db["flights"].as<JsonArray>()) {
    if (!f.containsKey("origin")) f["origin"] = "Arad";
    if (!f.containsKey("price_eur")) {
      String id = f["flight_id"] | "";
      if (id == "HL102") f["price_eur"] = 89.00;
      else if (id == "HL205") f["price_eur"] = 119.00;
      else if (id == "HL310") f["price_eur"] = 149.00;
      else if (id == "HL404") f["price_eur"] = 179.00;
    }
  }
  String out;
  serializeJson(db, out);
  server.send(200, "application/json", out);
}
void apiPassengers() {
  if (!requirePassengerApi()) return;
  DynamicJsonDocument db(8192);
  if (!loadJsonFile(PASSENGERS_DB, db)) {
    server.send(500, "application/json", "{\"error\":\"database_read_failed\"}");
    return;
  }
  // CTF design: Camille's archived record is intentionally omitted from the
  // directory, but remains queryable through the manifest API for enumeration.
  JsonArray rows = db["passengers"].as<JsonArray>();
  for (size_t i = rows.size(); i > 0; --i) {
    JsonObject row = rows[i - 1];
    if (String((const char*)(row["name"] | "")) == "Camille Laurent") rows.remove(i - 1);
  }
  String out;
  serializeJson(db, out);
  server.send(200, "application/json", out);
}

// Intentionally vulnerable IDOR/BOLA training endpoint: no ownership check.
// GET reads a manifest; PUT updates it using only the supplied passenger_id.
void apiManifest() {
  if (!requirePassengerApi()) return;
  DynamicJsonDocument db(12288);
  if (!loadJsonFile(MANIFESTS_DB,db)) { server.send(500,"application/json","{\"error\":\"database_read_failed\"}"); return; }
  int id = server.method()==HTTP_PUT ? -1 : server.arg("id").toInt();
  if (server.method()==HTTP_PUT) {
    DynamicJsonDocument body(3072);
    if (!parseRequestJson(body)) { server.send(400,"application/json","{\"error\":\"invalid_json\"}"); return; }
    id = body["passenger_id"] | -1;
    JsonArray rows=db["manifests"].as<JsonArray>();
    for (JsonObject row : rows) {
      if ((int)(row["passenger_id"] | -2)==id) {
        if (body["name"].is<const char*>()) row["name"]=body["name"];
        if (body["flight"].is<const char*>()) row["flight"]=body["flight"];
        if (body["destination"].is<const char*>()) row["destination"]=body["destination"];
        if (body["seat"].is<const char*>()) row["seat"]=body["seat"];
        if (body["boarding_group"].is<const char*>()) row["boarding_group"]=body["boarding_group"];
        if (body["gate"].is<const char*>()) row["gate"]=body["gate"];
        if (body["status"].is<const char*>()) row["status"]=body["status"];
        if (!saveJsonFile(MANIFESTS_DB,db)) { server.send(500,"application/json","{\"error\":\"database_write_failed\"}"); return; }
        logEvent("CTF13_IDOR_UPDATE",String(id));
        server.send(200,"application/json","{\"ok\":true,\"message\":\"Manifest updated (intentional IDOR demo)\"}"); return;
      }
    }
    server.send(404,"application/json","{\"error\":\"passenger_not_found\"}"); return;
  }
  for (JsonObject row : db["manifests"].as<JsonArray>()) {
    if ((int)(row["passenger_id"] | -2)==id) { String out; serializeJson(row,out); server.send(200,"application/json",out); return; }
  }
  server.send(404,"application/json","{\"error\":\"passenger_not_found\"}");
}

void apiMission() {
  if (!requirePassengerApi()) return;
  server.send(200, "application/json",
    "{\"mission\":\"CTF13_API_INVESTIGATION\","
    "\"hint\":\"The public passenger directory omits an archived record. Use Burp Suite Intruder to test candidate IDs in the 9100-9199 range against /api/manifest?id=§ID§. Identify the passenger scheduled to fly to Paris. Does the API enforce object-level authorization?\","
    "\"flag_format\":\"FLAG{...}\"}");
}

void apiFlag() {
  if (!requirePassengerApi()) return;
  String answer = server.arg("answer");
  answer.trim();
  if (getCtfCompleted() < 6) {
    server.send(403, "application/json", "{\"ok\":false,\"message\":\"Complete the previous missions first.\"}");
    return;
  }
  if (answer == "FLAG{API_DISCOVERY_SUCCESS}") {
    logEvent("CTF13_FLAG_ACCEPTED", "API_DISCOVERY_SUCCESS");
    setCtfCompleted(7);
    resolveIdorTicketAndUnlockPayment();
    server.send(200, "application/json",
      "{\"ok\":true,\"message\":\"API investigation completed.\"}");
  } else {
    logEvent("CTF13_FLAG_REJECTED", "incorrect");
    server.send(400, "application/json",
      "{\"ok\":false,\"message\":\"Incorrect flag. Continue investigating the API.\"}");
  }
}

// ------------------------------------------------------------
// CTF PILOT 2.0 - Payment and incident ticket workflow
// Synthetic data only. No full PAN, CVV, PIN or real payment processing.
// ------------------------------------------------------------
int passengerIdForEmail(const String& email) {
  DynamicJsonDocument db(8192);
  if (!loadJsonFile(PASSENGERS_DB, db)) return -1;
  for (JsonObject p : db["passengers"].as<JsonArray>()) {
    if (String((const char*)(p["email"] | "")) == email) return p["id"] | -1;
  }
  return -1;
}

void apiPaymentMethods() {
  String email = currentPassengerEmail();
  if (email.length() == 0) {
    server.send(401, "application/json", "{\"error\":\"passenger_login_required\"}");
    return;
  }
  int requestedId = server.arg("id").toInt();
  int requesterId = passengerIdForEmail(email);
  DynamicJsonDocument db(4096);
  if (!loadJsonFile(PAYMENT_METHODS_DB, db)) {
    server.send(500, "application/json", "{\"error\":\"payment_database_read_failed\"}");
    return;
  }
  // INTENTIONAL BOLA/IDOR: the endpoint checks authentication but does not
  // verify that requestedId belongs to the authenticated passenger.
  if (requestedId != requesterId) {
    logEvent("PAYMENT_METHOD_BOLA_PROBE", String(requesterId) + "->" + String(requestedId));
  }
  JsonArray rows = db["payment_methods"].as<JsonArray>();
  for (JsonObject row : rows) {
    if ((int)(row["passenger_id"] | -1) == requestedId) {
      String out; serializeJson(row, out);
      if (requestedId != requesterId) {
        server.send(200, "application/json", "{\"payment_method\":" + out + ",\"evidence\":\"PAYMENT_API_BOLA_CONFIRMED\",\"flag\":\"FLAG{PAYMENT_API_BOLA_CONFIRMED}\"}");
      } else {
        server.send(200, "application/json", "{\"payment_method\":" + out + "}");
      }
      return;
    }
  }
  server.send(200, "application/json", "{\"payment_method\":null,\"message\":\"No saved demo payment method\"}");
}

void apiPaymentProcess() {
  // PAYMENT DEMO: all values are synthetic. No real card data is accepted,
  // transmitted to a bank, or stored.
  String email = currentPassengerEmail();
  if (email.length() == 0) {
    server.send(401, "application/json",
      "{\"ok\":false,\"error\":\"passenger_login_required\"}");
    return;
  }

  DynamicJsonDocument body(2048);
  if (!parseRequestJson(body)) {
    server.send(400, "application/json",
      "{\"ok\":false,\"error\":\"invalid_json\"}");
    return;
  }

  int ownerId = passengerIdForEmail(email);
  String flightId = String((const char*)(body["flight_id"] | ""));
  String cardholder = String((const char*)(body["cardholder"] | ""));
  String last4 = String((const char*)(body["card_last4"] | ""));
  String brand = String((const char*)(body["card_brand"] | "VISA DEMO"));
  String demoToken = String((const char*)(body["card_token"] | "HAPPYLAND-DEMO"));

  cardholder.trim();
  if (ownerId < 0 || flightId.length() == 0 ||
      last4.length() != 4 || cardholder.length() == 0) {
    logEvent("DEMO_PAYMENT_REJECTED", "invalid_fields");
    server.send(400, "application/json",
      "{\"ok\":false,\"error\":\"invalid_demo_payment_fields\"}");
    return;
  }

  for (uint8_t i = 0; i < last4.length(); i++) {
    if (!isDigit(last4[i])) {
      server.send(400, "application/json",
        "{\"ok\":false,\"error\":\"card_last4_must_be_digits\"}");
      return;
    }
  }

  // Resolve flight and amount on the ESP32. Never trust a browser-supplied amount.
  DynamicJsonDocument flights(4096);
  if (!loadJsonFile(FLIGHTS_DB, flights)) {
    server.send(500, "application/json",
      "{\"ok\":false,\"error\":\"flight_database_read_failed\"}");
    return;
  }

  float amount = -1.0f;
  String destination;
  for (JsonObject f : flights["flights"].as<JsonArray>()) {
    if (String((const char*)(f["flight_id"] | "")) == flightId) {
      destination = String((const char*)(f["destination"] | ""));
      amount = f["price_eur"] | -1.0f;
      break;
    }
  }

  // Backward compatibility for LittleFS flight databases created by older firmware.
  if (amount < 0) {
    if (flightId == "HL102") amount = 89.00f;
    else if (flightId == "HL205") amount = 119.00f;
    else if (flightId == "HL310") amount = 149.00f;
    else if (flightId == "HL404") amount = 179.00f;
  }

  if (amount < 0 || destination.length() == 0) {
    server.send(404, "application/json",
      "{\"ok\":false,\"error\":\"flight_not_found_or_unpriced\"}");
    return;
  }

  // The simulator deterministically approves this synthetic demo transaction.
  // A real payment provider is NOT contacted.
  String transactionId = "HL-TXN-" + String((uint32_t)esp_random(), HEX);
  String bookingId = "HL-BOOK-" + String(ownerId) + "-" +
                     String((uint32_t)esp_random(), HEX);

  DynamicJsonDocument txdb(12288);
  if (!loadJsonFile(TRANSACTIONS_DB, txdb)) {
    txdb.clear();
    txdb["transactions"].to<JsonArray>();
  }

  JsonObject tx = txdb["transactions"].add<JsonObject>();
  tx["transaction_id"] = transactionId;
  tx["booking_id"] = bookingId;
  tx["passenger_id"] = ownerId;
  tx["passenger_email"] = email;
  tx["flight_id"] = flightId;
  tx["destination"] = destination;
  tx["amount_eur"] = amount;
  tx["currency"] = "EUR";
  tx["card_brand"] = brand;
  tx["card_last4"] = last4;
  tx["cardholder"] = cardholder;
  tx["demo_token"] = demoToken;
  tx["status"] = "APPROVED";
  tx["processor"] = "HAPPYLAND_LOCAL_DEMO";
  tx["created_ms"] = millis();

  if (!saveJsonFile(TRANSACTIONS_DB, txdb)) {
    server.send(500, "application/json",
      "{\"ok\":false,\"error\":\"transaction_save_failed\"}");
    return;
  }

  logEvent("DEMO_PAYMENT_APPROVED",
           String(ownerId) + ":" + transactionId);

  DynamicJsonDocument responseDoc(1024);
  responseDoc["ok"] = true;
  responseDoc["payment_status"] = "PAYMENT_COMPLETED";
  responseDoc["transaction_id"] = transactionId;
  responseDoc["booking_id"] = bookingId;
  responseDoc["passenger_id"] = ownerId;
  responseDoc["flight_id"] = flightId;
  responseDoc["destination"] = destination;
  responseDoc["amount"] = amount;
  responseDoc["currency"] = "EUR";
  responseDoc["card_brand"] = brand;
  responseDoc["card_last4"] = last4;
  responseDoc["processor"] = "HAPPYLAND_LOCAL_DEMO";
  responseDoc["message"] = "Synthetic payment approved. No bank was contacted.";

  String response;
  serializeJson(responseDoc, response);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", response);
}

void apiAdminTickets() {
  if (!adminOK()) {
    server.send(401, "application/json", "{\"error\":\"admin_auth_required\"}");
    return;
  }
  sendJsonFile(TICKETS_DB);
}

void resolveIdorTicketAndUnlockPayment() {
  DynamicJsonDocument db(4096);
  if (!loadJsonFile(TICKETS_DB, db)) return;
  JsonArray rows = db["tickets"].as<JsonArray>();
  for (JsonObject row : rows) {
    String id = row["id"] | "";
    if (id == "PASS-2026-001") row["status"] = "RESOLVED";
    if (id == "PAY-2026-002") row["status"] = "OPEN";
  }
  saveJsonFile(TICKETS_DB, db);
  logEvent("TICKET_RESOLVED", "PASS-2026-001");
  logEvent("TICKET_UNLOCKED", "PAY-2026-002");
}

void setCtfCompleted(uint8_t stage) {
  DynamicJsonDocument db(4096);
  if (!loadJsonFile(CTF_PROGRESS_DB, db)) db["completed"] = 0;
  uint8_t current = db["completed"] | 0;
  if (stage > current) db["completed"] = stage;
  saveJsonFile(CTF_PROGRESS_DB, db);
}

uint8_t getCtfCompleted() {
  DynamicJsonDocument db(4096);
  if (!loadJsonFile(CTF_PROGRESS_DB, db)) return 0;
  return db["completed"] | 0;
}

// The welcome popup eligibility and display state are tracked independently
// for each registered participant and persisted in LittleFS.
bool markWelcomeEligible(const String& email) {
  if (email.length() == 0) return false;
  DynamicJsonDocument db(4096);
  if (!loadJsonFile(CTF_PROGRESS_DB, db)) db["completed"] = 0;
  db["welcome_eligible"][email] = true;
  return saveJsonFile(CTF_PROGRESS_DB, db);
}

bool welcomeIsEligible(const String& email) {
  if (email.length() == 0) return false;
  DynamicJsonDocument db(4096);
  if (!loadJsonFile(CTF_PROGRESS_DB, db)) return false;
  JsonObject eligible = db["welcome_eligible"].as<JsonObject>();
  if (eligible.isNull()) return false;
  return eligible[email] | false;
}

// Once displayed, the popup must never appear again for this participant.
bool welcomeAlreadyShown(const String& email) {
  if (email.length() == 0) return false;
  DynamicJsonDocument db(4096);
  if (!loadJsonFile(CTF_PROGRESS_DB, db)) return false;
  JsonObject seen = db["welcome_seen"].as<JsonObject>();
  if (seen.isNull()) return false;
  return seen[email] | false;
}

bool markWelcomeShown(const String& email) {
  if (email.length() == 0) return false;
  DynamicJsonDocument db(4096);
  if (!loadJsonFile(CTF_PROGRESS_DB, db)) db["completed"] = 0;
  db["welcome_seen"][email] = true;
  return saveJsonFile(CTF_PROGRESS_DB, db);
}

void resolvePaymentTicket() {
  DynamicJsonDocument db(4096);
  if (!loadJsonFile(TICKETS_DB, db)) return;
  for (JsonObject row : db["tickets"].as<JsonArray>()) {
    if (String((const char*)(row["id"] | "")) == "PAY-2026-002") row["status"] = "RESOLVED";
  }
  saveJsonFile(TICKETS_DB, db);
  logEvent("TICKET_RESOLVED", "PAY-2026-002");
}


void apiCtfWelcomeSeen() {
  if (!passengerOK()) {
    server.send(401, "application/json", "{\"ok\":false,\"message\":\"Registration required.\"}");
    return;
  }
  String email = currentPassengerEmail();
  if (!welcomeIsEligible(email)) {
    server.send(409, "application/json", "{\"ok\":false,\"message\":\"Complete your first mission before opening the welcome message.\"}");
    return;
  }
  if (welcomeAlreadyShown(email)) {
    server.send(200, "application/json", "{\"ok\":true,\"welcome_shown\":true,\"already_seen\":true}");
    return;
  }
  if (!markWelcomeShown(email)) {
    server.send(500, "application/json", "{\"ok\":false,\"message\":\"Could not save welcome state.\"}");
    return;
  }
  server.send(200, "application/json", "{\"ok\":true,\"welcome_shown\":true}");
}

// Persist validated answers so the Mission Board can show them after refresh.
// Results are scoped to the currently authenticated passenger email.
bool saveCtfResult(uint8_t mission, const String& answer, const String& participant) {
  DynamicJsonDocument db(8192);
  if (!loadJsonFile(CTF_PROGRESS_DB, db)) db["completed"] = 0;
  JsonArray rows = db["results"].as<JsonArray>();
  if (rows.isNull()) rows = db.createNestedArray("results");
  for (size_t i = rows.size(); i > 0; --i) {
    JsonObject row = rows[i - 1];
    if ((uint8_t)(row["mission"] | 0) == mission && String((const char*)(row["participant"] | "")) == participant) {
      rows.remove(i - 1);
    }
  }
  JsonObject item = rows.createNestedObject();
  item["mission"] = mission;
  item["answer"] = answer;
  item["completed_at_ms"] = (uint32_t)millis();
  item["participant"] = participant;
  return saveJsonFile(CTF_PROGRESS_DB, db);
}

void setCtfCompleted(uint8_t stage);
uint8_t getCtfCompleted();

void apiCtfMfa() {
  server.send(410, "application/json",
       "{\"ok\":false,\"message\":\"CTF 09 is validated in Mission Control using the Wireshark card number. CTF 10 accepts the MFA password in the dashboard.\"}");
}

void apiCtfReset() {
  if (!passengerOK()) {
    server.send(401, "application/json", "{\"ok\":false,\"message\":\"Registration required.\"}");
    return;
  }

  // The Wi-Fi mode is protected until the participant has reached CTF 10
  // (i.e. CTF 09 is completed and the dashboard has advanced past mission 9).
  // Before that point, RESET MISSIONS clears progress only and leaves the SSID
  // and current access point untouched.
  const uint8_t completedBeforeReset = getCtfCompleted();
  const bool resetWifiMode = completedBeforeReset >= 10;

  DynamicJsonDocument db(8192);
  db["completed"] = 0;
  db.createNestedArray("results");
  db.createNestedObject("welcome_eligible");
  db.createNestedObject("welcome_seen");
  if (!saveJsonFile(CTF_PROGRESS_DB, db)) {
    server.send(500, "application/json", "{\"ok\":false,\"message\":\"Could not reset mission progress.\"}");
    return;
  }

  if (resetWifiMode) {
    ctfPreferences.begin("airport-ctf", false);
    ctfPreferences.putBool("final-ap", false);
    ctfPreferences.end();
  }

  logEvent(resetWifiMode ? "CTF_PROGRESS_AND_WIFI_RESET" : "CTF_PROGRESS_RESET", currentPassengerEmail());

  if (!resetWifiMode) {
    server.send(200, "application/json", "{\"ok\":true,\"ssid_reset\":false,\"restarting\":false,\"message\":\"Mission progress reset. Wi-Fi network was not changed.\"}");
    return;
  }

  server.send(200, "application/json", "{\"ok\":true,\"ssid_reset\":true,\"restarting\":true,\"message\":\"Missions reset. Restoring the original Wi-Fi network.\"}");
  delay(700);
  dnsServer.stop();
  udp.stop();
  WiFi.softAPdisconnect(true);
  delay(300);
  ESP.restart();
}

void startFinalMission() {
  if (!passengerOK()) {
    server.send(401, "application/json", "{\"ok\":false,\"message\":\"Registration required.\"}");
    return;
  }
  if (getCtfCompleted() < 10) {
    server.send(403, "application/json", "{\"ok\":false,\"message\":\"Complete CTF 10 MFA first.\"}");
    return;
  }
  ctfPreferences.begin("airport-ctf", false);
  ctfPreferences.putBool("final-ap", true);
  ctfPreferences.end();
  logEvent("CTF11_FINAL_AP_START", currentPassengerEmail());
  server.send(200, "application/json", "{\"ok\":true,\"message\":\"Final Wi-Fi network is starting. Reconnect to the new SSID.\"}");
  delay(900);
  dnsServer.stop();
  udp.stop();
  WiFi.softAPdisconnect(true);
  delay(400);
  ESP.restart();
}

void apiCtfState() {
  if (!passengerOK()) {
    server.send(401, "application/json",
      "{\"ok\":false,\"message\":\"Registration required.\"}");
    return;
  }
  uint8_t completed = getCtfCompleted();
  uint8_t current = completed < 11 ? completed + 1 : 0;
  const char* title = "All missions completed";
  const char* description = "You have completed all 11 Airport GateZero missions.";
  const char* route = "";
  if (current == 1) { title="Wi-Fi Password Discovery"; description="Decode the Base64 SSID and identify the Wi-Fi password."; }
  else if (current == 2) { title="Image Investigation"; description="Inspect the airport image and discover the hidden clue. Identify the file it points to."; }
  else if (current == 3) { title="Hidden Source Investigation"; description="Inspect the page source and discover what is hidden behind it."; route="/"; }
  else if (current == 4) { title="Registration Portal – Wordlist Investigation"; description="What is the password for /registration page"; route="/registration"; }
  else if (current == 5) { title="Airport Heartbeat Investigation"; description="Capture the UDP heartbeat in Wireshark (UDP port 5001). Inspect INTENDED_SERVER and submit the server IP address."; }
  else if (current == 6) { title="Admin Authentication – Hash Recovery"; description="Inspect the registration records, identify the admin account and recover its password from the SHA-256 hash."; route="/registration/records"; }
  else if (current == 7) { title="Passenger Manifest Investigation"; description="Inspect passenger manifests and identify the passenger scheduled to fly to Paris. Find the investigation note for the next lead."; route="/api-investigation"; }
  else if (current == 8) { title="Log File Discovery"; description="Use Gobuster to enumerate .log files. Inspect and submit the discovered filename only."; route="/logs/event.log"; }
  else if (current == 9) { title="Wireshark Card Number Investigation"; description="Inspect the authorized Wireshark capture and identify the card number transmitted in the traffic."; }
  else if (current == 10) { title="MFA Password Discovery"; description="Open /final-mission, inspect the masked password field with F12, reveal the MFA password, and submit it here."; route="/final-mission"; }
  else if (current == 11) { title="Final Wi-Fi Handshake"; description="Open /final-mission-CTF to switch to the new Airport GateZero SSID, recover its WPA2 password, and submit that password here."; route="/final-mission-CTF"; }
  String participantEmail = currentPassengerEmail();
  bool welcomeEligible = welcomeIsEligible(participantEmail);
  bool welcomeShown = welcomeAlreadyShown(participantEmail);
  bool welcomePending = welcomeEligible && !welcomeShown;
  String json = "{\"completed\":" + String(completed) + ",\"current\":" + String(current) + ",\"total\":11,\"title\":\"" + title + "\",\"description\":\"" + description + "\",\"route\":\"" + route + "\",\"welcome_eligible\":" + String(welcomeEligible ? "true" : "false") + ",\"welcome_shown\":" + String(welcomeShown ? "true" : "false") + ",\"welcome_pending\":" + String(welcomePending ? "true" : "false") + ",\"final_ap\":" + String(finalMissionMode ? "true" : "false") + "}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

void apiCtfResults() {
  if (!passengerOK()) {
    server.send(401, "application/json", "{\"ok\":false,\"message\":\"Registration required.\"}");
    return;
  }
  const String participant = currentPassengerEmail();
  DynamicJsonDocument db(8192);
  DynamicJsonDocument response(8192);
  JsonArray output = response.createNestedArray("results");
  if (loadJsonFile(CTF_PROGRESS_DB, db)) {
    JsonArray rows = db["results"].as<JsonArray>();
    for (JsonObject row : rows) {
      if (String((const char*)(row["participant"] | "")) == participant) {
        output.add(row);
      }
    }
  }
  String json;
  serializeJson(response, json);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

void apiCtfSubmit() {
  if (!passengerOK()) {
    server.send(401, "application/json", "{\"ok\":false,\"message\":\"Registration required.\"}");
    return;
  }
  String answer = server.arg("answer"); answer.trim();
  uint8_t completed = getCtfCompleted();
  uint8_t stage = completed + 1;
  if (stage > 11) { server.send(200,"application/json","{\"ok\":true,\"message\":\"All missions already completed.\"}"); return; }
  const char* expected = "";
  switch(stage) {
    case 1: expected="firstflagESP32"; break;
    case 2: expected="robots.txt"; break;
    case 3: expected="ESP32_CTF_wordlists.txt"; break;
    case 4: expected="poloPassat2024"; break;
    case 5: expected="10.77.13.250"; break;
    case 6: expected="ctfxxcongrats"; break;
    case 7: expected="Camille Laurent"; break;
    case 8: expected="event.log"; break;
    case 9: expected="4242424242424243"; break;
    case 10: expected=FINAL_MFA_PASSWORD; break;
    case 11: expected=FINAL_AP_PASSWORD; break;
  }
  bool correct = (stage == 7) ? answer.equalsIgnoreCase(expected) : answer == expected;
  if (!correct) { server.send(400,"application/json","{\"ok\":false,\"message\":\"Not correct yet. Continue investigating the current mission.\"}"); return; }
  String participant = currentPassengerEmail();
  if (!saveCtfResult(stage, answer, participant)) {
    server.send(500, "application/json", "{\"ok\":false,\"message\":\"Could not save validated mission result.\"}");
    return;
  }
  setCtfCompleted(stage);
  if (stage == 1) markWelcomeEligible(participant);
  logEvent("CTF_STAGE_COMPLETED", String(stage));
  if (stage == 8) resolveIdorTicketAndUnlockPayment();
  String safeAnswer = answer;
  safeAnswer.replace("\\", "\\\\");
  safeAnswer.replace("\"", "\\\"");
  server.send(200,"application/json","{\"ok\":true,\"completed\":"+String(stage)+",\"answer\":\""+safeAnswer+"\",\"message\":\"Correct. Next mission unlocked.\"}");
}

// ------------------------------------------------------------
// UDP heartbeat - every 60 seconds
// Actual packet destination: 192.168.4.255:5001 (AP subnet broadcast).
// Intended server 10.77.13.250 is included in the payload for the CTF.
// ------------------------------------------------------------
void heartbeat() {
  String payload =
    "AIRPORT HEARTBEAT\n"
    "DEVICE: ESP32-AIRPORT-01\n"
    "STATUS: FAILED (OFFLINE LAB)\n"
    "INTENDED_SERVER: 10.77.13.250\n"
    "ERROR: NEXT CTF /admin CONFIGURATION\n"
    "ADMIN_PATH: /admin\n"
    "CREDENTIAL_SOURCE: /registration, SHA-256 can be decoded with ESP32 wordlist\n";

  udp.beginPacket(heartbeatDestination, HEARTBEAT_PORT);
  udp.write((const uint8_t*)payload.c_str(), payload.length());
  udp.endPacket();

  heartbeatCount++;

  Serial.printf(
    "[UDP] Heartbeat #%lu broadcast to 192.168.4.255:%u; admin path /admin; credentials /registration; reuse wordlist\n",
    (unsigned long)heartbeatCount,
    HEARTBEAT_PORT
  );

  logEvent("UDP_HEARTBEAT", "/admin | credentials=/registration | reuse-wordlist");
}

// ------------------------------------------------------------
// Setup
// ------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  delay(300);

  Serial.println();
  Serial.println("=== AEROPORT HAPPYLAND CTF ===");

  // Do not auto-format if LittleFS mount fails.
  fsReady = LittleFS.begin(false);

  Serial.printf("[LittleFS] %s\n",
                fsReady ? "mounted" : "NOT mounted - upload data/ to LittleFS");
  if (fsReady) {
    Serial.printf("[LittleFS] ESP32_CTF_wordlists.txt: %s\n",
                  LittleFS.exists("/ESP32_CTF_wordlists.txt") ? "FOUND" : "MISSING");
  }

  if (fsReady) {
    seedRecords();
    if (!initCTFDatabase()) Serial.println("[CTF13] database initialization failed");
    if (!initPaymentAndTicketData()) Serial.println("[Payment/Tickets] initialization failed");
    ensureInvestigationScenarioData();
  }

  // One-time migration: clear a stale final-AP flag from previous test installations.
  // This runs once for this firmware revision. Later FINAL MISSION changes remain persistent.
  ctfPreferences.begin("airport-ctf", false);
  bool modeV3Initialized = ctfPreferences.getBool("mode-v3", false);
  if (!modeV3Initialized) {
    ctfPreferences.putBool("final-ap", false);
    ctfPreferences.putBool("mode-v3", true);
  }
  finalMissionMode = ctfPreferences.getBool("final-ap", false);
  ctfPreferences.end();

  // Start the original AP on normal boot; GateZero only after CTF10 is triggered.
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(apIP, apIP, apMask);
  const char* bootSsid = finalMissionMode ? FINAL_AP_SSID : AP_SSID;
  const char* bootPassword = finalMissionMode ? FINAL_AP_PASSWORD : AP_PASSWORD;
  bool apStarted = WiFi.softAP(bootSsid, bootPassword);

  Serial.printf("[WiFi] AP %s | SSID %s | IP %s\n",
                apStarted ? "started" : "failed",
                bootSsid,
                WiFi.softAPIP().toString().c_str());

  Serial.println("[WiFi] AP-only; no internet access.");

  // Captive DNS points clients to ESP32.
  dnsServer.start(53, "*", apIP);

  // UDP socket for heartbeat packets.
  udp.begin(HEARTBEAT_PORT);

  // Collect Cookie request header for Admin session check.
  const char* headers[] = {"Cookie"};
  server.collectHeaders(headers, 1);

  // Main pages.
  server.on("/", HTTP_GET, []() {
    sendFile("/index.html");
  });

  server.on("/welcome", HTTP_GET, []() {
    if (!passengerOK()) {
      server.sendHeader("Location", "/", true);
      server.send(303, "text/plain", "Registration required");
      return;
    }
    sendFile("/welcome.html");
  });

  server.on("/dashboard", HTTP_GET, []() {
    if (!passengerOK()) {
      server.sendHeader("Location", "/", true);
      server.send(303, "text/plain", "Registration required");
      return;
    }
    sendFile("/dashboard.html");
  });

  server.on("/robots.txt", HTTP_GET, []() {
    sendFile("/robots.txt");
  });

  // Intentionally exposed synthetic CTF log discovered with Gobuster.
  server.on("/logs/event.log", HTTP_GET, []() {
    logEvent("CTF_LOG_ACCESSED", "event.log");
    sendFile("/logs/event.log");
  });
  server.on("/logs/operations.log", HTTP_GET, []() {
    logEvent("CTF_LOG_ACCESSED", "operations.log");
    sendFile("/logs/operations.log");
  });
  server.on("/logs/security_audit.log", HTTP_GET, []() {
    logEvent("CTF_LOG_ACCESSED", "security_audit.log");
    sendFile("/logs/security_audit.log");
  });

  // Explicitly expose the CTF wordlist. Keep other TXT files private
  // unless a dedicated route is intentionally added for them.
  server.on("/ESP32_CTF_wordlists.txt", HTTP_GET, []() {
    Serial.println("[HTTP] GET /ESP32_CTF_wordlists.txt");
    sendFile("/ESP32_CTF_wordlists.txt");
  });
  server.on("/final_ctf_wordlist.txt", HTTP_GET, []() {
    sendFile("/final_ctf_wordlist.txt");
  });

  // CTF09 MFA and CTF10 final mission pages.
  server.on("/final-mission", HTTP_GET, []() {
    if (!passengerOK()) { server.sendHeader("Location", "/", true); server.send(303, "text/plain", "Registration required"); return; }
    sendFile("/final-mission.html");
  });
  server.on("/final-mission-CTF", HTTP_GET, []() {
    if (!passengerOK()) { server.sendHeader("Location", "/", true); server.send(303, "text/plain", "Registration required"); return; }
    sendFile("/final-mission-CTF.html");
  });

  // Passenger registration.
  server.on("/api/register", HTTP_POST, registerPassenger);

  // Passenger login and protected passenger area.
  server.on("/passenger/login", HTTP_GET, []() {
    sendFile("/passenger-login.html");
  });

  server.on("/api/passenger/login", HTTP_POST, passengerLogin);
  server.on("/api/passenger/me", HTTP_GET, passengerMe);
  server.on("/api/passenger/logout", HTTP_POST, passengerLogout);

  server.on("/passenger/dashboard", HTTP_GET, []() {
    if (!passengerOK()) {
      server.sendHeader("Location", "/passenger/login", true);
      server.send(303, "text/plain", "Passenger login required");
      return;
    }
    sendFile("/passenger-dashboard.html");
  });

  // CTF 3 portal.
  server.on("/registration", HTTP_GET, []() {
    if (!passengerOK()) {
      server.sendHeader("Location", "/", true);
      server.send(303, "text/plain", "Registration required");
      return;
    }
    sendFile("/registration.html");
  });

  server.on("/registration", HTTP_POST, ctf3Login);

  server.on("/ctf3-complete", HTTP_GET, []() {
    if (!passengerOK()) {
      server.sendHeader("Location", "/", true);
      server.send(303, "text/plain", "Registration required");
      return;
    }
    sendFile("/ctf3-complete.html");
  });

  // CTF 13 API Investigation.
  server.on("/api-investigation", HTTP_GET, []() {
    if (!passengerOK()) {
      server.sendHeader("Location", "/", true);
      server.send(303, "text/plain", "Registration required");
      return;
    }
    sendFile("/api-investigation.html");
  });
  server.on("/api/status", HTTP_GET, apiStatus);
  server.on("/api/flights", HTTP_GET, apiFlights);
  server.on("/api/passengers", HTTP_GET, apiPassengers);
  server.on("/api/manifest", HTTP_GET, apiManifest);
  server.on("/api/manifest", HTTP_PUT, apiManifest);
  server.on("/api/admin/database", HTTP_GET, adminDatabaseGet);
  server.on("/api/admin/database", HTTP_PUT, adminDatabaseUpdate);
  server.on("/api/admin/database/reset", HTTP_POST, adminDatabaseReset);
  server.on("/api/mission", HTTP_GET, apiMission);
  server.on("/api/payment/methods", HTTP_GET, apiPaymentMethods);
  server.on("/api/payment/process", HTTP_POST, apiPaymentProcess);
  server.on("/api/admin/tickets", HTTP_GET, apiAdminTickets);
  server.on("/api/ctf/state", HTTP_GET, apiCtfState);
  server.on("/api/ctf/mfa", HTTP_POST, apiCtfMfa);
  server.on("/api/ctf/reset", HTTP_POST, apiCtfReset);
  server.on("/api/ctf/final-start", HTTP_POST, startFinalMission);
  server.on("/api/ctf/results", HTTP_GET, apiCtfResults);
  server.on("/api/ctf/submit", HTTP_POST, apiCtfSubmit);
  server.on("/api/ctf/welcome-seen", HTTP_POST, apiCtfWelcomeSeen);

  // Registration hash evidence.
  server.on("/registration/records", HTTP_GET, []() {
    if (!passengerOK()) {
      server.sendHeader("Location", "/", true);
      server.send(303, "text/plain", "Registration required");
      return;
    }
    registrationRecords();
  });

  // Admin login and protected dashboard.
  server.on("/admin", HTTP_GET, []() {
    sendFile("/admin-login.html");
  });

  server.on("/admin/login", HTTP_POST, adminLogin);

  server.on("/admin-dashboard", HTTP_GET, []() {
    server.sendHeader("Location", "/admin/dashboard", true);
    server.send(302, "text/plain", "Use /admin/dashboard");
  });

  server.on("/admin/dashboard", HTTP_GET, []() {
    if (!adminOK()) {
      server.sendHeader("Location", "/admin", true);
      server.send(303, "text/plain", "Login required");
      return;
    }

    sendFile("/admin-dashboard.html");
  });

  server.on("/admin/logout", HTTP_POST, []() {
    adminToken = "";

    server.sendHeader(
      "Set-Cookie",
      "AH_SESSION=; Max-Age=0; Path=/; HttpOnly; SameSite=Lax"
    );

    server.sendHeader("Location", "/admin", true);
    server.send(303, "text/plain", "Logged out");
  });

  // Health endpoint.
  server.on("/health", HTTP_GET, []() {
    String json =
      "{\"service\":\"Aeroport HappyLand\","
      "\"status\":\"healthy\","
      "\"ap_ip\":\"192.168.4.1\","
      "\"heartbeat_count\":" + String(heartbeatCount) + "}";

    server.send(200, "application/json", json);
  });

  // Static assets and captive portal detection.
  server.onNotFound([]() {
    String path = server.uri();

    if (path.indexOf("..") < 0 &&
        (path.endsWith(".css") ||
         path.endsWith(".js") ||
         path.endsWith(".jpg") ||
         path.endsWith(".jpeg") ||
         path.endsWith(".png") ||
         path.endsWith(".log"))) {
      sendFile(path);
      return;
    }

    if (path == "/generate_204" ||
        path == "/gen_204" ||
        path == "/hotspot-detect.html" ||
        path == "/connecttest.txt" ||
        path == "/ncsi.txt") {
      server.sendHeader("Location", "http://192.168.4.1/", true);
      server.send(302, "text/plain", "Captive portal");
      return;
    }

    server.send(404, "text/plain", "404 - Not Found");
  });

  server.begin();

  // Send the first heartbeat immediately; subsequent packets follow the 60-second interval.
  lastHeartbeat = millis();
  heartbeat();

  Serial.println("[HTTP] http://192.168.4.1/");
  Serial.println("[CTF3] /registration");
  Serial.println("[CTF4] UDP heartbeat every 60 seconds");
  Serial.println("[CTF5] /admin");
  Serial.println("[Passenger] /passenger/login -> /passenger/dashboard");
  Serial.println("[CTF06] /api-investigation -> Camille manifest note");
  Serial.println("[CTF07] Gobuster -> submit filename event.log");
  Serial.println("[CTF08] Wireshark capture of synthetic demo card identifier");
}

// ------------------------------------------------------------
// Main loop
// ------------------------------------------------------------
void loop() {
  dnsServer.processNextRequest();
  server.handleClient();

  uint32_t now = millis();

  if (now - lastHeartbeat >= HEARTBEAT_INTERVAL_MS) {
    lastHeartbeat = now;
    heartbeat();
  }

  delay(2);
}
