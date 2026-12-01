#include <cassert>
#include <cstdlib>
#include <iostream>

#include "decoder/keycode_decoder.hpp"

#define TEST_ASSERT(cond)                                                                          \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            std::cerr << "ASSERTION FAILED: " #cond << " at " << __FILE__ << ":" << __LINE__       \
                      << "\n";                                                                     \
            std::abort();                                                                          \
        }                                                                                          \
    } while (0)

using namespace strata::decoder;

void test_alphas() {
    auto kQ = KeycodeDecoder::decode("key_press", 0x00070014, 0);
    TEST_ASSERT(kQ.primaryLabel == "Q");
    TEST_ASSERT(kQ.secondaryLabel.isEmpty());
    TEST_ASSERT(kQ.category == "alpha");

    auto kA = KeycodeDecoder::decode("key_press", 0x00070004, 0);
    TEST_ASSERT(kA.primaryLabel == "A");

    std::cout << "[PASS] Alpha key decoding\n";
}

void test_home_row_mods() {
    // LGUI + A
    auto kHrm = KeycodeDecoder::decode("home_row_mo", 0x000700e3, 0x00070004);
    TEST_ASSERT(kHrm.primaryLabel == "A");
    TEST_ASSERT(kHrm.secondaryLabel == "L_GUI");
    TEST_ASSERT(kHrm.category == "mod");

    // LSHIFT + F
    auto kHrmShift = KeycodeDecoder::decode("hml", 0x000700e1, 0x00070009);
    TEST_ASSERT(kHrmShift.primaryLabel == "F");
    TEST_ASSERT(kHrmShift.secondaryLabel == "L_SHIFT");
    TEST_ASSERT(kHrmShift.category == "mod");

    // RSHIFT + J
    auto kHrmRShift = KeycodeDecoder::decode("hmr", 0x000700e5, 0x0007000d);
    TEST_ASSERT(kHrmRShift.primaryLabel == "J");
    TEST_ASSERT(kHrmRShift.secondaryLabel == "R_SHIFT");
    TEST_ASSERT(kHrmRShift.category == "mod");

    // Remaining single modifiers (HID usages and pure ZMK bitmasks)
    TEST_ASSERT(KeycodeDecoder::modifierToLabel(0x000700e0) == "L_CTRL");
    TEST_ASSERT(KeycodeDecoder::modifierToLabel(0x000700e1) == "L_SHIFT");
    TEST_ASSERT(KeycodeDecoder::modifierToLabel(0x000700e2) == "L_ALT");
    TEST_ASSERT(KeycodeDecoder::modifierToLabel(0x000700e3) == "L_GUI");
    TEST_ASSERT(KeycodeDecoder::modifierToLabel(0x000700e4) == "R_CTRL");
    TEST_ASSERT(KeycodeDecoder::modifierToLabel(0x000700e5) == "R_SHIFT");
    TEST_ASSERT(KeycodeDecoder::modifierToLabel(0x000700e6) == "R_ALT");
    TEST_ASSERT(KeycodeDecoder::modifierToLabel(0x000700e7) == "R_GUI");

    TEST_ASSERT(KeycodeDecoder::modifierToLabel(0x01) == "L_CTRL");
    TEST_ASSERT(KeycodeDecoder::modifierToLabel(0x02) == "L_SHIFT");
    TEST_ASSERT(KeycodeDecoder::modifierToLabel(0x04) == "L_ALT");
    TEST_ASSERT(KeycodeDecoder::modifierToLabel(0x08) == "L_GUI");
    TEST_ASSERT(KeycodeDecoder::modifierToLabel(0x10) == "R_CTRL");
    TEST_ASSERT(KeycodeDecoder::modifierToLabel(0x20) == "R_SHIFT");
    TEST_ASSERT(KeycodeDecoder::modifierToLabel(0x40) == "R_ALT");
    TEST_ASSERT(KeycodeDecoder::modifierToLabel(0x80) == "R_GUI");

    std::cout << "[PASS] Home-row mod decoding\n";
}

void test_layer_taps() {
    // MO(1) + SPACE (0x2C)
    auto kLt = KeycodeDecoder::decode("layer_tap", 1, 0x0007002c);
    TEST_ASSERT(kLt.primaryLabel == "SPACE");
    TEST_ASSERT(kLt.secondaryLabel == "MO(1)");
    TEST_ASSERT(kLt.category == "layer");

    std::cout << "[PASS] Layer tap decoding\n";
}

void test_special_keys() {
    auto kTrans = KeycodeDecoder::decode("transparent", 0, 0);
    TEST_ASSERT(kTrans.primaryLabel == "▽");

    auto kMute = KeycodeDecoder::decode("key_press", 0x000c00e2, 0);
    TEST_ASSERT(kMute.primaryLabel == "MUTE");
    TEST_ASSERT(kMute.category == "misc");

    auto kCapsWd = KeycodeDecoder::decode("caps_word", 0, 0);
    TEST_ASSERT(kCapsWd.primaryLabel == "CAPS");

    std::cout << "[PASS] Special key decoding\n";
}

void test_sensors() {
    auto sVol = KeycodeDecoder::decodeSensor("inc_dec_kp", 0x000c00e9, 0x000c00ea);
    TEST_ASSERT(sVol.cwLabel == "VOL+");
    TEST_ASSERT(sVol.ccwLabel == "VOL-");
    TEST_ASSERT(sVol.category == "media");

    auto sScroll = KeycodeDecoder::decodeSensor("scroll_encoder", 0, 0);
    TEST_ASSERT(sScroll.cwLabel == "SCRL DN");
    TEST_ASSERT(sScroll.ccwLabel == "SCRL UP");
    TEST_ASSERT(sScroll.category == "nav");

    auto sRgb = KeycodeDecoder::decodeSensor("rgb_encoder", 0, 0);
    TEST_ASSERT(sRgb.cwLabel == "RGB BRI");
    TEST_ASSERT(sRgb.ccwLabel == "RGB BRD");

    std::cout << "[PASS] Sensor decoding\n";
}

void test_hyper_and_meh() {
    // Standalone HYPER keypress: &kp LS(LC(LA(LGUI))) -> 0x070700e3
    auto kHyper = KeycodeDecoder::decode("key_press", 0x070700e3, 0);
    TEST_ASSERT(kHyper.primaryLabel == "HYPER");
    TEST_ASSERT(kHyper.secondaryLabel.isEmpty());
    TEST_ASSERT(kHyper.category == "mod");

    // Standalone MEH keypress: &kp LS(LC(LALT)) -> 0x030700e2
    auto kMeh = KeycodeDecoder::decode("key_press", 0x030700e2, 0);
    TEST_ASSERT(kMeh.primaryLabel == "MEH");
    TEST_ASSERT(kMeh.secondaryLabel.isEmpty());
    TEST_ASSERT(kMeh.category == "mod");

    // Home-row mod MEH + G: &hml LS(LC(LALT)) G -> p1: 0x030700e2, p2: 0x0007000a
    auto kHmlMeh = KeycodeDecoder::decode("hml", 0x030700e2, 0x0007000a);
    TEST_ASSERT(kHmlMeh.primaryLabel == "G");
    TEST_ASSERT(kHmlMeh.secondaryLabel == "MEH");
    TEST_ASSERT(kHmlMeh.category == "mod");

    // Home-row mod MEH + H: &hmr LS(LC(LALT)) H -> p1: 0x030700e2, p2: 0x0007000b
    auto kHmrMeh = KeycodeDecoder::decode("hmr", 0x030700e2, 0x0007000b);
    TEST_ASSERT(kHmrMeh.primaryLabel == "H");
    TEST_ASSERT(kHmrMeh.secondaryLabel == "MEH");
    TEST_ASSERT(kHmrMeh.category == "mod");

    // Pure bitmask MEH and HYPER (MOD_LCTL | MOD_LSFT | MOD_LALT = 0x07, + MOD_LGUI = 0x0F)
    TEST_ASSERT(KeycodeDecoder::modifierToLabel(0x07) == "MEH");
    TEST_ASSERT(KeycodeDecoder::modifierToLabel(0x0F) == "HYPER");

    // Single modifiers via keypress
    auto kLctrl = KeycodeDecoder::decode("key_press", 0x000700e0, 0);
    TEST_ASSERT(kLctrl.primaryLabel == "L_CTRL");
    TEST_ASSERT(kLctrl.category == "mod");

    auto kLshift = KeycodeDecoder::decode("key_press", 0x000700e1, 0);
    TEST_ASSERT(kLshift.primaryLabel == "L_SHIFT");
    TEST_ASSERT(kLshift.category == "mod");

    auto kLalt = KeycodeDecoder::decode("key_press", 0x000700e2, 0);
    TEST_ASSERT(kLalt.primaryLabel == "L_ALT");
    TEST_ASSERT(kLalt.category == "mod");

    auto kLgui = KeycodeDecoder::decode("key_press", 0x000700e3, 0);
    TEST_ASSERT(kLgui.primaryLabel == "L_GUI");
    TEST_ASSERT(kLgui.category == "mod");

    auto kRctrl = KeycodeDecoder::decode("key_press", 0x000700e4, 0);
    TEST_ASSERT(kRctrl.primaryLabel == "R_CTRL");
    TEST_ASSERT(kRctrl.category == "mod");

    auto kRshift = KeycodeDecoder::decode("key_press", 0x000700e5, 0);
    TEST_ASSERT(kRshift.primaryLabel == "R_SHIFT");
    TEST_ASSERT(kRshift.category == "mod");

    auto kRalt = KeycodeDecoder::decode("key_press", 0x000700e6, 0);
    TEST_ASSERT(kRalt.primaryLabel == "R_ALT");
    TEST_ASSERT(kRalt.category == "mod");

    auto kRgui = KeycodeDecoder::decode("key_press", 0x000700e7, 0);
    TEST_ASSERT(kRgui.primaryLabel == "R_GUI");
    TEST_ASSERT(kRgui.category == "mod");

    std::cout << "[PASS] Hyper and Meh decoding\n";
}

void test_label_normalization() {
    // LEFT_* and RIGHT_* -> L_* and R_*
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("LEFT_GUI") == "L_GUI");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("LEFT_ALT") == "L_ALT");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("LEFT_CTRL") == "L_CTRL");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("LEFT_SHIFT") == "L_SHIFT");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("RIGHT_GUI") == "R_GUI");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("RIGHT_ALT") == "R_ALT");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("RIGHT_CTRL") == "R_CTRL");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("RIGHT_SHIFT") == "R_SHIFT");

    // Arrow keys must not be altered
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("LEFT") == "LEFT");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("RIGHT") == "RIGHT");

    // Compact modifier forms
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("LCTRL") == "L_CTRL");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("RCTRL") == "R_CTRL");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("LSHIFT") == "L_SHIFT");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("RSHIFT") == "R_SHIFT");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("LALT") == "L_ALT");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("RALT") == "R_ALT");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("LGUI") == "L_GUI");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("RGUI") == "R_GUI");

    // Symbol shorthand forms
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("BSLS") == "\\");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("SCLN") == ";");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("LBRC") == "[");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("RBRC") == "]");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("CW_TOGG") == "CW");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("LEFT_CTRL+BSLS") == "L_CTRL+\\");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("RIGHT_GUI+SCLN") == "R_GUI+;");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("LEFT_ALT+LBRC") == "L_ALT+[");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("RIGHT_CTRL+RBRC") == "R_CTRL+]");

    // Plain SHIFT must become L_SHIFT or R_SHIFT, never just SHIFT
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("SHIFT") == "L_SHIFT");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("SHIFT", "mt", 0x2209, 0) == "L_SHIFT");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("SHIFT", "mt", 0x320d, 0) == "R_SHIFT");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("SHIFT", "kp", 0x00e1, 0) == "L_SHIFT");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("SHIFT", "kp", 0x00e5, 0) == "R_SHIFT");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("SHIFT", "hmr", 0x000700e5, 0x0007000d) ==
                "R_SHIFT");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("SHIFT", "hml", 0x000700e1, 0x00070009) ==
                "L_SHIFT");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("SHIFT", "mt", 0, 0, "Hold Right Shift") ==
                "R_SHIFT");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("SHIFT", "mt", 0, 0, "Hold Left Shift") ==
                "L_SHIFT");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("SHIFT", "hmr", 0, 0) == "R_SHIFT");

    // Compound labels and idempotency
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("LEFT_CTRL+A") == "L_CTRL+A");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("RIGHT_SHIFT+LEFT_ALT") == "R_SHIFT+L_ALT");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("SHIFT+TAB") == "L_SHIFT+TAB");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("L_SHIFT") == "L_SHIFT");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("R_SHIFT") == "R_SHIFT");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("MEH") == "MEH");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("HYPER") == "HYPER");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("MO(1)") == "MO(1)");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("voyager") == "voyager");
    TEST_ASSERT(KeycodeDecoder::normalizeLabel("").isEmpty());

    std::cout << "[PASS] Label normalization\n";
}

int main() {
    std::cout << "Running decoder tests...\n";
    test_alphas();
    test_home_row_mods();
    test_layer_taps();
    test_special_keys();
    test_sensors();
    test_hyper_and_meh();
    test_label_normalization();
    std::cout << "All decoder tests passed successfully!\n";
    return 0;
}
