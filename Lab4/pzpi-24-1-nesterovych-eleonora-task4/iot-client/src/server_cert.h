#pragma once

// Сертифікат сервера за замовчуванням (формат PEM).
// Файл створено командою сервера "npm run cert". Сертифікат можна також
// змінити без перезбирання - командою "cert" у консолі пристрою.
const char kDefaultServerCert[] =
    "-----BEGIN CERTIFICATE-----\n"
    "MIIBtzCCAVygAwIBAgIUWv+DY1gJbfQKUdRD5yQYsmjyxOUwCgYIKoZIzj0EAwIw\n"
    "HjEcMBoGA1UEAwwTaG9zdC53b2t3aS5pbnRlcm5hbDAeFw0yNjEyMDIyMjMyMzNa\n"
    "Fw0yNzEyMDIyMjMyMzNaMB4xHDAaBgNVBAMME2hvc3Qud29rd2kuaW50ZXJuYWww\n"
    "WTATBgcqhkjOPQIBBggqhkjOPQMBBwNCAARrFmYDbs6eYP7wvgvi/pIEEhSzvcUA\n"
    "hfHZm7Ar8rDBCgPjJAYUZ8COkn0bvvNDyrwdqm6Ih4Ukua8psrZ/MASko3gwdjAd\n"
    "BgNVHQ4EFgQU2SjhTuxpD+AT3wPr8heQgqVz6PUwDwYDVR0TAQH/BAUwAwEB/zBE\n"
    "BgNVHREEPTA7ghNob3N0Lndva3dpLmludGVybmFsgglsb2NhbGhvc3SHBH8AAAGH\n"
    "BKwUMmaCDTE3Mi4yMC41MC4xMDIwCgYIKoZIzj0EAwIDSQAwRgIhAK7b44CeKCIt\n"
    "ZqT4TFtCB+8USbk0aydfz/lqzAziNlZJAiEArditXJPcdjOhfVSzVRkf646xxDsq\n"
    "cdIw270It2P3wiM=\n"
    "-----END CERTIFICATE-----\n";
