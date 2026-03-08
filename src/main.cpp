/*============================================================================
 *============================================================================
 *
 *  WebRadio  
 * 
 *  https://streamurl.link/s/rtl
 *============================================================================
 *============================================================================*/


/*---------------------------------------------------------------------------
 *  OPTION DE COMPILATION
 *--------------------------------------------------------------------------*/
// @brief ce paramétre pour avoir l'interface WEB
#define WEB

// @brief Version of this program
#define PROGRAMME_VERSION  "v0.1"



/*---------------------------------------------------------------------------
 *  LIBRAIRIES
 *---------------------------------------------------------------------------*/
#include <Arduino.h>

#include "WiFi.h"
#include "Audio.h"

#include <EEPROM.h>
#include "tools.h"
#include <RotaryEncoder.h>
#include <ButtonsMan.h>
#include "SSD1306Wire.h"


/*---------------------------------------------------------------------------
 *  Version
 *---------------------------------------------------------------------------*/

/// @brief Date of this program
#define PROGRAMME_DATE      __DATE__  

/// @brief Date of this program
#define PROGRAMME_TIME      __TIME__  

#define CRC    23


/*---------------------------------------------------------------------------
 *  PIN utilisés 
 *---------------------------------------------------------------------------*/

// #define PIN_I2S_DOUT      25  // DIN connection
// #define PIN_I2S_LRC       26  // Left Right Clock WSEL
// #define PIN_I2S_BCLK      27  // Bit clock

// #define PIN_I2S_DOUT      15   // DIN connection
// #define PIN_I2S_LRC       16   // Left Right Clock = WSEL
// #define PIN_I2S_BCLK      17   // Bit clock

#define PIN_I2S_DOUT      4   // DIN connection
#define PIN_I2S_LRC       5   // Left Right Clock = WSEL
#define PIN_I2S_BCLK      6   // Bit clock

#define PIN_ROT_IN1       12
#define PIN_ROT_IN2       13
#define PIN_MODE          14

// #define PIN_SCL	          20     // 22
// #define PIN_SDA	          21     // 21
#define PIN_SCL	          9     // 22
#define PIN_SDA	          8     // 21

SSD1306Wire display(0x3c, PIN_SDA, PIN_SCL);    // ecran

RotaryEncoder encoder(PIN_ROT_IN1, PIN_ROT_IN2, RotaryEncoder::LatchMode::TWO03);
ButtonsMan buttons;
Audio audio;
String SSID1   = "BoxGnl_5GHz";
String SSID2  = "CnxTTT";
char ssid[50];
String password = "wifiGenotelle";

#define BUTTON_MODE       0
#define MODE_VOLUME       0
#define MODE_STATION      1
#define LOOP_ENCODER      20
#define LOOP_DISPLAY      10000

typedef struct
{
  uint8_t volume = 10;
  int8_t idxStation = 0;
  uint8_t mode = MODE_VOLUME;

  char station[50];
  char title[50];
  char title2[50];
  bool displayToRefresh = true;

} T_PARAM;

T_PARAM param;


/// --------------------------------------------------------------
/// @brief Structure pour gérer l'état servo
typedef struct
{
  String  nom;
  String  url;
} T_STATION;


// -----------------------------------------------------------------
// @brief Listes des stations radio 
// https://doc.ubuntu-fr.org/liste_radio_france
//  https://streamurl.link/s/rtl
T_STATION lStations[] = {
 { "FranceInter",     "http://icecast.radiofrance.fr/franceinter-midfi.mp3" }, // OK
 { "Country 1",       "https://stream.rpr1.de/excountry/mp3-192/" }, // OK
 { "Country 2",       "https://country.stream.laut.fm/country" }, // OK
 { "Country POP",     "http://stream.statsradio.com:8076/stream" }, // OK
 { "Country Music24", "http://countrymusic24.powerstream.de:9000" }, // OK
 { "POP-RADIO",       "https://popradio.stream.laut.fm/popradio" }, // OK
 { "BluesRock",       "https://bluesrock.stream.laut.fm/bluesrock" }, // ???
 { "BBC News",        "https://stream.live.vc.bbcmedia.co.uk/bbc_world_service" }, // OK
 { "FIP",             "http://icecast.radiofrance.fr/fip-midfi.mp3" }, // OK
 { "FIP Reggae",      "http://icecast.radiofrance.fr/fipreggae-midfi.mp3" }, // OK
 { "FIP 1",           "http://direct.fipradio.fr/live/fip-webradio3.mp3" }, // OK
 { "FIP 2",           "http://direct.fipradio.fr/live/fip-webradio7.mp3" }, // OK
 { "FIP Monde",       "https://icecast.radiofrance.fr/fipworld-midfi.mp3" }, // OK
 { "FranceInfo",      "http://direct.franceinfo.fr/live/franceinfo-midfi.mp3" },  // OK
 { "Capital",         "http://vis.media-ice.musicradio.com/CapitalMP3" },  // OK
 { "OUI FM",          "https://ouifm.ice.infomaniak.ch/ouifm-high.mp3" },  // OK
 { "Nostalgie FM",    "https://nostalgie-fm.stream.laut.fm/nostalgie-fm" },    // OK
 { "Nostalgie 70",    "https://streaming.nrjaudio.fm/oug7nsrb92oc?origine=fluxurlradio&aw_0_1st.station=Nostalgie-Rock-70" },  // des coupures périodiquement
 { "Nostalgie 80",    "https://streaming.nrjaudio.fm/ouw8xhsk6j4d?origine=fluxurlradio&aw_0_1st.station=Nostalgie-Rock-80" },  // des coupures périodiquement
 { "Nostalgie 90",    "https://streaming.nrjaudio.fm/ou6pd7xp336f?origine=fluxurlradio&aw_0_1st.station=Nostalgie-Rock-90" },  // des coupures périodiquement
 { "RIRE CHANSONS",   "https://streaming.nrjaudio.fm/ou8o8xgk7oiu" }, // des coupures périodiquement
 { "RTL2",            "https://icecast.rtl2.fr/rtl2-1-44-128" }, // pas de radio : ContentType application/json not supported
 { "RTL",             "https://icecast.rtl.fr/rtl-1-44-128" },             // pas de radio : ContentType application/json not supported
 { "Europe1",         "http://stream.europe1.fr/europe1.mp3" }, //  Ca s' arrete après ~ 20s
};
byte nbStations = sizeof(lStations) / sizeof(T_STATION);   // @brief Nb de servos déclarés

// { "Europe1",       "http://europe1.lmn.fm/europe1.mp3" }, // Ca s' arrete après ~ 18s
//  { "Europe1",         "http://stream.europe1.fr/europe1.mp3" }, //  Ca s' arrete après ~ 20s
// { "RTL",           "http://streaming.radio.rtl.fr/rtl-1-44-128" },             // redirection
 // { "RTL2",          "http://streaming.radio.rtl2.fr/rtl2-1-44-128" }, // Ca s' arrete après ~ 10s
        //  "0n-80s.radionetz.de:8000/0n-70s.mp3",
        // "mediaserv30.live-streams.nl:8000/stream",
        // "www.surfmusic.de/m3u/100-5-das-hitradio,4529.m3u",
        // "stream.1a-webradio.de/deutsch/mp3-128/vtuner-1a",
        // "mp3.ffh.de/radioffh/hqlivestream.aac", //  128k aac
        // "www.antenne.de/webradio/antenne.m3u",
        // "listen.rusongs.ru/ru-mp3-128",
        // "edge.audio.3qsdn.com/senderkw-mp3",
        // "https://stream.srg-ssr.ch/rsp/aacp_48.asx", // SWISS POP

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//=======================================================================================================================
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
void refreshDisplay()
{
  param.displayToRefresh = true;
}

void loopDisplay()
{
  static char buf[50];
  static long lastLoopDisplay = 0;

  if ( (!param.displayToRefresh) && (millis()<(lastLoopDisplay + LOOP_DISPLAY)) )
    return;
  param.displayToRefresh = false;
  lastLoopDisplay = millis();

  display.clear();
  display.setTextAlignment(TEXT_ALIGN_LEFT);
  display.setFont(ArialMT_Plain_16);

  snprintf(buf,20,"%s", lStations[param.idxStation].nom );
  display.drawString(0, 0, buf);

  display.setFont(ArialMT_Plain_10);
  snprintf(buf,40,"%s",param.title);
  display.drawString(0, 22, buf);
  snprintf(buf,40,"%s",param.title2);
  display.drawString(0, 32, buf);

  snprintf(buf,20,"Vol:%d St:%d (%c)",param.volume,param.idxStation, (param.mode==MODE_VOLUME) ? 'V' : 'S');
  display.setFont(ArialMT_Plain_16);
  display.drawString(0, 48, buf);

  display.display();
}


void changeMode()
{
  param.mode = (param.mode==MODE_VOLUME) ? MODE_STATION : MODE_VOLUME;
}


bool estDigit(char c) {
  return (c >= '0' && c<='9');
}

void scanWIFI()
{
  DEBUG1("Scan WIFI ...")
  int n = WiFi.scanNetworks();
  DEBUG1("Scan WIFI done")
  if (n==0) {
    DEBUG1("Aucun réseau WIFI détecté.")
  } else {
    for (int i=0; i<n; i++) {
      DEBUG4(i , WiFi.SSID(i).c_str(), WiFi.RSSI(i), WiFi.channel(i) );
    }
  }
}

bool getSSID(char * ssid)
{
  ssid[0] = 0;
  int n = WiFi.scanNetworks();
  if ( n==0 ) {
    return false;
  }
  for (int i=0; i<n; i++) {
    if ( WiFi.SSID(i) == SSID1 ) {
//      strncpy( ssid, WiFi.SSID(i).c_str() , sizeof(ssid) - 1 );
      strcpy( ssid, WiFi.SSID(i).c_str() );
      DEBUG2("ssid1",ssid);
      return true;
    }
    if ( WiFi.SSID(i) == SSID2 ) {
      strcpy( ssid, WiFi.SSID(i).c_str() );
      DEBUG2("ssid2",ssid);
      return true;
    }
  }
  return false;
}

/*==============================================================
 *
 * Gestion de l' EEPROM
 * 
 *==============================================================*/
// ---------------------------------------------------------------
// @brief initialise l'EEPROM
void setupEEPROM()
{
  EEPROM.begin(512);
}

//------------------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------------------
//     EEPROM functions
//------------------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------------------

//------------------------------------------------------------------------------------------------------------------------
/// @brief  Save a int value `val` EEPROM at address `*paddr`. Increment paddr to the next address to be written
/// @param paddr Pointer to address to save value
/// @param val Value to save
void saveEEPROMInt(int * paddr,uint16_t val) 
{
  EEPROM.put( *paddr ,val);
  *paddr = *paddr + sizeof(val);
}


//------------------------------------------------------------------------------------------------------------------------
/// @brief Read a int value `*pval` EEPROM at address `*paddr`. Increment paddr to the next address to be read
/// @param paddr Pointer to address to read value
/// @param pval Pointer to value to read
/// @param min Min value
/// @param max Max value
/// @return false if value has to be corrected regarding min/max
bool readEEPROMInt(int * paddr,uint16_t * pval,uint16_t min, uint16_t max) 
{
  bool ret = true;
  EEPROM.get( *paddr , *pval);
  *paddr = *paddr + sizeof(uint16_t);

  if (*pval<min) {
    *pval = min;
    ret = false;
  }
    
  if (*pval>max) {
    *pval = max;
    ret = false;
  }
  return ret;
}


//------------------------------------------------------------------------------------------------------------------------
/// @brief  Save a int value `val` EEPROM at address `*paddr`. Increment paddr to the next address to be written
/// @param paddr Pointer to address to save value
/// @param val Value to save
void saveEEPROMByte(int * paddr,byte val) 
{
  EEPROM.put( *paddr ,val);
  *paddr = *paddr + sizeof(val);
}


//------------------------------------------------------------------------------------------------------------------------
/// @brief Read a int value `*pval` EEPROM at address `*paddr`. Increment paddr to the next address to be read
/// @param paddr Pointer to address to read value
/// @param pval Pointer to value to read
/// @param min Min value
/// @param max Max value
/// @return false if value has to be corrected regarding min/max
bool readEEPROMByte(int * paddr,byte * pval,byte min, byte max) 
{
  bool ret = true;
  EEPROM.get( *paddr , *pval);
  *paddr = *paddr + sizeof(byte);

  if (*pval<min) {
    *pval = min;
    ret = false;
  }
    
  if (*pval>max) {
    *pval = max;
    ret = false;
  }
  return ret;
}

// ---------------------------------------------------------------
//  @brief Sauvegarde  dans l'EEPPROM les paramétres stockés en mémoire
//     - position angulaire de toutes les vannes
//     - pause entre chaque degré
// 
void saveParametersToEPPROM()
{
  int addr = 0;
  saveEEPROMByte(&addr, CRC );
  saveEEPROMByte(&addr,(byte) param.volume );
  saveEEPROMByte(&addr,(byte) param.idxStation );
  EEPROM.commit();
}


// ---------------------------------------------------------------
//  @brief charge en mémoire les paramétres stockés dans l'EEPPROM :
//     - position angulaire de toutes les vannes, 
//     - pause entre chaque degré
// 
void readParametersFromEEPROM() 
{
  int addr=0;
  byte val;

  readEEPROMByte(&addr,&val ,0, 255) ;
  if ( val != CRC) {
    saveParametersToEPPROM();
  } else {
    readEEPROMByte(&addr,&val ,0, 21) ;
    param.volume = val;

    readEEPROMByte(&addr,&val ,0, nbStations-1) ;
    param.idxStation = val;
  }

}


void scanI2C() {
  byte error, address;
  int nDevices;

  DEBUG1("I2C Scanning...");
  Wire.setPins(PIN_SDA,PIN_SCL);
  Wire.begin();

  nDevices = 0;
  for(address = 1; address < 127; address++ )
  {
    // The i2c_scanner uses the return value of
    // the Write.endTransmisstion to see if
    // a device did acknowledge to the address.
    Wire.beginTransmission(address);
    error = Wire.endTransmission();

    if (error == 0)
    {
      Serial.print("I2C device found at address 0x");
      if (address<16)
        Serial.print("0");
      Serial.print(address,HEX);
      Serial.println("  !");

      nDevices++;
    }
    else if (error==4)
    {
      Serial.print("Unknown error at address 0x");
      if (address<16)
        Serial.print("0");
      Serial.println(address,HEX);
    }
  }
  if (nDevices == 0)
    Serial.println("No I2C devices found\n");
  else
    Serial.println("done\n");

  delay(5000);           // wait 5 seconds for next scan
}



/*==============================================================
 *
 * SETUP
 * 
 *==============================================================*/
void setup() 
{

  Serial.begin(115200);
  while (! Serial);

  DEBUG1("------------------------------------------------------");
  DEBUG1("------------------------------------------------------");
  DEBUG1("SETUP ...");
  DEBUG1("------------------------------------------------------");

  audio.setPinout(PIN_I2S_BCLK, PIN_I2S_LRC, PIN_I2S_DOUT);
  audio.setVolume(0); 

  // init EEPROM
  DEBUG1("  EEPROM...");
  EEPROM.begin(512);

  // audio.changeMaxBlockSize()

  DEBUG1("  readParametersFromEEPROM...");
  readParametersFromEEPROM();

  DEBUG1("  Display ...");
  // DEBUG2("SDA",SDA);  // 8
  // DEBUG2("SCL",SCL);  // 9
  // scanI2C();

  display.init();
  display.flipScreenVertically();

  display.clear();
  display.setTextAlignment(TEXT_ALIGN_LEFT);

  display.setFont(ArialMT_Plain_16);
  display.drawString(0, 0, "WebRadio RICO");
  display.display();

  buttons.add(BUTTON_MODE,"mode",PIN_MODE);

  // scanWIFI();

  WiFi.disconnect();
  WiFi.mode(WIFI_STA);
  if ( ! getSSID(ssid) ) {
    DEBUG1("NO WIFI")
    display.clear();
    display.setFont(ArialMT_Plain_16);
    display.drawString(0, 0, "NO WIFI !");
    display.display();
    delay(5000);
  } else {
    display.clear();
    display.setFont(ArialMT_Plain_10);
    display.drawString(0, 0, ssid);
    display.display();
    delay(1000);

    WiFi.begin( ssid, password.c_str() );
    DEBUG2("  WIFI connexion ...", ssid );
    while (WiFi.status() != WL_CONNECTED) {
      Serial.print(".");
      delay(1500);
      DEBUG1("  WIFI connexion OK.");
    }
  }

  DEBUG2("Nb stations:",nbStations);
  audio.setVolume(param.volume); // 0...21
  audio.connecttohost( lStations[param.idxStation].url.c_str() );

  DEBUG1("setup OK.");
  DEBUG1("------------------------------------------------------");
}


void volumeDec()
{
  if (param.volume>0)
    param.volume--;
  audio.setVolume(param.volume); 
  DEBUG2("Volume:",param.volume);
  saveParametersToEPPROM();
}

void volumeInc()
{
  if (param.volume<21)
    param.volume++;
  audio.setVolume(param.volume); 
  DEBUG2("Volume:",param.volume);
  saveParametersToEPPROM();
}

void setStation()
{
  DEBUG3("Station",param.idxStation,lStations[param.idxStation].url.c_str());
  param.station[0] = 0;
  param.title[0] = 0;
  param.title2[0] = 0;
  audio.connecttohost( lStations[param.idxStation].url.c_str() );
}

void stationDec()
{
  param.idxStation--;
  if (param.idxStation<0)
    param.idxStation = nbStations-1;
  saveParametersToEPPROM();
  setStation();
}

void stationInc()
{
  param.idxStation++;
  if (param.idxStation>=nbStations)
    param.idxStation = 0;
  saveParametersToEPPROM();
  setStation();
}


void info()
{
  DEBUG1(" --------- INFO --------");
  for (int i=0; i<nbStations; i++) {
    DEBUG2( i , lStations[i].nom );
  }
  DEBUG1(" ** ");
  DEBUG2("Volume  :", param.volume);
  DEBUG2("Mode    :", param.mode);
  DEBUG2("idx sta :", param.idxStation);
  DEBUG2("Station :", param.station);
  DEBUG2("Titre   :", param.title);
  DEBUG1(" -----------------------");
}


void loopKeyboard()
{
  while (Serial.available()) {
    char inChar = Serial.read();
    // DEBUG1(inChar);
    switch (inChar){
      case '+':
        volumeInc();
        break;

      case '-':
        volumeDec();
        break;

        case '6':
        stationInc();
        break;

      case '4':
        stationDec();
        break;

        case 'i':
        info();
        break;
    }
    refreshDisplay();
  }
}



void loopEncoder()
{
  static unsigned long lastLoopEncoder = 0;
  static int pos = 0;

  if (millis() < (lastLoopEncoder+20) ) {
    return;
  }

  encoder.tick();

  int newPos = encoder.getPosition();
  if (pos != newPos) {
    DEBUG2("pos:",newPos);
    DEBUG2(" dir:",(int)(encoder.getDirection()) );

    refreshDisplay();

    if ( param.mode == MODE_VOLUME) {
      if ( newPos > pos ) 
        volumeInc();
      else
        volumeDec();
    } else {
      if ( newPos > pos ) 
        stationInc();
      else
        stationDec();
    }
    pos = newPos;
  } 
}


void loopButtons()
{
  buttons.loop();
  if ( buttons.isPressed(BUTTON_MODE,true) )  {
    changeMode();
    refreshDisplay();
  }
}


/*==============================================================
 *
 * LOOP
 * 
 *==============================================================*/
void loop() 
{
  loopKeyboard();
  loopEncoder();
  loopDisplay();
  // loopButtons();
  audio.loop();
}


// info        Connect to new host: "http://vis.media-ice.musicradio.com/CapitalMP3"
// info        PSRAM not found, inputBufferSize: 6399 bytes
// info        buffers freed, free Heap: 202432 bytes
// info        Connection has been established in 37 ms, free Heap: 201332 bytes
// setup OK.
// bitrate     128000
// info        icy-name: Capital London
// station     Capital London
// info        MP3Decoder has been initialized, free Heap: 171808 bytes
// lasthost    http://vis.media-ice.musicradio.com/CapitalMP3
// info        stream ready
// info        syncword found at pos 0
// info        Channels: 2
// info        SampleRate: 44100
// info        BitsPerSample: 16
// info        BitRate: 128000
// info        StreamTitle='Zedd feat. Foxes - Clarity'
// streamtitle Zedd feat. Foxes - Clarity
// optional

void audio_showstation(const char *info){
  strncpy(param.station,info,sizeof(param.station));
  DEBUG2("Station:",param.station);
  refreshDisplay();
}

char SEP[]  = " - ";

void audio_showstreamtitle(const char *info){
  if ( (strlen(info)>3) && (estDigit(info[0])) && (estDigit(info[1])) && (estDigit(info[2])) ) {
    param.title[0] = 0;
    param.title2[0] = 0;
  } else {
    char * cp = strstr(info, SEP) ;
    if ( cp == NULL ) {
      strncpy(param.title,info,sizeof(param.title));
      param.title2[0] = 0;
    } else {
      // DEBUG1("ARTISTE+TITRE")
      strncpy(param.title , info, cp - info );
      param.title [cp - info ] = 0;
      strcpy (param.title2 , cp + strlen(SEP) );
    }

  }
  DEBUG2("Titre:",param.title);
  DEBUG2("Titre2:",param.title2);
  refreshDisplay();
}


void audio_info(const char *info){
    Serial.print("info        "); Serial.println(info);
}
void audio_id3data(const char *info){  //id3 metadata
    Serial.print("id3data     ");Serial.println(info);
}
void audio_eof_mp3(const char *info){  //end of file
    Serial.print("eof_mp3     ");Serial.println(info);
}
void audio_showstreaminfo(const char *info){
    Serial.print("streaminfo  ");Serial.println(info);
}

void audio_bitrate(const char *info){
    Serial.print("bitrate     ");Serial.println(info);
}
void audio_commercial(const char *info){  //duration in sec
    Serial.print("commercial  ");Serial.println(info);
}
void audio_icyurl(const char *info){  //homepage
    Serial.print("icyurl      ");Serial.println(info);
}
void audio_lasthost(const char *info){  //stream URL played
    Serial.print("lasthost    ");Serial.println(info);
}
void audio_eof_speech(const char *info){
    Serial.print("eof_speech  ");Serial.println(info);
}