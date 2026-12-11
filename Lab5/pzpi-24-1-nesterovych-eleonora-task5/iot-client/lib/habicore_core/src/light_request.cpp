#include "light_request.h"

namespace habicore {

namespace {

const char* const kResultNames[] = {"ok", "bad-request", "no-booking", "bad-token", "not-allowed"};
const int kHttpStatus[] = {200, 400, 409, 403, 409};

}  // namespace

const char* lightResultName(LightResult result) {
  return kResultNames[static_cast<uint8_t>(result)];
}

int lightResultHttpStatus(LightResult result) {
  return kHttpStatus[static_cast<uint8_t>(result)];
}

LightResult checkLightRequest(const std::string& token, const std::string& modeText,
                              long bookingId, const std::string& expectedToken,
                              ModeMask allowedModes, LightMode& mode) {
  if (token.empty() || !parseLightMode(modeText, mode)) {
    return LightResult::BadRequest;
  }
  if (bookingId == 0) {
    return LightResult::NoBooking;
  }
  if (token != expectedToken) {
    return LightResult::BadToken;
  }
  if (!(allowedModes & maskOf(mode))) {
    return LightResult::NotAllowed;
  }
  return LightResult::Ok;
}

}  // namespace habicore
