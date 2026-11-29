#pragma once

// Signs the ESP32 in to Firebase with e-mail and password.
// Prints the HTTP status code and the response. Returns true on HTTP 200.
bool firebaseLogin(const char* apiKey, const char* email, const char* password);
