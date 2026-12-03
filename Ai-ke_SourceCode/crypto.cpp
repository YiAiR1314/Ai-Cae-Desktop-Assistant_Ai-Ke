#include "crypto.h"
#include <QMessageAuthenticationCode>
#include <QCryptographicHash>
#include <QByteArray>
#include <QRandomGenerator>
#include <QDebug>

const QByteArray SECRET_SALT = "AiC-Girl-Super-Secret-Salt-2024";

QString encryptString(const QString &plainText) {
    if (plainText.isEmpty()) return "";
    QByteArray data = plainText.toUtf8();
    QByteArray encrypted;
    QByteArray iv(16, 0);
    for(int i=0; i<16; ++i) iv[i] = static_cast<char>(QRandomGenerator::global()->bounded(256));
    QByteArray keyStream;
    int blockCount = (data.size() / 32) + 1;
    for (int i = 0; i < blockCount; ++i) {
        QByteArray blockIv = iv + QByteArray::number(i);
        QMessageAuthenticationCode mac(QCryptographicHash::Sha256, SECRET_SALT);
        mac.addData(blockIv);
        keyStream.append(mac.result());
    }
    for (int i = 0; i < data.size(); ++i) {
        encrypted.append(data[i] ^ keyStream[i]);
    }
    QByteArray finalData = iv + encrypted;
    return QString(finalData.toBase64());
}

QString decryptString(const QString &cipherText) {
    if (cipherText.isEmpty()) return "";
    QByteArray finalData = QByteArray::fromBase64(cipherText.toUtf8());
    if (finalData.size() < 16) return "";
    QByteArray iv = finalData.left(16);
    QByteArray encrypted = finalData.mid(16);
    QByteArray decrypted;
    QByteArray keyStream;
    int blockCount = (encrypted.size() / 32) + 1;
    for (int i = 0; i < blockCount; ++i) {
        QByteArray blockIv = iv + QByteArray::number(i);
        QMessageAuthenticationCode mac(QCryptographicHash::Sha256, SECRET_SALT);
        mac.addData(blockIv);
        keyStream.append(mac.result());
    }
    for (int i = 0; i < encrypted.size(); ++i) {
        decrypted.append(encrypted[i] ^ keyStream[i]);
    }
    return QString(decrypted);
}