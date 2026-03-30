#ifndef DASHBOARD_H
#define DASHBOARD_H

#include <WebServer.h>

extern WebServer server;

extern int power_source;
extern int batt_level;
extern bool ina_error;

void webserver_init();
void webserver_handle();

#endif