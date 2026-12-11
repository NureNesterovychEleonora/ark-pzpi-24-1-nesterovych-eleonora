'use strict';

const fs = require('node:fs');
const http = require('node:http');
const https = require('node:https');

// Створює HTTP-сервер для застосунку Express.
// Якщо файли ключа та сертифіката існують, сервер працює за HTTPS
// (цього потребує IoT-клієнт ESP32), інакше - за HTTP.
function createServer(app, { tlsKeyFile, tlsCertFile }) {
  const hasCertificate = fs.existsSync(tlsKeyFile) && fs.existsSync(tlsCertFile);

  if (!hasCertificate) {
    return { server: http.createServer(app), protocol: 'http' };
  }

  const options = {
    key: fs.readFileSync(tlsKeyFile),
    cert: fs.readFileSync(tlsCertFile),
  };
  return { server: https.createServer(options, app), protocol: 'https' };
}

module.exports = { createServer };
