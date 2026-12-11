'use strict';

// Створює самопідписаний сертифікат HTTPS для сервера.
// Запуск: npm run cert                  - для host.wokwi.internal, localhost і IPv4-адрес комп'ютера
//         npm run cert -- 192.168.0.105 - додатково лише для вказаної адреси
// Сертифікат також записується у файл ../iot-client/src/server_cert.h,
// щоб мікропрограма IoT-клієнта перевіряла сервер без ручного введення сертифіката.
// Потрібна програма openssl (у Windows вона входить до складу Git for Windows).

const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const { execFileSync } = require('node:child_process');

const DEFAULT_OUT_DIR = path.join(__dirname, '..', 'data', 'certs');
const FIRMWARE_HEADER = path.join(__dirname, '..', '..', 'iot-client', 'src', 'server_cert.h');
const VALID_DAYS = 365;

// Ім'я, за яким симульований у Wokwi пристрій звертається до комп'ютера
const SIMULATOR_HOST = 'host.wokwi.internal';

// Шляхи до openssl, які перевіряються, якщо програми немає в PATH
const WINDOWS_OPENSSL = [
  'C:\\Program Files\\Git\\usr\\bin\\openssl.exe',
  'C:\\Program Files\\Git\\mingw64\\bin\\openssl.exe',
];

function findOpenssl() {
  const candidates = ['openssl', ...WINDOWS_OPENSSL];
  for (const candidate of candidates) {
    try {
      execFileSync(candidate, ['version'], { stdio: 'ignore' });
      return candidate;
    } catch {
      // пробуємо наступний варіант
    }
  }
  return null;
}

// IPv4-адреси комп'ютера в локальній мережі
function localAddresses() {
  return Object.values(os.networkInterfaces())
    .flat()
    .filter((item) => item && item.family === 'IPv4' && !item.internal)
    .map((item) => item.address);
}

// Перелік імен сертифіката. Кожна IP-адреса записується двічі:
// як IP (для браузера та Node.js) і як DNS-ім'я (для старих версій mbedTLS на ESP32).
function buildSubjectAltName(addresses) {
  const names = [`DNS:${SIMULATOR_HOST}`, 'DNS:localhost', 'IP:127.0.0.1'];
  for (const address of addresses) {
    names.push(`IP:${address}`, `DNS:${address}`);
  }
  return names.join(',');
}

// Заголовний файл C++ із сертифікатом у вигляді рядка
function buildCertHeader(pem) {
  const lines = pem.trim().split(/\r?\n/).map((line) => `    "${line}\\n"`);
  return [
    '#pragma once',
    '',
    '// Сертифікат сервера за замовчуванням (формат PEM).',
    '// Файл створено командою сервера "npm run cert". Сертифікат можна також',
    '// змінити без перезбирання - командою "cert" у консолі пристрою.',
    'const char kDefaultServerCert[] =',
    `${lines.join('\n')};`,
    '',
  ].join('\n');
}

function makeCert({ addresses, outDir = DEFAULT_OUT_DIR, openssl = findOpenssl() }) {
  if (!openssl) {
    throw new Error('Програму openssl не знайдено. Встановіть Git for Windows або OpenSSL.');
  }
  fs.mkdirSync(outDir, { recursive: true });

  const keyFile = path.join(outDir, 'server.key');
  const certFile = path.join(outDir, 'server.crt');

  // Ключ на еліптичній кривій P-256: TLS-рукостискання на ESP32 значно швидше, ніж з RSA
  execFileSync(openssl, [
    'req', '-x509', '-nodes', '-sha256',
    '-newkey', 'ec', '-pkeyopt', 'ec_paramgen_curve:prime256v1',
    '-days', String(VALID_DAYS),
    '-keyout', keyFile,
    '-out', certFile,
    '-subj', `/CN=${SIMULATOR_HOST}`,
    '-addext', `subjectAltName=${buildSubjectAltName(addresses)}`,
  ], { stdio: 'ignore' });

  return { keyFile, certFile };
}

module.exports = { makeCert, buildSubjectAltName, buildCertHeader, localAddresses, SIMULATOR_HOST };

if (require.main === module) {
  const fromArgs = process.argv.slice(2);
  const addresses = fromArgs.length > 0 ? fromArgs : localAddresses();

  try {
    const { keyFile, certFile } = makeCert({ addresses });
    console.log(`Сертифікат створено для: ${SIMULATOR_HOST}, localhost, ${addresses.join(', ') || '-'}`);
    console.log(`Ключ:       ${keyFile}`);
    console.log(`Сертифікат: ${certFile}`);

    if (fs.existsSync(path.dirname(FIRMWARE_HEADER))) {
      fs.writeFileSync(FIRMWARE_HEADER, buildCertHeader(fs.readFileSync(certFile, 'utf8')));
      console.log(`Сертифікат записано в ${FIRMWARE_HEADER}: зберіть мікропрограму знову (pio run)`);
    } else {
      console.log('Вміст server.crt потрібно передати на пристрій командою "cert" у консолі.');
    }
  } catch (err) {
    console.error(err.message);
    process.exit(1);
  }
}
