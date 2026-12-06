#include "device/oryx_layout.hpp"

#include <array>
#include <cctype>
#include <curl/curl.h>
#include <iostream>
#include <utility>
#include <vector>

#include "common/logger.hpp"

namespace strata::oryx {

namespace {

size_t curlWriteCallback(void *contents, size_t size, size_t nmemb, void *userp) {
    size_t total = size * nmemb;
    auto *str = static_cast<std::string *>(userp);
    str->append(static_cast<char *>(contents), total);
    return total;
}

std::string mapModifierName(std::string_view name) {
    if (name == "leftCtrl") {
        return "L_CTRL";
    }
    if (name == "leftShift") {
        return "L_SHIFT";
    }
    if (name == "leftAlt") {
        return "L_ALT";
    }
    if (name == "leftGui") {
        return "L_GUI";
    }
    if (name == "rightCtrl") {
        return "R_CTRL";
    }
    if (name == "rightShift") {
        return "R_SHIFT";
    }
    if (name == "rightAlt") {
        return "R_ALT";
    }
    if (name == "rightGui") {
        return "R_GUI";
    }
    return qmkCodeToLabel(name);
}

std::string extractModifiersLabel(const nlohmann::json &actionJson) {
    std::vector<std::string> mods;

    if (actionJson.contains("modifiers") && actionJson["modifiers"].is_object()) {
        const auto &m = actionJson["modifiers"];
        constexpr std::array<std::pair<std::string_view, std::string_view>, 8> modMap{{
            {"leftCtrl", "L_CTRL"},
            {"leftShift", "L_SHIFT"},
            {"leftAlt", "L_ALT"},
            {"leftGui", "L_GUI"},
            {"rightCtrl", "R_CTRL"},
            {"rightShift", "R_SHIFT"},
            {"rightAlt", "R_ALT"},
            {"rightGui", "R_GUI"},
        }};
        for (const auto &[jsonKey, label] : modMap) {
            auto it = m.find(jsonKey);
            if (it != m.end() && it->is_boolean() && it->get<bool>()) {
                mods.emplace_back(label);
            }
        }
    } else if (actionJson.contains("modifier") && actionJson["modifier"].is_string()) {
        std::string modStr = actionJson["modifier"].get<std::string>();
        if (!modStr.empty()) {
            mods.push_back(mapModifierName(modStr));
        }
    }

    std::string result;
    for (size_t i = 0; i < mods.size(); ++i) {
        if (i > 0) {
            result += '+';
        }
        result += mods[i];
    }
    return result;
}

bool isLayerPrefix(std::string_view label) {
    return label.starts_with("MO") || label.starts_with("TG") || label.starts_with("TO");
}

} // namespace

std::string qmkCodeToLabel(std::string_view code) {
    bool hadKcPrefix = false;
    if (code.starts_with("KC_")) {
        code.remove_prefix(3);
        hadKcPrefix = true;
    }
    if (code == "GRAVE" || code == "GRV") {
        return "`";
    }
    if (code == "TILD") {
        return "~";
    }
    if (code == "EXLM") {
        return "!";
    }
    if (code == "AT") {
        return "@";
    }
    if (code == "HASH") {
        return "#";
    }
    if (code == "DLR") {
        return "$";
    }
    if (code == "PERC") {
        return "%";
    }
    if (code == "CIRC") {
        return "^";
    }
    if (code == "AMPR") {
        return "&";
    }
    if (code == "ASTR") {
        return "*";
    }
    if (code == "LPRN") {
        return "(";
    }
    if (code == "RPRN") {
        return ")";
    }
    if (code == "MINUS" || code == "MINS") {
        return "-";
    }
    if (code == "UNDS") {
        return "_";
    }
    if (code == "EQUAL" || code == "EQL") {
        return "=";
    }
    if (code == "PLUS") {
        return "+";
    }
    if (code == "LBRACKET" || code == "LBRC") {
        return "[";
    }
    if (code == "RBRACKET" || code == "RBRC") {
        return "]";
    }
    if (code == "LCBR") {
        return "{";
    }
    if (code == "RCBR") {
        return "}";
    }
    if (code == "BSLASH" || code == "BSLS") {
        return "\\";
    }
    if (code == "PIPE") {
        return "|";
    }
    if (code == "SLASH" || code == "SLSH") {
        return "/";
    }
    if (code == "QUES") {
        return "?";
    }
    if (code == "SCOLON" || code == "SCLN") {
        return ";";
    }
    if (code == "COLON" || code == "COLN") {
        return ":";
    }
    if (code == "QUOTE" || code == "QUOT") {
        return "'";
    }
    if (code == "DQUO" || code == "DQT") {
        return "\"";
    }
    if (code == "COMMA" || code == "COMM") {
        return ",";
    }
    if (code == "DOT") {
        return ".";
    }
    if (code == "LABK" || (hadKcPrefix && code == "LT")) {
        return "<";
    }
    if (code == "RABK" || (hadKcPrefix && code == "GT")) {
        return ">";
    }
    if (code == "SPACE" || code == "SPC") {
        return "SPACE";
    }
    if (code == "TAB") {
        return "TAB";
    }
    if (code == "ENTER" || code == "ENT") {
        return "ENTER";
    }
    if (code == "ESCAPE" || code == "ESC") {
        return "ESC";
    }
    if (code == "BSPC" || code == "BSPACE" || code == "BACKSPACE") {
        return "BSPC";
    }
    if (code == "DELETE" || code == "DEL") {
        return "DEL";
    }
    if (code == "HOME") {
        return "HOME";
    }
    if (code == "END") {
        return "END";
    }
    if (code == "PGUP" || code == "PAGE_UP") {
        return "PGUP";
    }
    if (code == "PGDOWN" || code == "PGDN" || code == "PAGE_DOWN") {
        return "PGDN";
    }
    if (code == "LEFT") {
        return "LEFT";
    }
    if (code == "RIGHT") {
        return "RIGHT";
    }
    if (code == "UP") {
        return "UP";
    }
    if (code == "DOWN") {
        return "DOWN";
    }
    if (code == "LCTRL" || code == "LCTL" || code == "LEFT_CTRL") {
        return "L_CTRL";
    }
    if (code == "RCTRL" || code == "RCTL" || code == "RIGHT_CTRL") {
        return "R_CTRL";
    }
    if (code == "LSHIFT" || code == "LSFT" || code == "LEFT_SHIFT") {
        return "L_SHIFT";
    }
    if (code == "RSHIFT" || code == "RSFT" || code == "RIGHT_SHIFT") {
        return "R_SHIFT";
    }
    if (code == "LALT" || code == "LOPT" || code == "LEFT_ALT") {
        return "L_ALT";
    }
    if (code == "RALT" || code == "ROPT" || code == "ALGR" || code == "RIGHT_ALT") {
        return "R_ALT";
    }
    if (code == "LGUI" || code == "LCMD" || code == "LWIN" || code == "LEFT_GUI") {
        return "L_GUI";
    }
    if (code == "RGUI" || code == "RCMD" || code == "RWIN" || code == "RIGHT_GUI") {
        return "R_GUI";
    }
    if (code == "MEH_T") {
        return "MEH";
    }
    if (code == "ALL_T") {
        return "HYPER";
    }
    if (code == "TRANSPARENT" || code == "TRNS") {
        return "▽";
    }
    if (code == "NO") {
        return "---";
    }
    if (code == "AUDIO_MUTE") {
        return "MUTE";
    }
    if (code == "AUDIO_VOL_UP") {
        return "VOL+";
    }
    if (code == "AUDIO_VOL_DOWN") {
        return "VOL-";
    }
    if (code == "MEDIA_PLAY_PAUSE") {
        return "PLAY";
    }
    if (code == "MEDIA_NEXT_TRACK") {
        return "NEXT";
    }
    if (code == "MEDIA_PREV_TRACK") {
        return "PREV";
    }
    if (code == "RGB_TOG") {
        return "RGB";
    }
    if (code == "RGB_VAI") {
        return "BRI+";
    }
    if (code == "RGB_VAD") {
        return "BRI-";
    }
    if (code == "RGB_MOD" || code == "RGB_MODE_FORWARD") {
        return "EFFECT";
    }
    if (code == "CW_TOGG" || code == "CAPS_WORD") {
        return "CW";
    }
    if (code == "CAPS" || code == "CAPSLOCK" || code == "CAPS_LOCK") {
        return "CAPS";
    }
    if (code == "CALCULATOR") {
        return "CALC";
    }
    if (code == "PSCREEN" || code == "PSCR" || code == "PRINT_SCREEN") {
        return "PRTSC";
    }
    if (code == "SYSTEM_POWER") {
        return "PWR";
    }
    if (code == "SYSTEM_SLEEP") {
        return "SLEEP";
    }
    return std::string(code);
}

std::string_view determineCategory(std::string_view label, std::string_view holdLabel) {
    if (!holdLabel.empty()) {
        if (isLayerPrefix(holdLabel)) {
            return "layer";
        }
        return "mod";
    }
    if (isLayerPrefix(label)) {
        return "layer";
    }
    if (label == "CTRL" || label == "SHIFT" || label == "ALT" || label == "GUI" ||
        label == "L_CTRL" || label == "R_CTRL" || label == "L_SHIFT" || label == "R_SHIFT" ||
        label == "L_ALT" || label == "R_ALT" || label == "L_GUI" || label == "R_GUI" ||
        label == "MEH" || label == "HYPER") {
        return "mod";
    }
    if (label.length() == 1) {
        char c = label[0];
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) {
            return "alpha";
        }
        if (c >= '0' && c <= '9') {
            return "number";
        }
    }
    if (label.starts_with('F') && label.length() >= 2 &&
        (std::isdigit(static_cast<unsigned char>(label[1])) != 0)) {
        return "fn";
    }
    if (label == "UP" || label == "DOWN" || label == "LEFT" || label == "RIGHT" ||
        label == "HOME" || label == "END" || label == "PGUP" || label == "PGDN") {
        return "nav";
    }
    if (label == "MUTE" || label == "VOL+" || label == "VOL-" || label == "PLAY" ||
        label == "NEXT" || label == "PREV") {
        return "media";
    }
    return "misc";
}

KeyBinding parseOryxKey(uint8_t pos, const nlohmann::json &keyJson) {
    KeyBinding kb;
    kb.pos = pos;

    std::string customLabel;
    if (keyJson.contains("customLabel") && keyJson["customLabel"].is_string()) {
        customLabel = keyJson["customLabel"].get<std::string>();
    }

    std::string tapCode;
    std::optional<int> tapLayer;
    std::string tapModifiers;
    if (keyJson.contains("tap") && keyJson["tap"].is_object()) {
        const auto &tap = keyJson["tap"];
        if (tap.contains("code") && tap["code"].is_string()) {
            tapCode = tap["code"].get<std::string>();
        }
        if (tap.contains("layer") && tap["layer"].is_number_integer()) {
            tapLayer = tap["layer"].get<int>();
        }
        tapModifiers = extractModifiersLabel(tap);
    }

    std::string holdCode;
    std::optional<int> holdLayer;
    std::string holdModifiers;
    if (keyJson.contains("hold") && keyJson["hold"].is_object()) {
        const auto &hold = keyJson["hold"];
        if (hold.contains("code") && hold["code"].is_string()) {
            holdCode = hold["code"].get<std::string>();
        }
        if (hold.contains("layer") && hold["layer"].is_number_integer()) {
            holdLayer = hold["layer"].get<int>();
        }
        holdModifiers = extractModifiersLabel(hold);
    }

    std::string doubleTapCode;
    std::string doubleTapModifiers;
    if (keyJson.contains("doubleTap") && keyJson["doubleTap"].is_object()) {
        const auto &dt = keyJson["doubleTap"];
        if (dt.contains("code") && dt["code"].is_string()) {
            doubleTapCode = dt["code"].get<std::string>();
        }
        doubleTapModifiers = extractModifiersLabel(dt);
    }

    const bool hasHold = holdLayer.has_value() || !holdCode.empty();
    const bool hasDoubleTap = !doubleTapCode.empty();
    const bool isUnsetSlot = !hasHold && !hasDoubleTap && !tapLayer.has_value() && tapCode.empty();

    std::string baseTapLabel;
    if (tapLayer.has_value()) {
        std::string prefix = tapCode.empty() ? "TO" : qmkCodeToLabel(tapCode);
        baseTapLabel = prefix + "(" + std::to_string(*tapLayer) + ")";
    } else if (!tapCode.empty()) {
        baseTapLabel = qmkCodeToLabel(tapCode);
    }

    // Determine primary label
    if (!customLabel.empty()) {
        kb.primaryLabel = customLabel;
    } else if (!baseTapLabel.empty()) {
        if (!tapModifiers.empty() && (hasHold || hasDoubleTap)) {
            kb.primaryLabel = tapModifiers + "+" + baseTapLabel;
        } else {
            kb.primaryLabel = baseTapLabel;
        }
    } else if (hasHold) {
        kb.primaryLabel = "";
    } else if (isUnsetSlot) {
        // Unassigned key slots in Oryx default to transparent (KC_TRANSPARENT)
        kb.primaryLabel = "▽";
    } else {
        kb.primaryLabel = "---";
    }

    // Determine secondary label
    if (holdLayer.has_value()) {
        std::string prefix = holdCode.empty() ? "MO" : qmkCodeToLabel(holdCode);
        kb.secondaryLabel = prefix + "(" + std::to_string(*holdLayer) + ")";
    } else if (!holdCode.empty()) {
        std::string holdLabel = qmkCodeToLabel(holdCode);
        kb.secondaryLabel = holdModifiers.empty() ? holdLabel : (holdModifiers + "+" + holdLabel);
    } else if (hasDoubleTap) {
        std::string dtLabel = qmkCodeToLabel(doubleTapCode);
        kb.secondaryLabel =
            doubleTapModifiers.empty() ? dtLabel : (doubleTapModifiers + "+" + dtLabel);
    } else if (!tapModifiers.empty()) {
        kb.secondaryLabel = tapModifiers;
    }

    // Behavior representation
    if (hasHold) {
        kb.behavior = holdLayer.has_value() ? "mo" : "mt";
    } else if (tapLayer.has_value()) {
        kb.behavior = "to";
    } else if (tapCode == "KC_TRANSPARENT" || tapCode == "KC_TRNS" || isUnsetSlot) {
        kb.behavior = "trans";
    } else if (tapCode == "KC_NO") {
        kb.behavior = "none";
    } else {
        kb.behavior = "kp";
    }

    const std::string_view categorySecondary = (hasHold || !tapModifiers.empty())
                                                   ? std::string_view(kb.secondaryLabel)
                                                   : std::string_view{};
    kb.category = determineCategory(kb.primaryLabel, categorySecondary);

    if (hasHold) {
        kb.tooltip = "Tap: " + kb.primaryLabel + ", Hold: " + kb.secondaryLabel;
    } else if (hasDoubleTap) {
        kb.tooltip = "Tap: " + kb.primaryLabel + ", Double-tap: " + kb.secondaryLabel;
    } else if (!tapModifiers.empty()) {
        if (!customLabel.empty() && !baseTapLabel.empty()) {
            kb.tooltip = customLabel + " (" + tapModifiers + "+" + baseTapLabel + ")";
        } else {
            kb.tooltip = tapModifiers + "+" + kb.primaryLabel;
        }
    } else {
        kb.tooltip = kb.primaryLabel;
    }

    return kb;
}

std::optional<KeymapData> parseLayoutJson(const std::string &jsonStr) {
    try {
        auto doc = nlohmann::json::parse(jsonStr);
        if (!doc.contains("data") || !doc["data"].contains("layout") ||
            !doc["data"]["layout"].contains("revision") ||
            !doc["data"]["layout"]["revision"].contains("layers")) {
            LOG_ERROR("Invalid Oryx GraphQL response structure");
            return std::nullopt;
        }

        const auto &rev = doc["data"]["layout"]["revision"];
        std::string hashId = rev.value("hashId", "");
        const auto &layersArr = rev["layers"];

        KeymapData data;
        data.deviceName = "ZSA Voyager";
        data.buildId = hashId;
        data.summary.keysPerLayer = 52;
        data.summary.layerCount = static_cast<uint8_t>(layersArr.size());
        data.summary.defaultLayer = 0;
        data.summary.sensorsPerLayer = 0;
        data.summary.buildId = hashId;

        for (const auto &lJson : layersArr) {
            uint8_t pos = static_cast<uint8_t>(lJson.value("position", 0));
            std::string title = lJson.value("title", "Layer " + std::to_string(pos));

            LayerInfo info;
            info.index = pos;
            info.id = pos;
            info.name = title;
            info.isActive = (pos == 0);
            data.layers.push_back(info);

            std::vector<KeyBinding> bindings;
            if (lJson.contains("keys") && lJson["keys"].is_array()) {
                const auto &keysArr = lJson["keys"];
                uint8_t kPos = 0;
                for (const auto &kJson : keysArr) {
                    bindings.push_back(parseOryxKey(kPos++, kJson));
                }
            }
            data.bindings[pos] = std::move(bindings);
        }

        LOG_INFO("Parsed Oryx layout: {} layers, buildId={}", data.layers.size(), data.buildId);
        return data;
    } catch (const std::exception &ex) {
        LOG_ERROR("JSON parse error parsing Oryx layout: {}", ex.what());
        return std::nullopt;
    }
}

std::optional<KeymapData> fetchLayout(std::string_view hashId, std::string_view revisionId) {
    if (hashId.empty()) {
        return std::nullopt;
    }

    CURL *curl = curl_easy_init();
    if (curl == nullptr) {
        LOG_ERROR("Failed to initialize libcurl");
        return std::nullopt;
    }

    nlohmann::json payload;
    payload["query"] =
        "query getLayout($hashId: String!, $revisionId: String!, $geometry: String) { "
        "layout(hashId: $hashId, geometry: $geometry, revisionId: $revisionId) { "
        "title revision { hashId title layers { title position keys } } } }";
    payload["variables"] = {{"hashId", std::string(hashId)},
                            {"revisionId", revisionId.empty() ? "latest" : std::string(revisionId)},
                            {"geometry", "voyager"}};

    std::string requestBody = payload.dump();
    std::string responseBody;

    struct curl_slist *headers = nullptr;
    headers = curl_slist_append(headers, "Content-Type: application/json");

    curl_easy_setopt(curl, CURLOPT_URL, "https://oryx.zsa.io/graphql");
    curl_easy_setopt(curl, CURLOPT_POST, 1L);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, requestBody.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, curlWriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &responseBody);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 6L);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);

    CURLcode res = curl_easy_perform(curl);
    long httpCode = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &httpCode);

    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);

    if (res != CURLE_OK) {
        LOG_WARN("libcurl request failed for hash {}: {}", hashId, curl_easy_strerror(res));
        return std::nullopt;
    }

    if (httpCode != 200) {
        LOG_WARN("Oryx GraphQL API returned HTTP {}: {}", httpCode, responseBody);
        return std::nullopt;
    }

    return parseLayoutJson(responseBody);
}

} // namespace strata::oryx
