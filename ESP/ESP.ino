#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>

const char* ap_ssid     = "Remote_Control_ESP";
const char* ap_password = "password123";

WebServer server(80);
WebSocketsServer webSocket = WebSocketsServer(81);

void forwardToArduino(String msg) {
  msg.trim();
  if (msg.length() > 0) {
    Serial2.println(msg);                
    Serial.print("Alefa any amin'ny Arduino: "); 
    Serial.println(msg);                 
  }
}

void handleIR() {
  if (server.hasArg("code")) {
    String code = server.arg("code");
    forwardToArduino(code);
    server.send(200, "text/plain", "Voaray: " + code);
  } else {
    server.send(400, "text/plain", "Tsy misy 'code' hita");
  }
}

void webSocketEvent(uint8_t num, WStype_t type, uint8_t * payload, size_t length) {
  if (type == WStype_TEXT) {
    String msg = String((char*)payload);
    forwardToArduino(msg);
    webSocket.sendTXT(num, "OK: " + msg);
  }
}

void setup() {
  Serial.begin(115200);
  Serial2.begin(115200, SERIAL_8N1, 16, 17);
 
  WiFi.softAP(ap_ssid, ap_password);
  
  IPAddress myIP = WiFi.softAPIP();
  Serial.println("");
  Serial.print("WiFi mandeha. IP Address: ");
  Serial.println(myIP);

  server.on("/ir", HTTP_GET, handleIR);
  server.begin();
  Serial.println("HTTP Server mandeha...");

  webSocket.begin();
  webSocket.onEvent(webSocketEvent);
  Serial.println("WebSocket Server mandeha (Port 81)...");
}

void loop() {
  server.handleClient(); 
  webSocket.loop();      
}