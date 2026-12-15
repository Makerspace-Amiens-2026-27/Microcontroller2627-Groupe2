#pragma once
#include <WebServer.h>

const char PAGE[] = R"rawliteral(
<!DOCTYPE html>
<html lang="fr">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Console XIAO</title>
</head>
<body>
  <h1>Console XIAO</h1>
  <p>La page est servie par la carte.</p>
</body>
</html>
)rawliteral";

struct WebConfig {
    const char* ssid;
    const char* password;
};

class Web {   
    public:
    explicit Web(const WebConfig& config);
    void begin();
    void update();

    private:

    void handleRoot();

    WebConfig config;
    WebServer server{80};
};