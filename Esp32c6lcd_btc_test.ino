// ESP32-C6 Basic Test Sketch
// Requirements: LovyanGFX, Adafruit NeoPixel, WiFi
//Created by AHughes after hours to reading stupid limited docs

#include <LovyanGFX.hpp>
#include <WiFi.h>
#include <HTTPClient.h>             // Included with Espressif ESP32C6 Dev Module
#include <Adafruit_NeoPixel.h>

#define LCD_BL 22
#define RGB_IO 8
#define NUMPIXELS 1

static const char *symbol= "BTCUSDT";
#define BINANCE_API "https://api.binance.com/api/v3/ticker/price?symbol=" // API call to binance

const char* ssid = "2G_CLARO04";
const char* password = "3714829000";

static float prices=0;
static float openPrices=0;

static uint32_t lastApiMs = 0; // Time of last api call

Adafruit_NeoPixel pixels(NUMPIXELS, RGB_IO, NEO_GRB + NEO_KHZ800); //why is it a WS2812B LED?

// Simple HTTP GET – returns body as String or empty on fail
static String httpGET(const char *url, uint32_t timeoutMs = 3000)
{
    HTTPClient http;
    http.setTimeout(timeoutMs);
    if (!http.begin(url))
        return String();
    int code = http.GET();
    String payload;
    if (code == 200)
        payload = http.getString();
    http.end();
    return payload;
}

// Parse Binance JSON – very small, avoid ArduinoJson for flash size
static bool parsePrice(const String &body, float &out)
{
    int idx = body.indexOf("\"price\":\"");
    if (idx < 0)
        return false;
    idx += 9; // skip to first digit
    int end = body.indexOf('"', idx);
    if (end < 0)
        return false;
    out = body.substring(idx, end).toFloat();
    return true;
}

// Fetch the symbols' current prices
static void fetchPrice()
{
    float focusPrice = prices;
    bool focusUpdate = false;

    float fetched = prices;
    bool ok = false;

    String url = String(BINANCE_API) + symbol;
    Serial.printf("[API] GET %s\n", url.c_str());

    String body = httpGET(url.c_str(), 3000);
    if (!body.isEmpty() && parsePrice(body, fetched))
    {
        Serial.printf("[API] OK  -> %s %.2f\n", symbol, fetched);
        if (openPrices == 0)
            openPrices = fetched; // capture session open once
        lastApiMs = millis();
        ok = true;
    }
    else
    {
        Serial.printf("[API] ERR -> %s\n", symbol);
    }
    if (ok){
      prices = fetched;      
    }

}

class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_ST7789 _panel;
  lgfx::Bus_SPI _bus;
public:
  LGFX() {
    auto bcfg = _bus.config();
    bcfg.spi_host = SPI2_HOST;
    bcfg.spi_mode = 0;
    bcfg.freq_write = 40000000;
    bcfg.spi_3wire = true;
    bcfg.use_lock = true;
    bcfg.dma_channel = SPI_DMA_CH_AUTO;
    bcfg.pin_sclk = 7;
    bcfg.pin_mosi = 6;
    bcfg.pin_miso = -1;
    bcfg.pin_dc   = 15;
    _bus.config(bcfg);
    _panel.setBus(&_bus);

    auto pcfg = _panel.config();
    pcfg.pin_cs   = 14;
    pcfg.pin_rst  = 21;
    pcfg.pin_busy = -1;
    pcfg.panel_width  = 172;
    pcfg.panel_height = 320;
    pcfg.offset_x = 34;
    pcfg.offset_y = 0;
    pcfg.invert = true;
    pcfg.rgb_order = false;
    pcfg.bus_shared = true;
    _panel.config(pcfg);

    setPanel(&_panel);
  }
};

LGFX display;

void setup() {
  Serial.begin(115200);
  pinMode(LCD_BL, OUTPUT);
  analogWrite(LCD_BL, 128);

  display.init();
  display.setRotation(3);
  display.fillScreen(TFT_BLACK);
  display.setTextColor(TFT_GREEN);
  display.setFont(&fonts::Font2);
  display.setCursor(60, 20);
  display.println("ESP32-C6 LCD - BTC ONLINE");

  WiFi.begin(ssid, password);
  display.setCursor(1, 40);
  display.println("Connecting...");
  while (WiFi.status() != WL_CONNECTED) {
    delay(250);
  }

  display.println("WiFi connected!");
  display.println(WiFi.localIP());

  pixels.begin();
  pixels.setPixelColor(0, pixels.Color(0, 255, 0));
  pixels.setBrightness(100); //255 default
  pixels.show();

}

void loop() {
  fetchPrice();
  display.setCursor(110, 110);
  display.println(symbol);
  display.fillRect(110, 130, 200, 15, TFT_BLACK);
  display.setCursor(110, 130);
  display.println(prices);  
  delay(15000);

}