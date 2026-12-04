#include "light_token.h"

#include <cstdio>
#include "mbedtls/md.h"

namespace {

const size_t kTokenBytes = 8;  // 8 байтів = 16 шістнадцяткових символів

}  // namespace

std::string lightSessionToken(const std::string& deviceKey, long bookingId) {
  std::string message = "light-session:" + std::to_string(bookingId);
  unsigned char digest[32];

  const mbedtls_md_info_t* sha256 = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
  mbedtls_md_hmac(sha256,
                  reinterpret_cast<const unsigned char*>(deviceKey.data()), deviceKey.size(),
                  reinterpret_cast<const unsigned char*>(message.data()), message.size(),
                  digest);

  std::string token;
  char hex[3];
  for (size_t i = 0; i < kTokenBytes; i++) {
    snprintf(hex, sizeof(hex), "%02x", digest[i]);
    token += hex;
  }
  return token;
}
