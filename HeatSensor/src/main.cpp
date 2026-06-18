#include <Arduino.h>
#include <DHT.h>
#include <DHT_U.h>
#include "Arduino_LED_Matrix.h"
#include "WiFiS3.h"
#include "arduino_secrets.h"
#include "ThingSpeak.h"

#define DHTPIN 2     // digitális bemenet sora
#define DHTTYPE    DHT11     // szenzor típus megadás

DHT_Unified dht(DHTPIN, DHTTYPE);  // szenzor létrehozása

char ssid[] = SECRET_SSID;    // wifi azonosítós
char pass[] = SECRET_PASS;    // wifi jelszó
char ssid2[] = SECRET_SSID2;  // pót wifi azonosító
char pass2[] = SECRET_PASS2;  // pót wifi jelszó
unsigned long myChannelNumber = SECRET_CH_ID;         // thingspeak id
const char * myWriteAPIKey = SECRET_WRITE_APIKEY;     // thingspeak api kulcs

int led =  LED_BUILTIN;
int status = WL_IDLE_STATUS;
int connectiontries = 0;
bool wificonnection = true;
WiFiClient client;
ArduinoLEDMatrix matrix; //matrix inicializálás
uint8_t frame[8][12] = { //mátrix reprezentálása 
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};


// put function declarations here:
void listWiFiNetworks(); //elérhető csatornák listázása
void printWifiStatus(); //státusz lekérése
void cls(); //egyedi mező resetelése
void err(); //hiba kijelzése
void szamjegy(int, int); //számjegyeltolása és megjelenítése
bool szam(int);
void upDown(int, int);
void moveToRight(int);
void moveToLeft(int);

void setup() {
  Serial.begin(115200);
  //indításkori kijelzés
  matrix.loadFrame(LEDMATRIX_EMOJI_HAPPY);
  matrix.begin();
  matrix.autoscroll(500);
  matrix.play(true);
  delay(2000);

  // WiFi kapcsolat kezdeményezés
  if (WiFi.status() == WL_NO_MODULE) {
    Serial.println("WiFI modul nem található!");
    wificonnection = false;
  }
  matrix.clear();
  if(wificonnection)
  {
    wificonnection = false;
    String fv = WiFi.firmwareVersion();
    if (fv < WIFI_FIRMWARE_LATEST_VERSION) {
      Serial.println("Kérlek frissítsd a WiFi modul firmwarejét");
    }
    
    
    while (status != WL_CONNECTED && connectiontries < 5) {
      char* selectednet = &ssid[0];
      char* selectedpass = &pass[0];
      do
      {
        matrix.loadSequence(LEDMATRIX_ANIMATION_WIFI_SEARCH);
        matrix.autoscroll(500);
        matrix.play(true);
        Serial.print("Kapcsolódás a ");
        Serial.print(selectednet);
        Serial.print(" WiFi hálózathoz a(z): '");
        Serial.print(selectedpass);
        Serial.println("' jelszó használatával.");
        // Kapcsolódás hálózathoz
        status = WiFi.begin(selectednet, selectedpass);
        
        // Timeout
        for(int i = 0; i < 10; i++)
        {
          if(status == 3)
          {
            wificonnection = true;
            Serial.print("A kapcsolódás a(z) ");
            Serial.print(selectednet);
            Serial.println(" hálózathoz sikeresen megtörtént!");
            matrix.loadFrame(LEDMATRIX_LIKE);
            delay(2000);
            break;
          }
          delay(1000);
        }

        if(status != 3){
          matrix.loadFrame(LEDMATRIX_EMOJI_SAD);
          Serial.print("A kapcsolódás a(z) ");
          Serial.print(selectednet);
          Serial.println(" hálózathoz sikertelen!");
          if(selectednet == ssid2)
          {
            selectednet = ssid;
          }
          else
          {
            selectednet = ssid2;
            selectedpass = pass2;
          }
          delay(2000);
        }
      } while (!wificonnection && selectednet != ssid);
      connectiontries++;
    }
  }
  if(wificonnection)
  {
    Serial.print("IP cím lekérése folyamatban");
    while(!WiFi.localIP())
    {
      Serial.print(".");
      delay(300);
    }
    printWifiStatus();
    ThingSpeak.begin(client);
  }

  // Hőmérséklet szenzor inicializációja
  dht.begin();
  Serial.println(F("DHT11 Szenzor inicializálása"));
}
//tényleg működés loop
void loop() {
  sensors_event_t event;
  dht.temperature().getEvent(&event);
  if (isnan(event.temperature)) {
    Serial.println(F("Hőmérséklet kiolvasása sikertelen!"));
    ThingSpeak.setStatus("Hőmérséklet kiolvasása sikertelen!");
  }
  else {
    Serial.print(F("Hőmérséklet: "));
    Serial.print(event.temperature);
    Serial.println(F("°C"));
    ThingSpeak.setField(1, event.temperature);
    int hom = event.temperature;
    szam(hom); 
  }
  
  int x = ThingSpeak.writeFields(myChannelNumber, myWriteAPIKey);   //Hőmérséklet továbbítása
  //x = 200; sikeres  
  if(x == 200){
    Serial.println("Adatok továbbítása a ThingSpeak felé sikeres");
  }
  else{
    Serial.println("A csatorna frissítése sikertelen. HTTP hibakód: " + String(x));
  }
  delay(60000);   // Egy perc várakozás a következő mérésig
}

// put function definitions here:
void listWiFiNetworks() {
  // Ez a függvény az elérhető WiFi hálózatok kilistázása.
  int numSsid = WiFi.scanNetworks();
  while (numSsid == -1) {
    Serial.println("Nincs elérhető WiFi hálózat!");
    delay(3000);
    numSsid = WiFi.scanNetworks();
  }

  Serial.print("A talált hálózatok száma: ");
  Serial.println(numSsid);

  for (int thisNet = 0; thisNet < numSsid; thisNet++) {
    Serial.print(thisNet + 1);
    Serial.print(".) ");
    Serial.print(WiFi.SSID(thisNet));
    Serial.print("\tJelerősség: ");
    Serial.print(WiFi.RSSI(thisNet));
    Serial.print(" dBm\t Csatorna: ");
    Serial.println(WiFi.channel(thisNet));
  }
}

void printWifiStatus() {
  // Hálózat adatok kijelzése
  Serial.println();
  Serial.print("Hálózati SSID: ");
  Serial.println(WiFi.SSID());
  IPAddress ip = WiFi.localIP();
  Serial.print("IP cím: ");
  Serial.println(ip);
  long rssi = WiFi.RSSI();
  Serial.print("A hálózat jelerőssége: ");
  Serial.print(rssi);
  Serial.println(" dBm");
}

void err() {
//hiba kijelzése
  matrix.clear();
  matrix.loadFrame(LEDMATRIX_DANGER);
}

void szamjegy(int szamjegy, int offset = 0)
{
  //számok reprezentálása az egyedi frameben pontonként
  switch(szamjegy)
  {
    case 0:
      frame[1][5 + offset] = 1;
      frame[1][6 + offset] = 1;
      frame[2][4 + offset] = 1;
      frame[2][7 + offset] = 1;
      frame[3][4 + offset] = 1;
      frame[3][7 + offset] = 1;
      frame[4][4 + offset] = 1;
      frame[4][7 + offset] = 1;
      frame[5][4 + offset] = 1;
      frame[5][7 + offset] = 1;
      frame[6][5 + offset] = 1;
      frame[6][6 + offset] = 1;
      break;

    case 1:
      frame[1][6 + offset] = 1;
      frame[2][5 + offset] = 1;
      frame[2][6 + offset] = 1;
      frame[3][6 + offset] = 1;
      frame[4][6 + offset] = 1;
      frame[5][6 + offset] = 1;
      frame[6][6 + offset] = 1;
      break;

    case 2:
      frame[1][5 + offset] = 1;
      frame[1][6 + offset] = 1;
      frame[2][4 + offset] = 1;
      frame[2][7 + offset] = 1;
      frame[3][7 + offset] = 1;
      frame[4][5 + offset] = 1;
      frame[4][6 + offset] = 1;
      frame[5][4 + offset] = 1;
      frame[6][4 + offset] = 1;
      frame[6][5 + offset] = 1;
      frame[6][6 + offset] = 1;
      frame[6][7 + offset] = 1;
      break;

    case 3:
      frame[1][5 + offset] = 1;
      frame[1][6 + offset] = 1;
      frame[2][4 + offset] = 1;
      frame[2][7 + offset] = 1;
      frame[3][6 + offset] = 1;
      frame[4][7 + offset] = 1;
      frame[5][4 + offset] = 1;
      frame[5][7 + offset] = 1;
      frame[6][5 + offset] = 1;
      frame[6][6 + offset] = 1;
      break;

    case 4:
      frame[1][6 + offset] = 1;
      frame[2][5 + offset] = 1;
      frame[3][4 + offset] = 1;
      frame[3][6 + offset] = 1;
      frame[4][4 + offset] = 1;
      frame[4][5 + offset] = 1;
      frame[4][6 + offset] = 1;
      frame[4][7 + offset] = 1;
      frame[5][6 + offset] = 1;
      frame[6][6 + offset] = 1;
      break;

    case 5:
      frame[1][4 + offset] = 1;
      frame[1][5 + offset] = 1;
      frame[1][6 + offset] = 1;
      frame[1][7 + offset] = 1;
      frame[2][4 + offset] = 1;
      frame[3][4 + offset] = 1;
      frame[3][5 + offset] = 1;
      frame[3][6 + offset] = 1;
      frame[4][7 + offset] = 1;
      frame[5][4 + offset] = 1;
      frame[5][7 + offset] = 1;
      frame[6][5 + offset] = 1;
      frame[6][6 + offset] = 1;
      break;

    case 6:
      frame[1][5 + offset] = 1;
      frame[1][6 + offset] = 1;
      frame[2][4 + offset] = 1;
      frame[3][4 + offset] = 1;
      frame[3][5 + offset] = 1;
      frame[3][6 + offset] = 1;
      frame[4][4 + offset] = 1;
      frame[4][7 + offset] = 1;
      frame[5][4 + offset] = 1;
      frame[5][7 + offset] = 1;
      frame[6][5 + offset] = 1;
      frame[6][6 + offset] = 1;
      break;

    case 7:
      frame[1][4 + offset] = 1;
      frame[1][5 + offset] = 1;
      frame[1][6 + offset] = 1;
      frame[1][7 + offset] = 1;
      frame[2][7 + offset] = 1;
      frame[3][6 + offset] = 1;
      frame[4][5 + offset] = 1;
      frame[5][5 + offset] = 1;
      frame[6][5 + offset] = 1;
      break;

    case 8:
      frame[1][5 + offset] = 1;
      frame[1][6 + offset] = 1;
      frame[2][4 + offset] = 1;
      frame[2][7 + offset] = 1;
      frame[3][5 + offset] = 1;
      frame[3][6 + offset] = 1;
      frame[4][4 + offset] = 1;
      frame[4][7 + offset] = 1;
      frame[5][4 + offset] = 1;
      frame[5][7 + offset] = 1;
      frame[6][5 + offset] = 1;
      frame[6][6 + offset] = 1;
      break;

    case 9:
      frame[1][5 + offset] = 1;
      frame[1][6 + offset] = 1;
      frame[2][4 + offset] = 1;
      frame[2][7 + offset] = 1;
      frame[3][4 + offset] = 1;
      frame[3][7 + offset] = 1;
      frame[4][5 + offset] = 1;
      frame[4][6 + offset] = 1;
      frame[4][7 + offset] = 1;
      frame[5][7 + offset] = 1;
      frame[6][4 + offset] = 1;
      frame[6][5 + offset] = 1;
      frame[6][6 + offset] = 1;
      break;
  }
}

bool szam(int szam) {
  // számok kiírása
  // méret ellenőrzés
  cls();
  if(szam < 0 || szam > 199)
  {
    err();
    return false;
  }
  else if(szam < 10)
  {
    szamjegy(szam);
    matrix.renderBitmap(frame, 8, 12);
    return true;
  }
  else if (szam < 100)
  {
    int szamjegy1 = szam / 10;
    int szamjegy2 = szam % 10;
    szamjegy(szamjegy1, -2);

    if(szamjegy1 == 1)
    {  
      if(szamjegy2 == 1)
      {
        szamjegy(szamjegy2, 1);
      }
      else
      {
        szamjegy(szamjegy2, 2);
      }
      matrix.renderBitmap(frame, 8, 12);
      return true;
    }
    else
    {
      if(szamjegy2 == 1)
      {
        szamjegy(szamjegy2, 2);
      }
      else
      {
        szamjegy(szamjegy2, 3);
      }
      matrix.renderBitmap(frame, 8, 12);
      return true;
    }
  }
  else
  {
    int szamjegy2 = (szam - 100) / 10;
    int szamjegy3 = (szam - 100) % 10;
    szamjegy(szamjegy2, -1);
  
    if(szamjegy2 == 1)
    {  
      szamjegy(1, -4);
      if(szamjegy3 == 1)
      {
        szamjegy(szamjegy3, 2);
      }
      else
      {
        szamjegy(szamjegy3, 3);
      }
      matrix.renderBitmap(frame, 8, 12);
      return true;
    }
    else
    {
      szamjegy(1, -5);
      if(szamjegy3 == 1)
      {
        szamjegy(szamjegy3, 3);
      }
      else
      {
        szamjegy(szamjegy3, 4);
      }
      matrix.renderBitmap(frame, 8, 12);
      return true;
    }
  }
}

void cls() {
  //frame kiürítése
  for(int sor = 0; sor < 8; sor++)
  {
    for(int oszlop = 0; oszlop < 12; oszlop++)
    {
      frame[sor][oszlop] = 0;
    }
  }
  matrix.renderBitmap(frame, 8, 12);
}
