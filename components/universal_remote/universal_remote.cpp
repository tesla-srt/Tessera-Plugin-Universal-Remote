#include "universal_remote.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>

namespace esphome {
namespace universal_remote {

static const char *const TAG = "universal_remote";

static const PlatformMap PLAT_ANDROID = {
    "DPAD_UP", "DPAD_DOWN", "DPAD_LEFT", "DPAD_RIGHT", "DPAD_CENTER",
    "VOLUME_UP", "VOLUME_DOWN", "VOLUME_MUTE",
    "BACK", "POWER", "HOME", "MENU",
    "MEDIA_REWIND", "MEDIA_PREVIOUS", "MEDIA_PLAY_PAUSE", "MEDIA_NEXT", "MEDIA_FAST_FORWARD"};

static const PlatformMap PLAT_APPLE = {
    "up", "down", "left", "right", "select",
    "volume_up", "volume_down", "mute",
    "menu", "wakeup", "top_menu", "top_menu",
    "skip_backward", "previous", "play_pause", "next", "skip_forward"};

static const PlatformMap PLAT_ROKU = {
    "up", "down", "left", "right", "select",
    "volume_up", "volume_down", "volume_mute",
    "back", "power", "home", "info",
    "reverse", "replay", "play", "forward", "forward"};

static const PlatformMap PLAT_GENERIC = {
    "up", "down", "left", "right", "select",
    "volume_up", "volume_down", "mute",
    "back", "power", "home", "menu",
    "rewind", "previous", "play_pause", "next", "fast_forward"};

static std::string trim(const std::string &s) {
  size_t start = 0;
  while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
    start++;
  }
  size_t end = s.size();
  while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
    end--;
  }
  return s.substr(start, end - start);
}

static std::string to_lower(std::string s) {
  std::transform(s.begin(), s.end(), s.begin(),
                 [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
  return s;
}

void UniversalRemotePlugin::setup() {
  ESP_LOGI(TAG, "Initialized %s v%s", PLUGIN_ID, PLUGIN_VERSION);
}

const PlatformMap &UniversalRemotePlugin::platform_for(const std::string &name) {
  if (name == "apple_tv") return PLAT_APPLE;
  if (name == "roku") return PLAT_ROKU;
  if (name == "generic") return PLAT_GENERIC;
  return PLAT_ANDROID;  // android_tv and fire_tv
}

ButtonSpec UniversalRemotePlugin::parse_button_token(const std::string &token, const PlatformMap &plat) {
  std::string t = trim(token);
  ButtonSpec spec;
  if (t.empty()) return spec;

  size_t pipe = t.find('|');
  if (pipe != std::string::npos) {
    std::vector<std::string> parts;
    size_t pos = 0;
    while (true) {
      size_t next = t.find('|', pos);
      if (next == std::string::npos) {
        parts.push_back(trim(t.substr(pos)));
        break;
      }
      parts.push_back(trim(t.substr(pos, next - pos)));
      pos = next + 1;
    }
    if (parts.size() >= 2 && !parts[0].empty() && !parts[1].empty()) {
      spec.icon = parts[0];
      spec.tap_action = parts[1];
      if (parts.size() >= 3) spec.hold_action = parts[2];
      if (parts.size() >= 4 && !parts[3].empty()) {
        long ms = std::strtol(parts[3].c_str(), nullptr, 10);
        spec.hold_ms = ms >= 100 ? static_cast<uint32_t>(ms) : 500;
      }
    }
    return spec;
  }

  std::string key = to_lower(t);
  if (key == "back")         { spec.icon = "keyboard-backspace"; spec.tap_action = plat.back; return spec; }
  if (key == "power")        { spec.icon = "power";              spec.tap_action = plat.power; return spec; }
  if (key == "home")         { spec.icon = "home";               spec.tap_action = plat.home; return spec; }
  if (key == "menu")         { spec.icon = "menu";               spec.tap_action = plat.menu; return spec; }
  if (key == "rewind")       { spec.icon = "rewind";             spec.tap_action = plat.rewind; return spec; }
  if (key == "previous")     { spec.icon = "skip-previous";      spec.tap_action = plat.previous; return spec; }
  if (key == "play_pause")   { spec.icon = "play-pause";         spec.tap_action = plat.play_pause; spec.is_play_pause = true; return spec; }
  if (key == "next")         { spec.icon = "skip-next";          spec.tap_action = plat.next; return spec; }
  if (key == "fast_forward") { spec.icon = "fast-forward";       spec.tap_action = plat.fast_forward; return spec; }

  spec.icon = "radiobox-marked";
  spec.tap_action = t;
  return spec;
}

std::vector<ButtonSpec> UniversalRemotePlugin::parse_row(const std::vector<std::string> &raw_items,
                                                         const std::vector<std::string> &fallback,
                                                         const PlatformMap &plat) {
  const std::vector<std::string> &src = raw_items.empty() ? fallback : raw_items;
  std::vector<ButtonSpec> out;
  size_t limit = std::min<size_t>(src.size(), 6);
  out.reserve(limit);
  for (size_t i = 0; i < limit; i++) {
    ButtonSpec spec = parse_button_token(src[i], plat);
    if (!spec.icon.empty() && !spec.tap_action.empty()) {
      out.push_back(spec);
    }
  }
  return out;
}

std::string UniversalRemotePlugin::resolve_service(const std::string &action,
                                                   const std::string &remote_id,
                                                   const std::string &media_player_id,
                                                   const std::string &adb_entity,
                                                   std::string &out_entity,
                                                   std::string &out_param_key,
                                                   std::string &out_param_val) {
  std::string a = trim(action);
  out_entity.clear();
  out_param_key.clear();
  out_param_val.clear();
  if (a.empty()) return "";

  if (a.rfind("script.", 0) == 0) {
    out_entity = a;
    return "script.turn_on";
  }
  if (a.rfind("button.", 0) == 0) {
    out_entity = a;
    return "button.press";
  }
  if (a.rfind("adb:", 0) == 0) {
    if (adb_entity.empty()) return "";
    out_entity = adb_entity;
    out_param_key = "command";
    out_param_val = trim(a.substr(4));
    return "androidtv.adb_command";
  }
  if (a.rfind("app:", 0) == 0) {
    if (remote_id.empty()) return "";
    out_entity = remote_id;
    out_param_key = "activity";
    out_param_val = trim(a.substr(4));
    return "remote.turn_on";
  }
  if (a.rfind("mp:", 0) == 0) {
    if (media_player_id.empty()) return "";
    out_entity = media_player_id;
    std::string svc = trim(a.substr(3));
    if (svc.rfind("media_player.", 0) != 0) {
      svc = "media_player." + svc;
    }
    return svc;
  }

  if (remote_id.empty()) return "";
  out_entity = remote_id;
  out_param_key = "command";
  out_param_val = a;
  return "remote.send_command";
}

}  // namespace universal_remote
}  // namespace esphome