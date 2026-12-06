#include <chrono>
#include <cstdlib>
#include <iostream>
#include <memory>

#include "device/device_manager.hpp"
#include "device/i_device.hpp"
#include "device/oryx_layout.hpp"

#define TEST_ASSERT(cond)                                                                          \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            std::cerr << "ASSERTION FAILED: " #cond << " at " << __FILE__ << ":" << __LINE__       \
                      << "\n";                                                                     \
            std::abort();                                                                          \
        }                                                                                          \
    } while (0)

namespace strata::device {

class MockDevice : public IDevice {
public:
    MockDevice(std::string id, std::string name, DeviceCapability caps)
        : id_(std::move(id))
        , name_(std::move(name))
        , caps_(caps) {}

    [[nodiscard]] std::string id() const override { return id_; }
    [[nodiscard]] DeviceType type() const override { return DeviceType::ZmkRawHid; }
    [[nodiscard]] std::string name() const override { return name_; }
    [[nodiscard]] std::string deviceNode() const override { return "/dev/hidraw_mock"; }
    [[nodiscard]] std::string buildId() const override { return "mock_build"; }
    [[nodiscard]] DeviceCapability capabilities() const override { return caps_; }
    [[nodiscard]] bool isOpen() const override { return isOpen_; }

    bool open() override {
        isOpen_ = true;
        return true;
    }
    void close() override { isOpen_ = false; }
    void poll(std::chrono::milliseconds /*timeout*/) override {}

    bool setLayer(uint8_t layer, bool lock) override {
        lastLayer_ = layer;
        locked_ = lock;
        return true;
    }

    uint8_t lastLayer_{0};
    bool locked_{false};

private:
    std::string id_;
    std::string name_;
    DeviceCapability caps_;
    bool isOpen_{true};
};

} // namespace strata::device

int main() {
    using namespace strata;
    using namespace strata::device;

    std::cout << "Running device manager unit tests...\n";

    auto dev1 = std::make_unique<MockDevice>("corne-0", "Eyelash Corne",
                                             DeviceCapability::ActiveLayerNotify |
                                                 DeviceCapability::ReadableKeymap);
    auto dev2 = std::make_unique<MockDevice>("voyager-0", "ZSA Voyager",
                                             DeviceCapability::ActiveLayerNotify |
                                                 DeviceCapability::ControllableLayer |
                                                 DeviceCapability::LightingControl);

    TEST_ASSERT(dev1->hasCapability(DeviceCapability::ReadableKeymap));
    TEST_ASSERT(!dev1->hasCapability(DeviceCapability::LightingControl));

    TEST_ASSERT(dev2->hasCapability(DeviceCapability::ControllableLayer));
    TEST_ASSERT(dev2->hasCapability(DeviceCapability::LightingControl));
    TEST_ASSERT(!dev2->hasCapability(DeviceCapability::ReadableKeymap));

    TEST_ASSERT(dev2->setLayer(3, true));
    TEST_ASSERT(dev2->lastLayer_ == 3);
    TEST_ASSERT(dev2->locked_ == true);

    // Test sanitizeId
    TEST_ASSERT(DeviceManager::sanitizeId("corne-f6:46:3b:d4:c4:1a") == "corne_f6_46_3b_d4_c4_1a");
    TEST_ASSERT(DeviceManager::sanitizeId("voyager_123") == "voyager_123");
    TEST_ASSERT(DeviceManager::sanitizeId("twindial25_25010001") == "twindial25_25010001");
    TEST_ASSERT(DeviceManager::sanitizeId("") == "device");

    // Test Oryx QMK code to label
    TEST_ASSERT(oryx::qmkCodeToLabel("KC_A") == "A");
    TEST_ASSERT(oryx::qmkCodeToLabel("KC_SPACE") == "SPACE");
    TEST_ASSERT(oryx::qmkCodeToLabel("KC_GRAVE") == "`");
    TEST_ASSERT(oryx::qmkCodeToLabel("KC_ESCAPE") == "ESC");
    TEST_ASSERT(oryx::qmkCodeToLabel("ALL_T") == "HYPER");
    TEST_ASSERT(oryx::qmkCodeToLabel("MEH_T") == "MEH");
    TEST_ASSERT(oryx::qmkCodeToLabel("KC_BSLS") == "\\");
    TEST_ASSERT(oryx::qmkCodeToLabel("KC_SCLN") == ";");
    TEST_ASSERT(oryx::qmkCodeToLabel("KC_LBRC") == "[");
    TEST_ASSERT(oryx::qmkCodeToLabel("KC_RBRC") == "]");
    TEST_ASSERT(oryx::qmkCodeToLabel("CW_TOGG") == "CW");
    TEST_ASSERT(oryx::qmkCodeToLabel("KC_PAGE_UP") == "PGUP");
    TEST_ASSERT(oryx::qmkCodeToLabel("KC_PSCR") == "PRTSC");
    TEST_ASSERT(oryx::qmkCodeToLabel("RGB_MODE_FORWARD") == "EFFECT");
    TEST_ASSERT(oryx::qmkCodeToLabel("KC_LEFT_SHIFT") == "L_SHIFT");
    TEST_ASSERT(oryx::qmkCodeToLabel("KC_RIGHT_SHIFT") == "R_SHIFT");
    TEST_ASSERT(oryx::qmkCodeToLabel("KC_LEFT_CTRL") == "L_CTRL");
    TEST_ASSERT(oryx::qmkCodeToLabel("KC_RIGHT_CTRL") == "R_CTRL");
    TEST_ASSERT(oryx::qmkCodeToLabel("KC_LEFT_ALT") == "L_ALT");
    TEST_ASSERT(oryx::qmkCodeToLabel("KC_RIGHT_ALT") == "R_ALT");
    TEST_ASSERT(oryx::qmkCodeToLabel("KC_LEFT_GUI") == "L_GUI");
    TEST_ASSERT(oryx::qmkCodeToLabel("KC_RIGHT_GUI") == "R_GUI");
    TEST_ASSERT(oryx::qmkCodeToLabel("KC_LGUI") == "L_GUI");
    TEST_ASSERT(oryx::qmkCodeToLabel("KC_RSHIFT") == "R_SHIFT");
    TEST_ASSERT(oryx::qmkCodeToLabel("KC_TRNS") == "▽");

    // Test Oryx layout JSON parser
    const std::string mockOryx = R"({
        "data": {
            "layout": {
                "title": "My Voyager",
                "revision": {
                    "hashId": "test_hash",
                    "title": "rev",
                    "layers": [
                        {
                            "title": "Main",
                            "position": 0,
                            "keys": [
                                {"tap": {"code": "KC_Q"}},
                                {"tap": {"code": "KC_A"}, "hold": {"code": "KC_LGUI"}},
                                {"tap": {"code": "KC_SPACE"}, "hold": {"code": "MO", "layer": 1}},
                                {"tap": {"code": "KC_GRAVE"}, "doubleTap": {"code": "KC_TILD"}}
                            ]
                        },
                        {
                            "title": "Number",
                            "position": 1,
                            "keys": [
                                {"tap": null, "hold": null, "doubleTap": null, "pristine": true},
                                {},
                                {"tap": {"code": "KC_TRANSPARENT"}},
                                {"tap": {"code": "KC_NO"}},
                                {"tap": {"code": "KC_BSPC", "modifiers": {"leftCtrl": true, "leftShift": false}}},
                                {"tap": {"code": "KC_BSPC", "modifiers": {"leftCtrl": true, "leftShift": true}}},
                                {"tap": {"code": "KC_TAB", "modifiers": {"leftCtrl": true, "leftShift": true}}, "customLabel": "Prev TAB"},
                                {"tap": {"code": "KC_C", "modifiers": {"leftCtrl": true}}, "hold": {"code": "MO", "layer": 2}},
                                {"tap": {"code": "KC_LEFT_CTRL"}},
                                {"tap": {"code": "KC_PAGE_UP"}}
                            ]
                        }
                    ]
                }
            }
        }
    })";

    auto parsed = oryx::parseLayoutJson(mockOryx);
    TEST_ASSERT(parsed.has_value());
    TEST_ASSERT(parsed->layers.size() == 2);
    TEST_ASSERT(parsed->layers[0].name == "Main");
    TEST_ASSERT(parsed->bindings.contains(0));
    TEST_ASSERT(parsed->bindings.at(0).size() == 4);
    TEST_ASSERT(parsed->bindings.at(0)[0].primaryLabel == "Q");
    TEST_ASSERT(parsed->bindings.at(0)[0].category == "alpha");
    TEST_ASSERT(parsed->bindings.at(0)[1].primaryLabel == "A");
    TEST_ASSERT(parsed->bindings.at(0)[1].secondaryLabel == "L_GUI");
    TEST_ASSERT(parsed->bindings.at(0)[1].category == "mod");
    TEST_ASSERT(parsed->bindings.at(0)[2].primaryLabel == "SPACE");
    TEST_ASSERT(parsed->bindings.at(0)[2].secondaryLabel == "MO(1)");
    TEST_ASSERT(parsed->bindings.at(0)[2].category == "layer");
    TEST_ASSERT(parsed->bindings.at(0)[3].primaryLabel == "`");
    TEST_ASSERT(parsed->bindings.at(0)[3].secondaryLabel == "~");
    TEST_ASSERT(parsed->bindings.at(0)[3].category == "misc");
    TEST_ASSERT(parsed->bindings.at(0)[3].tooltip == "Tap: `, Double-tap: ~");

    // Layer 1: transparent vs none, modified keycodes, standalone modifiers, nav
    TEST_ASSERT(parsed->bindings.contains(1));
    const auto &l1 = parsed->bindings.at(1);
    TEST_ASSERT(l1.size() == 10);

    // Unset slots -> transparent
    TEST_ASSERT(l1[0].behavior == "trans");
    TEST_ASSERT(l1[0].primaryLabel == "▽");
    TEST_ASSERT(l1[0].tooltip == "▽");
    TEST_ASSERT(l1[1].behavior == "trans");
    TEST_ASSERT(l1[1].primaryLabel == "▽");

    // Explicit transparent
    TEST_ASSERT(l1[2].behavior == "trans");
    TEST_ASSERT(l1[2].primaryLabel == "▽");

    // Explicit KC_NO -> none
    TEST_ASSERT(l1[3].behavior == "none");
    TEST_ASSERT(l1[3].primaryLabel == "---");
    TEST_ASSERT(l1[3].tooltip == "---");

    // LCTL(KC_BSPC)
    TEST_ASSERT(l1[4].behavior == "kp");
    TEST_ASSERT(l1[4].primaryLabel == "BSPC");
    TEST_ASSERT(l1[4].secondaryLabel == "L_CTRL");
    TEST_ASSERT(l1[4].category == "mod");
    TEST_ASSERT(l1[4].tooltip == "L_CTRL+BSPC");

    // LCTL(LSFT(KC_BSPC))
    TEST_ASSERT(l1[5].behavior == "kp");
    TEST_ASSERT(l1[5].primaryLabel == "BSPC");
    TEST_ASSERT(l1[5].secondaryLabel == "L_CTRL+L_SHIFT");
    TEST_ASSERT(l1[5].category == "mod");
    TEST_ASSERT(l1[5].tooltip == "L_CTRL+L_SHIFT+BSPC");

    // Modified key with customLabel
    TEST_ASSERT(l1[6].behavior == "kp");
    TEST_ASSERT(l1[6].primaryLabel == "Prev TAB");
    TEST_ASSERT(l1[6].secondaryLabel == "L_CTRL+L_SHIFT");
    TEST_ASSERT(l1[6].category == "mod");
    TEST_ASSERT(l1[6].tooltip == "Prev TAB (L_CTRL+L_SHIFT+TAB)");

    // Modified tap combined with hold
    TEST_ASSERT(l1[7].behavior == "mo");
    TEST_ASSERT(l1[7].primaryLabel == "L_CTRL+C");
    TEST_ASSERT(l1[7].secondaryLabel == "MO(2)");
    TEST_ASSERT(l1[7].category == "layer");
    TEST_ASSERT(l1[7].tooltip == "Tap: L_CTRL+C, Hold: MO(2)");

    // Standalone modifier
    TEST_ASSERT(l1[8].behavior == "kp");
    TEST_ASSERT(l1[8].primaryLabel == "L_CTRL");
    TEST_ASSERT(l1[8].category == "mod");

    // KC_PAGE_UP -> PGUP / nav
    TEST_ASSERT(l1[9].behavior == "kp");
    TEST_ASSERT(l1[9].primaryLabel == "PGUP");
    TEST_ASSERT(l1[9].category == "nav");

    std::cout << "[PASS] MockDevice capabilities and commands verified\n";
    std::cout << "[PASS] DeviceManager::sanitizeId verified\n";
    std::cout << "[PASS] Oryx layout parser verified\n";
    std::cout << "All device manager tests passed successfully!\n";
    return 0;
}
