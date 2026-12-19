// Step 9: upload once with DEVICE_ROLE 'A', and once with 'B'.
// Classic ESP32-WROOM-32, Arduino ESP32 core 3.x.
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <esp_random.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "radioframe.h"

#define DEVICE_ROLE 'A' // CHANGE TO 'B' for the second board
static_assert(DEVICE_ROLE == 'A' || DEVICE_ROLE == 'B', "Role must be A or B");
constexpr int GREEN_LED = 25, YELLOW_LED = 26, RED_LED = 27, BUTTON_PIN = 32;
constexpr int OLED_SDA = 21, OLED_SCL = 22, OLED_ADDR = 0x3C;
constexpr uint8_t CHANNEL = 1;
constexpr uint32_t PROBE_INTERVAL = 1000, PROBE_TIMEOUT = 800, MESSAGE_TIMEOUT = 1600;
constexpr uint32_t LINK_TIMEOUT = 3500;
Adafruit_SSD1306 display(128, 64, &Wire, -1);
bool oledReady = false, radioReady = false, paired = false;
uint8_t myMac[6] = {}, peerMac[6] = {};
QueueHandle_t rxQueue = nullptr;
struct RxEvent {
    uint8_t sender[6];
    int8_t rssi;
    uint16_t length;
    uint8_t data[CR9::MaxFrame];
};
uint32_t probesSent = 0, probesAcked = 0, probesReceived = 0;
uint32_t probeCounter = 0, pendingProbe = 0, probeStarted = 0;
uint32_t pendingMessage = 0, messageStarted = 0;
uint32_t lastProbe = 0, lastRx = 0, lastStats = 0, lastDisplay = 0;
bool heardPeer = false;
int lastRSSI = -100;
bool countScreen = false, buttonState = HIGH, buttonRaw = HIGH;
uint32_t buttonChanged = 0;
char lineBuffer[513];
size_t lineLength = 0;
bool discardLine = false;

void printMac(const uint8_t *mac) {
    for (int i=0; i<6; ++i) Serial.printf("%02X", unsigned(mac[i]));
}
void printHello() {
    Serial.printf("HELLO,1,%c,", DEVICE_ROLE);
    printMac(myMac);
    Serial.printf(",%d\n", radioReady ? 1 : 0);
}
void errorFrame(const char *status) { Serial.printf("ERR,1,%c,%s\n", DEVICE_ROLE, status); }
void txResult(uint32_t id, const char *status) {
    Serial.printf("TX,1,%c,%lu,%s\n", DEVICE_ROLE, (unsigned long)id, status);
}
bool activeLink() {
    return paired && heardPeer && uint32_t(millis()-lastRx) < LINK_TIMEOUT;
}
void publishStats() {
    // Counts since successful new pairing. Probe attempts with no ACK count as loss.
    const bool active = activeLink();
    Serial.printf("STAT,1,%c,%d,%lu,%lu,%lu,", DEVICE_ROLE, paired ? 1 : 0,
                  (unsigned long)probesSent, (unsigned long)probesAcked,
                  (unsigned long)probesReceived);
    if (active) Serial.print(lastRSSI); else Serial.print("NA");
    Serial.printf(",%d\n", active ? 1 : 0);
}
void resetLink() {
    if (pendingMessage) txResult(pendingMessage, "ERROR");
    pendingMessage = pendingProbe = 0;
    probesSent = probesAcked = probesReceived = 0;
    heardPeer = false; lastRSSI = -100; lastRx = 0;
    lastProbe = millis();
    if (rxQueue) xQueueReset(rxQueue);
}
void pairWith(const uint8_t *candidate) {
    if (!radioReady || !CR9::unicastMac(candidate) || memcmp(candidate,myMac,6)==0) {
        Serial.printf("PAIR,1,%c,ERROR\n", DEVICE_ROLE); return;
    }
    if (paired && memcmp(candidate, peerMac, 6) == 0) {
        Serial.printf("PAIR,1,%c,OK\n", DEVICE_ROLE); publishStats(); return;
    }
    if (paired && esp_now_del_peer(peerMac) != ESP_OK) {
        Serial.printf("PAIR,1,%c,ERROR\n", DEVICE_ROLE); return;
    }
    paired = false;
    resetLink();
    esp_now_peer_info_t peer = {};
    memcpy(peer.peer_addr, candidate, 6);
    peer.channel = CHANNEL;
    peer.ifidx = WIFI_IF_STA;
    peer.encrypt = false; // Educational lab link, not a secure/private channel.
    if (esp_now_add_peer(&peer) != ESP_OK) {
        Serial.printf("PAIR,1,%c,ERROR\n", DEVICE_ROLE); publishStats(); return;
    }
    memcpy(peerMac, candidate, 6); paired = true;
    Serial.printf("PAIR,1,%c,OK\n", DEVICE_ROLE);
    publishStats();
}
bool sendRadio(uint8_t type, uint32_t id, const uint8_t *payload = nullptr, size_t n = 0) {
    if (!radioReady || !paired) return false;
    uint8_t bytes[CR9::MaxFrame];
    size_t len = CR9::encode(type, id, payload, n, bytes, sizeof(bytes));
    return len && esp_now_send(peerMac, bytes, len) == ESP_OK;
}
// Called by Wi-Fi task. Copy only; radio sends, Serial and OLED belong to loop().
void onDataRecv(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
    if (!info || !info->src_addr || !info->rx_ctrl || !data ||
        len < int(CR9::HeaderSize) || len > int(CR9::MaxFrame) || !rxQueue) return;
    RxEvent event = {};
    memcpy(event.sender, info->src_addr, 6);
    event.rssi = info->rx_ctrl->rssi;
    event.length = uint16_t(len);
    memcpy(event.data, data, len);
    // If queue is full, the dropped radio packet simply will not receive an app ACK.
    xQueueSend(rxQueue, &event, 0);
}
void processRadio() {
    if (!rxQueue) return;
    RxEvent event;
    for (int count=0; count<12 && xQueueReceive(rxQueue,&event,0)==pdTRUE; ++count) {
        if (!paired || memcmp(event.sender, peerMac, 6) != 0) continue;
        CR9::Frame packet;
        if (!CR9::decode(event.data, event.length, packet)) continue;
        heardPeer = true; lastRSSI = event.rssi; lastRx = millis();
        switch (packet.type) {
        case CR9::Probe:
            ++probesReceived;
            sendRadio(CR9::ProbeAck, packet.id);
            break;
        case CR9::ProbeAck:
            if (pendingProbe && packet.id == pendingProbe &&
                uint32_t(millis()-probeStarted) < PROBE_TIMEOUT) {
                ++probesAcked; pendingProbe = 0;
            }
            break;
        case CR9::Message:
            Serial.printf("RX,1,%c,%lu,", DEVICE_ROLE, (unsigned long)packet.id);
            for (int i=0; i<packet.length; ++i) Serial.printf("%02X", unsigned(packet.payload[i]));
            Serial.println();
            sendRadio(CR9::MessageAck, packet.id);
            break;
        case CR9::MessageAck:
            if (pendingMessage && packet.id == pendingMessage &&
                uint32_t(millis()-messageStarted) < MESSAGE_TIMEOUT) {
                txResult(pendingMessage, "ACKED"); pendingMessage = 0;
            }
            break;
        }
    }
}
bool parseId(const char *s, uint32_t &id) {
    if (!s || !*s) return false;
    uint64_t n = 0;
    for (const char *p=s; *p; ++p) {
        if (*p < '0' || *p > '9') return false;
        n = n*10 + (*p-'0');
        if (n > UINT32_MAX) return false;
    }
    id = uint32_t(n); return id != 0;
}
void handleCommand(char *line) {
    if (strcmp(line,"INFO")==0) { printHello(); publishStats(); return; }
    if (strncmp(line,"PAIR,",5)==0) {
        uint8_t candidate[6]; size_t n;
        if (!CR9::fromHex(line+5,strlen(line+5),candidate,sizeof(candidate),n) || n!=6) {
            Serial.printf("PAIR,1,%c,ERROR\n", DEVICE_ROLE); return;
        }
        pairWith(candidate); return;
    }
    if (strncmp(line,"SEND,",5)==0) {
        char *comma = strchr(line+5, ',');
        if (!comma) { errorFrame("BAD_SEND"); return; }
        *comma = '\0';
        uint32_t id = 0;
        if (!parseId(line+5,id)) { errorFrame("BAD_ID"); return; }
        uint8_t payload[CR9::MaxMessage]; size_t n;
        if (!CR9::fromHex(comma+1,strlen(comma+1),payload,sizeof(payload),n)) {
            txResult(id,"ERROR"); return;
        }
        if (!radioReady || !paired) { txResult(id,"NOT_PAIRED"); return; }
        if (pendingMessage) { txResult(id,"BUSY"); return; }
        if (!sendRadio(CR9::Message,id,payload,n)) { txResult(id,"ERROR"); return; }
        pendingMessage=id; messageStarted=millis();
        return;
    }
    errorFrame("UNKNOWN_COMMAND");
}
void processSerial() {
    // Bound per-loop work; a partial line waits for its newline.
    for (int count=0; count<512 && Serial.available(); ++count) {
        const char c = char(Serial.read());
        if (c=='\n') {
            if (!discardLine && lineLength) {
                if (lineBuffer[lineLength-1]=='\r') --lineLength;
                lineBuffer[lineLength]='\0';
                if (lineLength) handleCommand(lineBuffer);
            }
            lineLength=0; discardLine=false;
        } else if (!discardLine) {
            if (lineLength >= sizeof(lineBuffer)-1 || c=='\0') {
                discardLine=true; lineLength=0; errorFrame("BAD_SERIAL_LINE");
            } else lineBuffer[lineLength++]=c;
        }
    }
}
void serviceProbes() {
    const uint32_t now = millis();
    if (pendingProbe && uint32_t(now-probeStarted)>=PROBE_TIMEOUT) pendingProbe=0;
    if (pendingMessage && uint32_t(now-messageStarted)>=MESSAGE_TIMEOUT) {
        txResult(pendingMessage,"TIMEOUT"); pendingMessage=0;
    }
    if (!paired || !radioReady || pendingProbe || pendingMessage ||
        uint32_t(now-lastProbe)<PROBE_INTERVAL) return;
    lastProbe=now;
    if (++probeCounter==0) ++probeCounter;
    // Prevent count overflow in extremely long sessions.
    if (probesSent==UINT32_MAX) { probesSent=0; probesAcked=0; }
    ++probesSent;
    if (sendRadio(CR9::Probe,probeCounter)) {
        pendingProbe=probeCounter; probeStarted=now;
    }
}
void updateIndicators() {
    const uint32_t now=millis();
    const bool raw=digitalRead(BUTTON_PIN);
    if (raw!=buttonRaw) { buttonRaw=raw; buttonChanged=now; }
    if (raw!=buttonState && uint32_t(now-buttonChanged)>=30) {
        buttonState=raw;
        if (buttonState==LOW) countScreen=!countScreen;
    }
    if (uint32_t(now-lastDisplay)<500) return;
    lastDisplay=now;
    const bool active=activeLink();
    const bool poor=active && (lastRSSI < -75 ||
        (probesSent>=5 && 100.0*probesAcked/probesSent < 80.0));
    digitalWrite(GREEN_LED, active && !poor);
    digitalWrite(YELLOW_LED, poor);
    digitalWrite(RED_LED, !active);
    if (!oledReady) return;
    display.clearDisplay(); display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE); display.setCursor(0,0);
    display.print("COGNITIVE RADIO "); display.println(char(DEVICE_ROLE));
    display.println("CHANNEL: 1");
    display.print("LINK: ");
    display.println(!radioReady ? "RADIO ERROR" : !paired ? "NOT PAIRED" : active ? "ACTIVE" : "NO SIGNAL");
    if (countScreen) {
        display.print("SENT: "); display.println(probesSent);
        display.print("ACK: "); display.println(probesAcked);
        display.print("RX: "); display.println(probesReceived);
    } else {
        display.print("RSSI: ");
        if (active) { display.print(lastRSSI); display.println(" dBm"); } else display.println("--");
        display.print("PDR: ");
        if (probesSent) { display.print(100.0*probesAcked/probesSent,1); display.println("%"); }
        else display.println("--");
    }
    display.display();
}
void setup() {
    Serial.begin(115200);
    pinMode(GREEN_LED,OUTPUT); pinMode(YELLOW_LED,OUTPUT); pinMode(RED_LED,OUTPUT);
    pinMode(BUTTON_PIN,INPUT_PULLUP);
    digitalWrite(GREEN_LED,LOW); digitalWrite(YELLOW_LED,LOW); digitalWrite(RED_LED,HIGH);
    Wire.begin(OLED_SDA,OLED_SCL);
    Wire.beginTransmission(OLED_ADDR);
    if (Wire.endTransmission()==0) oledReady=display.begin(SSD1306_SWITCHCAPVCC,OLED_ADDR);
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    esp_wifi_get_mac(WIFI_IF_STA,myMac);
    rxQueue=xQueueCreate(12,sizeof(RxEvent));
    if (rxQueue && esp_wifi_set_channel(CHANNEL,WIFI_SECOND_CHAN_NONE)==ESP_OK &&
        esp_now_init()==ESP_OK) {
        radioReady=esp_now_register_recv_cb(onDataRecv)==ESP_OK;
    }
    probeCounter=esp_random();
    printHello();
    if (!radioReady) errorFrame("RADIO_INIT_FAILED");
}
void loop() {
    processRadio();
    processSerial();
    serviceProbes();
    updateIndicators();
    if (uint32_t(millis()-lastStats)>=1000) {
        lastStats=millis(); publishStats();
    }
    delay(2);
}
