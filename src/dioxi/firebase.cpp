#include "firebase.h"

#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>  // for https://

bool firebaseLogin(const char* apiKey, const char* email, const char* password) {
  WiFiClientSecure client;
  client.setInsecure();  // TODO: skips certificate check

  String url = "https://identitytoolkit.googleapis.com/v1/accounts:signInWithPassword?key=" + String(apiKey);

  HTTPClient http;
  http.begin(client, url);
  http.addHeader("Content-Type", "application/json");

  String body = String("{\"email\":\"") + email + "\",\"password\":\"" + password + "\",\"returnSecureToken\": true }";

  int code = http.POST(body);
  String response = http.getString();
  http.end();

  Serial.println(code);
  Serial.println(response);
  return code == 200;
}
