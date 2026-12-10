#include "event_decoders.h"

namespace {
class MchoseKeyboardEventDecoder final : public IHidEventDecoder {
public:
    MchoseKeyboardEventDecoder() {
        // Match the proven Python listener exactly: VID 3837, PID 3033, interface_number == 1.
        // Do not constrain Usage Page / Usage: hidapi's tested script opens every collection on this interface.
        channel_.vid = 0x3837;
        channel_.pids = { 0x3033 };
        channel_.interfaceNumber = 1;
        channel_.minInputLen = 5;
    }

    const wchar_t* Name() const override { return L"MCHOSE K99 V3 battery events (interface 1)"; }
    const EventChannel& Channel() const override { return channel_; }

    std::optional<DeviceSignal> Decode(const std::uint8_t* frame, std::size_t n) const override {
        if (!frame || n < 5) return std::nullopt;
        // Raw hidapi read() data starts with FA. A Windows ReadFile HID report may retain report-id 0.
        const std::size_t offset = frame[0] == 0 && n >= 6 ? 1 : 0;
        if (n < offset + 5 || frame[offset] != 0xFA || frame[offset + 1] != 0xFB ||
            frame[offset + 2] != 0x07 || frame[offset + 3] > 100)
            return std::nullopt;

        DeviceSignal s;
        s.deviceKey = L"mchose:3837:3033";
        s.subject = L"keyboard";
        s.percent = frame[offset + 3];
        s.charging = frame[offset + 4] != 0;
        s.what = L"battery " + std::to_wstring(*s.percent) +
                 (*s.charging ? L"% charging" : L"% not charging");
        return s;
    }

private:
    EventChannel channel_;
};
} // namespace

std::unique_ptr<IHidEventDecoder> MakeMchoseKeyboardEventDecoder() {
    return std::make_unique<MchoseKeyboardEventDecoder>();
}

std::vector<std::unique_ptr<IHidEventDecoder>> HidEventDecoders() {
    std::vector<std::unique_ptr<IHidEventDecoder>> v;
    v.push_back(MakeLogitechEventDecoder());
    v.push_back(MakeMchoseKeyboardEventDecoder());
    return v;
}
