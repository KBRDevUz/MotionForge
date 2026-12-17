#pragma once
#include <QSettings>
#include <QMap>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <wincred.h>
#endif

namespace MotionForge::AI {
inline QSettings preferences() { return QSettings("KBRDevUz","MotionForge AI"); }
inline QMap<QString,QString>& sessionKeys() { static QMap<QString,QString> keys; return keys; }
inline QString credentialName(const QString& provider) { return "MotionForge/AI/" + provider; }
inline QString apiKey(const QString& provider) {
#ifdef Q_OS_WIN
    PCREDENTIALW credential = nullptr;
    const auto target = credentialName(provider).toStdWString();
    if (CredReadW(target.c_str(), CRED_TYPE_GENERIC, 0, &credential)) {
        const auto key = QString::fromUtf8(reinterpret_cast<const char*>(credential->CredentialBlob), int(credential->CredentialBlobSize));
        CredFree(credential);
        return key;
    }
#endif
    return sessionKeys().value(provider);
}
inline bool saveKey(const QString& provider, const QString& key) {
#ifdef Q_OS_WIN
    auto target = credentialName(provider).toStdWString();
    if (key.isEmpty()) {
        const bool ok = CredDeleteW(target.c_str(), CRED_TYPE_GENERIC, 0) || GetLastError() == ERROR_NOT_FOUND;
        sessionKeys().remove(provider);
        return ok;
    }
    auto blob = key.toUtf8();
    CREDENTIALW credential{};
    credential.Type = CRED_TYPE_GENERIC;
    credential.TargetName = &target[0];
    credential.CredentialBlobSize = DWORD(blob.size());
    credential.CredentialBlob = reinterpret_cast<LPBYTE>(blob.data());
    credential.Persist = CRED_PERSIST_LOCAL_MACHINE;
    const bool ok = CredWriteW(&credential,0);
    blob.fill('\0');
    return ok;
#else
    if (key.isEmpty()) sessionKeys().remove(provider);
    else sessionKeys()[provider] = key;
    return true;
#endif
}
}
