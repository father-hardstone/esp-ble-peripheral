#pragma once

// Device name + custom 128-bit UUIDs.

static constexpr const char* kDeviceName = "Bilal-BLE-221Baker";

static constexpr const char* SERVICE_UUID = "B2E1F0A1-4C3D-4E5F-A6B7-8C9D0E1F2A3B";       // main: read + write
static constexpr const char* CHAR_UUID = "C4D5E6F7-1A2B-4C5D-9E8F-7A6B5C4D3E2F";          // JSON frames (read/write)
static constexpr const char* WRITE_SERVICE_UUID = "D1E2F3A4-5B6C-4D7E-8F90-1A2B3C4D5E6F"; // separate service for writes only
static constexpr const char* WRITE_CHAR_UUID = "E2F3A4B5-6C7D-4E8F-9012-3A4B5C6D7E8F";    // central writes here → ESP32

static constexpr const char* SEND_SERVICE_UUID = "F3A1B2C3-D4E5-4F60-8A91-0B2C3D4E5F60"; // ESP32 -> phone notifications
static constexpr const char* SEND_CHAR_UUID = "0A1B2C3D-4E5F-4061-8B92-0C1D2E3F4051";    // notify with {"response":"..."}

