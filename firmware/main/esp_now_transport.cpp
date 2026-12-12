#include "esp_now_transport.hpp"

#include <cstdio>
#include <cstring>

#include "esp_check.h"
#include "esp_event.h"
#include "esp_mac.h"
#include "esp_netif.h"
#include "esp_now.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "nvs_flash.h"
#include "sdkconfig.h"

namespace openshd {
namespace {

constexpr char tag[] = "openshd_radio";
constexpr uint8_t rf_channel = 6;
constexpr uint8_t broadcast[] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};

struct Frame {
    uint8_t mac[6];
    char bytes[party_frame_limit];
    size_t length;
};

QueueHandle_t frames{};

std::string agent_id(const uint8_t* mac) {
    char id[13];
    std::snprintf(id, sizeof(id), "%02x%02x%02x%02x%02x%02x",
                  mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    return id;
}

void on_receive(const esp_now_recv_info_t* info, const uint8_t* data, int length) {
    if (length <= 0 || length > static_cast<int>(party_frame_limit)) return;
    Frame frame{};
    std::memcpy(frame.mac, info->src_addr, sizeof(frame.mac));
    std::memcpy(frame.bytes, data, length);
    frame.length = static_cast<size_t>(length);
    // The Wi-Fi task only enqueues bytes. Application state lives on the app task.
    xQueueSend(frames, &frame, 0);
}

}  // namespace

esp_err_t EspNowTransport::start() {
    ESP_RETURN_ON_ERROR(nvs_flash_init(), tag, "NVS initialization");
    ESP_RETURN_ON_ERROR(esp_netif_init(), tag, "network initialization");
    ESP_RETURN_ON_ERROR(esp_event_loop_create_default(), tag, "event loop initialization");
    wifi_init_config_t wifi = WIFI_INIT_CONFIG_DEFAULT();
    ESP_RETURN_ON_ERROR(esp_wifi_init(&wifi), tag, "Wi-Fi initialization");
    ESP_RETURN_ON_ERROR(esp_wifi_set_storage(WIFI_STORAGE_RAM), tag, "Wi-Fi storage");
    ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_STA), tag, "Wi-Fi mode");
    ESP_RETURN_ON_ERROR(esp_wifi_start(), tag, "Wi-Fi start");
    ESP_RETURN_ON_ERROR(esp_wifi_set_ps(WIFI_PS_NONE), tag, "Wi-Fi power save");
    ESP_RETURN_ON_ERROR(esp_wifi_set_channel(rf_channel, WIFI_SECOND_CHAN_NONE), tag, "Wi-Fi channel");
    ESP_RETURN_ON_ERROR(esp_now_init(), tag, "ESP-NOW initialization");
    esp_now_peer_info_t peer{};
    std::memcpy(peer.peer_addr, broadcast, sizeof(broadcast));
    peer.channel = rf_channel;
    peer.ifidx = WIFI_IF_STA;
    ESP_RETURN_ON_ERROR(esp_now_add_peer(&peer), tag, "ESP-NOW broadcast peer");
    frames = xQueueCreate(16, sizeof(Frame));
    if (!frames) return ESP_ERR_NO_MEM;
    ESP_RETURN_ON_ERROR(esp_now_register_recv_cb(on_receive), tag, "ESP-NOW receive callback");
    ready_ = true;
    return ESP_OK;
}

std::string EspNowTransport::agent() const {
    uint8_t mac[6]{};
    if (esp_wifi_get_mac(WIFI_IF_STA, mac) != ESP_OK) esp_read_mac(mac, ESP_MAC_WIFI_STA);
    return agent_id(mac);
}

bool EspNowTransport::send(const Packet& packet) {
    return send_frame(encode_packet(packet));
}

bool EspNowTransport::send(const PartyMessage& message) {
    return send_frame(encode_party(message));
}

bool EspNowTransport::send_frame(std::string_view frame) {
    if (!ready_ || frame.empty() || frame.size() > party_frame_limit) return false;
    return esp_now_send(broadcast, reinterpret_cast<const uint8_t*>(frame.data()), frame.size()) == ESP_OK;
}

void EspNowTransport::poll(App& app) {
    if (!ready_) return;
    Frame frame;
    while (xQueueReceive(frames, &frame, 0)) {
        const std::string_view bytes(frame.bytes, frame.length);
        const auto sender = agent_id(frame.mac);
        if (bytes.substr(0, 4) == "OP1 ") {
            if (const auto message = decode_party(bytes); message && message->sender == sender) app.receive(*message);
            continue;
        }
        const auto packet = decode_packet(bytes);
        if (!packet || packet->sender != sender) continue;
#ifdef CONFIG_OPENSHD_SIMULATOR
        const bool accepted = app.receive(*packet);
        std::printf("RADIO rx event=%s channel=%s target=%s sender=%s session=%u result=%s\n",
                    packet->event == Ptt::begin ? "begin" : "end", channel_name(packet->channel).data(),
                    packet->destination.c_str(), packet->sender.c_str(), static_cast<unsigned>(packet->session),
                    accepted ? "accepted" : "filtered");
#else
        app.receive(*packet);
#endif
    }
}

}  // namespace openshd
