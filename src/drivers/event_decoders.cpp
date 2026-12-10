#include "event_decoders.h"

namespace {
class MchoseKeyboardEventDecoder final : public IHidEventDecoder {
public:
    MchoseKeyboardEventDecoder(USHORT page, USHORT usage) : page_(page), usage_(usage) {}

    const wchar_t* Name() const override { return L"MCHOSE keyboard battery"; }

    const EventChannel& Channel() const override {
        static EventChannel channels[2];
        static bool initialized = false;
        if (!initialized) {
            channels[0].vid = channels[1].vid = 0x3837;
            channels[0].pids = channels[1].pids = { 0x3033 };
            channels[0].usagePage = 0x0001;
            channels[0].usages = { 0x0000 };
            channels[1].usagePage = 0xFF31;
            channels[1].usages = { 0x0074 };
            channels[0].minInputLen = channels[1].minInputLen = 5;
            initialized = true;
        }
        return page_ == 0x0001 ? channels[0] : channels[1];
    }

    std::optional<DeviceSignal> Decode(const std::uint8_t* frame, std::size_t n) const override {
        if (!frame || n < 5) return std::nullopt;
        // Windows input reports include the leading report-id byte (0) for this unnumbered collection.
        // Some capture paths expose the payload without it, so accept both layouts.
        std::size_t offset = frame[0] == 0 && n >= 6 ? 1 : 0;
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
    USHORT page_;
    USHORT usage_;
};
} // namespace

std::unique_ptr<IHidEventDecoder> MakeMchoseKeyboardEventDecoder(USHORT usagePage, USHORT usage) {
    return std::make_unique<MchoseKeyboardEventDecoder>(usagePage, usage);
}

std::vector<std::unique_ptr<IHidEventDecoder>> HidEventDecoders() {
    std::vector<std::unique_ptr<IHidEventDecoder>> v;
    v.push_back(MakeLogitechEventDecoder());
    v.push_back(MakeMchoseKeyboardEventDecoder(0x0001, 0x0000));
    v.push_back(MakeMchoseKeyboardEventDecoder(0xFF31, 0x0074));
    return v;
}
