#pragma once

#include <Arduino.h>

// Decodes stream frames from central:
// {"msg":"0xNN","i":0,"s":1,"e":0} ... {"msg":"0xNN","i":N,"s":0,"e":1}
// Respond only when e==1 with a JSON string:
// {"response":"message received","actions":[{"code":"0x00","action":"start machine"}]}

class ProtocolDecoder {
 public:
  ProtocolDecoder();

  void reset();
  void beginStream();

  // Returns true if a response should be notified (end-of-stream).
  // If true, `outJson` will contain the JSON response to send.
  bool onFrame(const String& msgHex, int sFlag, int eFlag, String& outJson);

 private:
  static const char* decodeCommand(uint8_t code);
  static bool parseHexByteAt(const String& s, size_t pos, uint8_t& out, size_t& consumed);
  bool appendChunk(const String& chunk);

  bool receiving_ = false;

  static constexpr size_t kMaxBufferBytes = 4096;
  // Exact stream content as received (no separators injected).
  String merged_;
  // Internal decode helper (we may inject separators here without changing merged_).
  String decodeBuf_;
};

