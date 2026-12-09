#pragma once
#include <Arduino.h>
#include <IPAddress.h>

namespace Portal {

void   loop();

bool   start(const String& ssid, const String& pass);
void   stop();
bool   active();
String currentSsid();

String page();
String successPage();

void   addCred(const String& target, const String& data, const IPAddress& ip);
String credsJson();
int    credCount();
void   clearCreds();

}  // namespace Portal
