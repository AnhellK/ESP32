#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <AsyncElegantOTA.h>
#include <HTTPClient.h>
#include <time.h>

const char* ssid = "WDMC_EXT";
const char* password = "hordago3";
const char * servidor = "https://192.168.0.11/Meteoestacion/guardadatos.php";
//const char * servidor = "https://anhellk.com/Meteoestacion/guardadatos.php";
const char* ntpServer = "pool.ntp.org";
//const long  gmtOffset_sec = 3600;
const long  gmtOffset_sec = 0;
const int   daylightOffset_sec = 0;


char mensajes[300];
IPAddress ip;
struct tm timeinfo;

AsyncWebServer server(80);

WiFiClientSecure client;


void printLocalTime()
{
  if(!getLocalTime(&timeinfo)){
    Serial.println("Failed to obtain time");
    return;
  }
  Serial.println(&timeinfo, "%A, %B %d %Y %H:%M:%S");
  Serial.println(&timeinfo, "%Y-%m-%d %H:%M:%S");
}

void setup(void) {
  Serial.begin(115200);
  WiFi.persistent(true);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.println("");

  // Esperando conexión
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.print("Conectado a ");
  Serial.println(ssid);
  Serial.print(" direccin IP: ");
  Serial.println(WiFi.localIP());
  WiFi.setAutoReconnect(true);
  WiFi.persistent(true);

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(200, "text/plain", "<meta http-equiv=\"refresh\" content=\"0; URL='update'\" />");
  });

  AsyncElegantOTA.begin(&server);    // Start AsyncElegantOTA
  server.begin();
  Serial.println("Servidor HTTP iniciado");

  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  printLocalTime();

}

void loop(void) {
  int segundos, minutos, horas;
  int control=0;
  getLocalTime(&timeinfo);
  segundos=timeinfo.tm_sec;
  minutos=timeinfo.tm_min;
  horas=timeinfo.tm_hour;

  if(segundos%15==0)
  {
    if(segundos==0)
    {
      Serial.println("registro");
      control=1;
    }

    if(WiFi.status()== WL_CONNECTED){
      String ip=WiFi.localIP().toString();
      char hora[20];
      strftime(hora, 20, "%Y-%m-%d %H:%M:%S", &timeinfo);
      String httpRequestData = "temperatura=10.3&humedad=80.6&presion=934.3&lluvia1m=15&lluvia1h=58&viento1m=17&viento1h=134&racha=0.023&veleta=128&IP="+ip+"&hora="+hora+"&control="+control;
      client.setInsecure();
      HTTPClient https;
      https.begin(client, servidor);
      https.addHeader("Content-Type", "application/x-www-form-urlencoded");
      Serial.print("httpRequestData: ");
      Serial.println(httpRequestData);
      int httpResponseCode = https.POST(httpRequestData);
      if (httpResponseCode>0) {
        Serial.print("HTTP Response code: ");
        Serial.println(httpResponseCode);
      }
      else {
        Serial.print("Error code: ");
        Serial.println(httpResponseCode);
      }
      https.end();
    }
    else {
      Serial.println("WiFi Disconnected");
      WiFi.begin(ssid, password);
    }
  }
  if(horas%4==0)configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  delay(500);  
}
