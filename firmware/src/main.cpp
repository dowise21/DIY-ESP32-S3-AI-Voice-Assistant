#include <Arduino.h>
#include <WiFi.h>
#include <time.h>

#include "app_state.h"
#include "audio_manager.h"
#include "config.h"
#include "gemini_live_client.h"
#include "oled_eyes.h"
#include "psram_ring_buffer.h"
#include "touch_button.h"

namespace {
AppSharedState   gState;
PsramRingBuffer  gSpeakerRingBuf;
AudioManager     gAudio;
TouchButton      gTouch;
OledEyes         gEyes;
GeminiLiveClient gGemini;

int16_t gMicCaptureBuf[MIC_CHUNK_SAMPLES];
int16_t gSpkPlayBuf[SPK_WRITE_SAMPLES];

bool hasValidCredentials() {
    return (strlen(WIFI_SSID) > 0) &&
           (strcmp(WIFI_SSID, "YOUR_WIFI_24GHZ_SSID") != 0) &&
           (strlen(GEMINI_API_KEY) > 10) &&
           (strcmp(GEMINI_API_KEY, "YOUR_GEMINI_API_KEY_HERE") != 0);
}

bool ensureWiFiConnected(uint32_t timeoutMs = 15000) {
    if (WiFi.status() == WL_CONNECTED) return true;

    gState.setState(RobotState::BOOT, "Ket noi Wi-Fi...");
    Serial.printf("[WiFi] Dang ket noi toi SSID: %s\n", WIFI_SSID);

    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false); // Tắt Wi-Fi Modem Sleep để giảm độ trễ gói âm thanh WebSocket!
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    uint32_t startMs = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - startMs) < timeoutMs) {
        vTaskDelay(pdMS_TO_TICKS(250));
    }

    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("[WiFi] Ket noi Wi-Fi that bai!");
        gState.setState(RobotState::ERROR, "Loi Wi-Fi 2.4GHz");
        return false;
    }

    Serial.printf("[WiFi] Da ket noi! IP: %s\n", WiFi.localIP().toString().c_str());

    // Đồng bộ giờ chuẩn qua NTP giúp xác thực chứng chỉ gốc TLS (X.509) chính xác
    gState.setStatusLine("Dong bo gio TLS...");
    configTime(7 * 3600, 0, "pool.ntp.org", "time.google.com");
    time_t now = time(nullptr);
    uint32_t ntpStart = millis();
    while (now < 1700000000 && (millis() - ntpStart) < 5000) {
        vTaskDelay(pdMS_TO_TICKS(150));
        now = time(nullptr);
    }
    return true;
}

// ----------------------------------------------------------------------------
// TASK 1 (Core 1): Giao diện Mắt Chibi OLED 50FPS & Điều phối Cảm ứng Chạm
// ----------------------------------------------------------------------------
void uiAndControlTask(void* /*param*/) {
    char statusText[28];

    for (;;) {
        TouchEvent ev = gTouch.poll();
        RobotState cur = gState.getState();

        if (ev == TouchEvent::LONG_PRESS) {
            Serial.println("[Control] Nhan giu 2s -> Lam moi phien va dua ve IDLE");
            gGemini.notifyBargeIn();
            gSpeakerRingBuf.clear();
            gAudio.flushSpeakerImmediate();
            gState.setAudioLevel(0.0f);

            if (gGemini.isSocketConnected() && gGemini.isSessionReady()) {
                gState.setState(RobotState::IDLE, "Da huy luot");
            } else {
                gState.setState(RobotState::BOOT, "Ket noi lai AI...");
                gGemini.connect();
            }
        } else if (ev == TouchEvent::SINGLE_TAP) {
            switch (cur) {
                case RobotState::IDLE:
                    if (gGemini.isSocketConnected() && gGemini.isSessionReady()) {
                        Serial.println("[Control] IDLE -> LISTENING (Mo Mic 16kHz)");
                        gAudio.setAmplifierEnabled(false);
                        gState.setTurnComplete(false);
                        gState.setState(RobotState::LISTENING, "Be dang nghe...");
                    } else {
                        gState.setState(RobotState::BOOT, "Ket noi lai AI...");
                        gGemini.connect();
                    }
                    break;

                case RobotState::LISTENING:
                    Serial.println("[Control] LISTENING -> PROCESSING (Khoa Mic + audioStreamEnd)");
                    gState.setAudioLevel(0.0f);
                    gGemini.sendAudioStreamEnd();
                    gState.setState(RobotState::PROCESSING, "Dang suy nghi...");
                    break;

                case RobotState::SPEAKING:
                case RobotState::PROCESSING:
                    // Cơ chế BARGE-IN: Ngắt lời AI tức khắc, dọn sạch loa và thu câu mới ngay!
                    Serial.println("[Control] BARGE-IN! Xoa hang doi loa -> LISTENING");
                    gGemini.notifyBargeIn();
                    gSpeakerRingBuf.clear();
                    gAudio.flushSpeakerImmediate();
                    gState.setAudioLevel(0.0f);
                    gState.setTurnComplete(false);
                    gState.setState(RobotState::LISTENING, "Be nghe cau moi...");
                    break;

                case RobotState::ERROR:
                    Serial.println("[Control] Thu ket noi lai tu trang thai ERROR...");
                    gState.setState(RobotState::BOOT, "Thu ket noi lai...");
                    break;

                default:
                    break;
            }
        }

        // Bảo vệ chống treo ở trạng thái PROCESSING nếu mạng rớt gói
        if (cur == RobotState::PROCESSING && gState.getStateElapsedMs() > PROCESSING_TIMEOUT_MS) {
            Serial.println("[Control] Qua thoi gian cho phan hoi -> Quay ve IDLE");
            gState.setState(RobotState::IDLE, "Cham de noi lai");
        }

        gState.copyStatusLine(statusText, sizeof(statusText));
        gEyes.updateFrame(gState.getState(), gState.getAudioLevel(), statusText);

        vTaskDelay(pdMS_TO_TICKS(UI_FRAME_INTERVAL_MS));
    }
}

// ----------------------------------------------------------------------------
// TASK 2 (Core 0): Luồng Thu/Phát Âm thanh Thời gian thực & Duy trì Kết nối WSS
// ----------------------------------------------------------------------------
void audioAndNetworkTask(void* /*param*/) {
    uint32_t lastReconnectAttemptMs = 0;

    for (;;) {
        if (!hasValidCredentials()) {
            gState.setState(RobotState::ERROR, "Cau hinh secrets.h!");
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }

        // Tự động khôi phục Wi-Fi và phiên Gemini Live WSS khi khởi động hoặc đứt kết nối
        if (WiFi.status() != WL_CONNECTED || !gGemini.isSocketConnected()) {
            uint32_t now = millis();
            if (now - lastReconnectAttemptMs >= WS_RECONNECT_DELAY_MS) {
                lastReconnectAttemptMs = now;
                if (ensureWiFiConnected()) {
                    gState.setState(RobotState::BOOT, "Ket noi Gemini...");
                    gGemini.connect();
                }
            }
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }

        RobotState state = gState.getState();

        if (state == RobotState::LISTENING) {
            // HALF-DUPLEX RX: Chỉ đọc và đẩy PCM 16kHz lên server khi ở LISTENING
            float micRms = 0.0f;
            size_t gotSamples = gAudio.readMicSamples(gMicCaptureBuf, MIC_CHUNK_SAMPLES, &micRms);
            if (gotSamples > 0) {
                gState.setAudioLevel(micRms);
                gGemini.sendRealtimeAudio(gMicCaptureBuf, gotSamples);
            }
        } else {
            // Ở IDLE / PROCESSING / SPEAKING: Khóa gửi Mic tuyệt đối, xả nhẹ DMA giữ sạch mẫu
            gAudio.drainMicDma();

            if (state == RobotState::SPEAKING || state == RobotState::PROCESSING) {
                size_t availBytes = gSpeakerRingBuf.available();
                if (availBytes >= sizeof(int16_t)) {
                    if (state == RobotState::PROCESSING) {
                        gState.setState(RobotState::SPEAKING, "Be dang tra loi...");
                    }

                    size_t maxBytesToRead = SPK_WRITE_SAMPLES * sizeof(int16_t);
                    size_t readBytes = gSpeakerRingBuf.read(
                        reinterpret_cast<uint8_t*>(gSpkPlayBuf),
                        maxBytesToRead
                    );
                    size_t playSamples = readBytes / sizeof(int16_t);

                    if (playSamples > 0) {
                        float spkRms = 0.0f;
                        gAudio.writeSpeakerSamples(gSpkPlayBuf, playSamples, SPK_MASTER_VOLUME, &spkRms);
                        gState.setAudioLevel(spkRms);
                    }
                } else {
                    // Nếu hàng đợi PCM đã cạn và server đã báo kết thúc lượt -> chuyển mượt về IDLE
                    if (gState.isTurnComplete()) {
                        gAudio.setAmplifierEnabled(false);
                        gState.setAudioLevel(0.0f);
                        gState.setTurnComplete(false);
                        gState.setState(RobotState::IDLE, "Cham de tro chuyen");
                        Serial.println("[Audio] Da phat het cau tra loi -> Quay ve IDLE");
                    } else {
                        gState.setAudioLevel(0.0f);
                        vTaskDelay(pdMS_TO_TICKS(10));
                    }
                }
            } else {
                gAudio.setAmplifierEnabled(false);
                gState.setAudioLevel(0.0f);
                vTaskDelay(pdMS_TO_TICKS(15));
            }
        }
    }
}
} // namespace

void setup() {
    Serial.begin(115200);
    delay(300);

    Serial.println("\n=======================================================");
    Serial.println("  DIY ESP32-S3 N16R8 AI Voice Assistant (Gemini Live)  ");
    Serial.println("=======================================================");
    Serial.printf("[Mem] Total Flash : %u MB\n", static_cast<unsigned>(ESP.getFlashChipSize() / (1024 * 1024)));
    Serial.printf("[Mem] Octal PSRAM : %u KB free / %u KB total\n",
                  static_cast<unsigned>(ESP.getFreePsram() / 1024),
                  static_cast<unsigned>(ESP.getPsramSize() / 1024));

    gTouch.begin(PIN_TOUCH_TTP223, TOUCH_ACTIVE_HIGH);
    gEyes.begin();
    gEyes.updateFrame(RobotState::BOOT, 0.0f, "Khoi tao phan cung...");

    if (!gSpeakerRingBuf.init(PSRAM_SPK_RINGBUF_SIZE)) {
        Serial.println("[Fatal] Khong the cap phat Speaker RingBuffer tren PSRAM!");
        gState.setState(RobotState::ERROR, "Loi bo nho PSRAM!");
    }

    if (!gAudio.begin()) {
        gState.setState(RobotState::ERROR, "Loi khoi tao I2S!");
    }

    if (!gGemini.init(&gState, &gSpeakerRingBuf)) {
        gState.setState(RobotState::ERROR, "Loi khoi tao WSS!");
    }

    // Ghim UI & Điều khiển lên Core 1, Luồng Âm thanh & WebSocket lên Core 0
    xTaskCreatePinnedToCore(uiAndControlTask, "UiCtrlTask", 6144, nullptr, 2, nullptr, 1);
    xTaskCreatePinnedToCore(audioAndNetworkTask, "AudioNetTask", 10240, nullptr, 3, nullptr, 0);
}

void loop() {
    // Toàn bộ tác vụ chạy qua 2 FreeRTOS tasks chuyên biệt trên Core 0 & Core 1
    vTaskDelay(pdMS_TO_TICKS(1000));
}
