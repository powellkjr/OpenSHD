#pragma once

#include "esp_err.h"
#include "openshd/app.hpp"

namespace openshd {

class EspNowTransport final : public Transport {
public:
    esp_err_t start();
    std::string agent() const;
    bool send(const Packet& packet) override;
    bool send(const PartyMessage& message) override;
    void poll(App& app);

private:
    bool send_frame(std::string_view frame);
    bool ready_{};
};

}  // namespace openshd
