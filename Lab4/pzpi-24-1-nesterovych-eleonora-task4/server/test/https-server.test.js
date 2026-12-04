'use strict';

const { describe, it, before, after } = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const https = require('node:https');
const { X509Certificate } = require('node:crypto');
const { createServer } = require('../src/https-server');
const { makeCert, buildSubjectAltName, buildCertHeader } = require('../src/make-cert');
const { execFileSync } = require('node:child_process');

const hasOpenssl = (() => {
  try {
    execFileSync('openssl', ['version'], { stdio: 'ignore' });
    return true;
  } catch {
    return false;
  }
})();

// Простий обробник замість застосунку Express
const handler = (req, res) => {
  res.setHeader('Content-Type', 'application/json');
  res.end(JSON.stringify({ status: 'ok' }));
};

const listen = (server) => new Promise((resolve) => {
  server.listen(0, '127.0.0.1', () => resolve(server.address().port));
});

const get = (port, options) => new Promise((resolve, reject) => {
  const req = https.get({ host: '127.0.0.1', port, path: '/api/health', ...options }, (res) => {
    let body = '';
    res.on('data', (chunk) => { body += chunk; });
    res.on('end', () => resolve({ status: res.statusCode, body }));
  });
  req.on('error', reject);
});

describe('імена в сертифікаті', () => {
  it('кожна адреса записується як IP і як DNS-ім\'я', () => {
    const value = buildSubjectAltName(['192.168.0.10']);
    assert.equal(value, 'DNS:host.wokwi.internal,DNS:localhost,IP:127.0.0.1,IP:192.168.0.10,DNS:192.168.0.10');
  });

  it('без адрес залишаються ім\'я комп\'ютера в симуляторі Wokwi, localhost і 127.0.0.1', () => {
    assert.equal(buildSubjectAltName([]), 'DNS:host.wokwi.internal,DNS:localhost,IP:127.0.0.1');
  });

  it('сертифікат для мікропрограми записується як рядок C++ з переходами на новий рядок', () => {
    const header = buildCertHeader('-----BEGIN CERTIFICATE-----\r\nMIIB\r\n-----END CERTIFICATE-----\r\n');
    assert.match(header, /const char kDefaultServerCert\[\] =/);
    assert.match(header, /"-----BEGIN CERTIFICATE-----\\n"\n {4}"MIIB\\n"\n {4}"-----END CERTIFICATE-----\\n";/);
  });
});

describe('вибір протоколу сервера', () => {
  it('без файлів сертифіката сервер працює за HTTP', () => {
    const { protocol } = createServer(handler, {
      tlsKeyFile: path.join(os.tmpdir(), 'no-such.key'),
      tlsCertFile: path.join(os.tmpdir(), 'no-such.crt'),
    });
    assert.equal(protocol, 'http');
  });
});

describe('HTTPS з самопідписаним сертифікатом', { skip: !hasOpenssl && 'openssl не встановлено' }, () => {
  const outDir = path.join(os.tmpdir(), `habicore-cert-${process.pid}`);
  let files;
  let server;
  let port;
  let ca;

  before(async () => {
    files = makeCert({ addresses: ['192.168.0.10'], outDir, openssl: 'openssl' });
    ca = fs.readFileSync(files.certFile);
    const created = createServer(handler, { tlsKeyFile: files.keyFile, tlsCertFile: files.certFile });
    assert.equal(created.protocol, 'https');
    server = created.server;
    port = await listen(server);
  });

  after(() => {
    server.close();
    fs.rmSync(outDir, { recursive: true, force: true });
  });

  it('сертифікат містить ім\'я для симулятора та адресу комп\'ютера як IP і як DNS-ім\'я', () => {
    const names = new X509Certificate(ca).subjectAltName;
    assert.match(names, /DNS:host\.wokwi\.internal/);
    assert.match(names, /IP Address:192\.168\.0\.10/);
    assert.match(names, /DNS:192\.168\.0\.10/);
  });

  it('клієнт, якому передано сертифікат сервера, отримує відповідь', async () => {
    const res = await get(port, { ca });
    assert.equal(res.status, 200);
    assert.deepEqual(JSON.parse(res.body), { status: 'ok' });
  });

  it('клієнт без сертифіката сервера відхиляє з\'єднання', async () => {
    await assert.rejects(get(port, {}), /self[- ]signed/i);
  });
});
