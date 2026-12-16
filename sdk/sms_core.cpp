// Master System / Game Gear (SMS Plus) as an emulator-SDK core: the port's
// own glue (../port/sms.cpp, on emu-sdk's compat layer) behind
// emu::sdk::Core. Built twice (sdk/CMakeLists.txt): sms.core and gg.core,
// SMS_CORE_GG for the Game Gear.
#include <cstdio>

#include "emu/sdk.hpp"
#include "sms.hpp"

namespace sdk = emu::sdk;

namespace {

#if defined(SMS_CORE_GG)
constexpr uint16_t kWidth = 160, kHeight = 144;
#else
constexpr uint16_t kWidth = 256, kHeight = 192;
#endif

class SmsCore final : public sdk::Core {
public:
  sdk::Status start(const sdk::LaunchInfo &game) noexcept override {
    if (!game.rom_data || !game.rom_size) {
      return sdk::Status::Unsupported; // (the port reads the ROM from memory)
    }
#if defined(SMS_CORE_GG)
    init_gg(const_cast<uint8_t *>(game.rom_data), game.rom_size);
#else
    init_sms(const_cast<uint8_t *>(game.rom_data), game.rom_size);
#endif
    started_ = true;
    return sdk::Status::Ok;
  }

  void run() noexcept override { run_sms_rom(); }

  void reset() noexcept override { reset_sms(); }

  bool save_state(const char *path) noexcept override { return path && *path && save_sms(path); }

  bool load_state(const char *path) noexcept override { return path && *path && load_sms(path); }

  sdk::Frame frame() noexcept override {
    const auto buffer = get_sms_video_buffer();
    if (buffer.empty()) {
      return {};
    }
    return {reinterpret_cast<const uint16_t *>(buffer.data()), kWidth, kHeight, kWidth};
  }

  void paused(bool) noexcept override {}

  void stop() noexcept override {
    if (started_) {
      deinit_sms();
      started_ = false;
    }
  }

private:
  bool started_ = false;
};

SmsCore s_core;

const sdk::CoreInfo s_info = {
    .size = sizeof(sdk::CoreInfo),
    .sdk_version = sdk::kVersion,
    .name = SMS_CORE_NAME,
    .version = SMS_CORE_VERSION,
    // (as the firmwares named them: _sms.sav, _gg.sav)
    .save_extension = "_" SMS_CORE_NAME ".sav",
    .display_width = kWidth,
    .display_height = kHeight,
    .core = &s_core,
    .settings = nullptr,
    .setting_count = 0,
};

} // namespace

EMU_SDK_CORE(s_info)
