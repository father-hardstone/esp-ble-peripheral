#include "protocol.h"

#include <ArduinoJson.h>
#include <ctype.h>

ProtocolDecoder::ProtocolDecoder() {
  reset();
}

void ProtocolDecoder::reset() {
  receiving_ = false;
  merged_ = "";
  decodeBuf_ = "";
}

void ProtocolDecoder::beginStream() {
  receiving_ = true;
  merged_ = "";
  decodeBuf_ = "";
}

const char* ProtocolDecoder::decodeCommand(uint8_t code) {
  // Command table (extend as needed).
  switch (code) {
    case 0x00: return "start machine";
    case 0x01: return "set speed to 5";
    case 0x02: return "stop";
    default:   return "unknown";
  }
}

bool ProtocolDecoder::parseHexByteAt(const String& s, size_t pos, uint8_t& out, size_t& consumed) {
  // Tries to parse at exact position. Supports:
  // - 0xNN / 0XNN
  // - NN (only when bounded by non-hex characters)
  consumed = 0;
  const size_t n = s.length();
  if (pos >= n) return false;

  auto hexVal = [](char ch) -> uint8_t {
    if (ch >= '0' && ch <= '9') return (uint8_t)(ch - '0');
    if (ch >= 'a' && ch <= 'f') return (uint8_t)(ch - 'a' + 10);
    return (uint8_t)(ch - 'A' + 10);
  };

  // 0xNN
  if (pos + 4 <= n && s[pos] == '0' && (s[pos + 1] == 'x' || s[pos + 1] == 'X') &&
      isxdigit((unsigned char)s[pos + 2]) && isxdigit((unsigned char)s[pos + 3])) {
    out = (uint8_t)((hexVal(s[pos + 2]) << 4) | hexVal(s[pos + 3]));
    consumed = 4;
    return true;
  }

  // NN with boundaries (avoid matching random letters in normal text)
  if (pos + 2 <= n && isxdigit((unsigned char)s[pos]) && isxdigit((unsigned char)s[pos + 1])) {
    bool leftOk = (pos == 0) || !isxdigit((unsigned char)s[pos - 1]);
    bool rightOk = (pos + 2 == n) || !isxdigit((unsigned char)s[pos + 2]);
    if (leftOk && rightOk) {
      out = (uint8_t)((hexVal(s[pos]) << 4) | hexVal(s[pos + 1]));
      consumed = 2;
      return true;
    }
  }

  return false;
}

bool ProtocolDecoder::appendChunk(const String& chunk) {
  // IMPORTANT: do NOT inject spaces unless they are in the incoming chunk.
  if (merged_.length() + chunk.length() > kMaxBufferBytes) return false;
  merged_ += chunk;

  // Internal decode buffer: we add a separator between chunks to avoid accidental
  // hex token boundary issues when chunks are concatenated.
  size_t extra = chunk.length() + (decodeBuf_.length() > 0 ? 1 : 0);
  if (decodeBuf_.length() + extra > kMaxBufferBytes) return false;
  if (decodeBuf_.length() > 0) decodeBuf_ += ' ';
  decodeBuf_ += chunk;
  return true;
}

bool ProtocolDecoder::onFrame(const String& msgHex, int sFlag, int eFlag, String& outJson) {
  if (sFlag == 1) {
    beginStream();
  } else if (!receiving_) {
    // Robust to missing start marker.
    beginStream();
  }

  (void)appendChunk(msgHex);

  if (eFlag != 1) return false;

  // Decode from the fully merged buffer (what you requested).
  // We will extract all hex tokens (0xNN or bounded NN) and map them to actions.
  JsonDocument resp;
  resp["response"] = "message received";
  resp["merged"] = merged_;
  JsonArray actions = resp["actions"].to<JsonArray>();

  const String& s = decodeBuf_;
  for (size_t i = 0; i < s.length();) {
    uint8_t b = 0;
    size_t consumed = 0;
    if (parseHexByteAt(s, i, b, consumed)) {
      JsonObject a = actions.add<JsonObject>();
      char hexStr[6];
      snprintf(hexStr, sizeof(hexStr), "0x%02X", b);
      a["code"] = hexStr;
      a["action"] = decodeCommand(b);
      i += consumed;
      continue;
    }
    i++;
  }

  outJson = "";
  serializeJson(resp, outJson);
  reset();
  return true;
}

