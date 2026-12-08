#ifndef ACCOUNTS_H
#define ACCOUNTS_H

// Accounts created at sign-up are saved in users.json (next to library.json) with a salted + hashed password,
//so they survive restarts. The original test accounts are still built in.

#include <QByteArray>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRandomGenerator>
#include <QStandardPaths>
#include <QString>

namespace Session {
/// Username of the account that is currently logged in ("" if none).
inline QString &user()
{
    static QString u;
    return u;
}
} // namespace Session

namespace Accounts {

inline QString usersFilePath()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir + "/users.json";
}

inline QString hashPassword(const QString &password, const QByteArray &salt)
{
    QByteArray h = password.toUtf8();
    for (int i = 0; i < 20000; ++i)
        h = QCryptographicHash::hash(salt + h, QCryptographicHash::Sha256);
    return QString::fromLatin1(h.toHex());
}

/// The accounts that used to be hard-coded in LoginWindow (plain text, built in).
inline bool builtInLogin(const QString &username, const QString &password, bool *exists = nullptr)
{
    static const QList<QPair<QString, QString>> users = {{"testuser123", "password"},
                                                         {"veryREALadmin1", "123765890"},
                                                         {"H4CK3RM4N", "KeHkb#_Dnv2*09j9K2Q`:"},
                                                         {"a", "1"}};
    for (const auto &u : users) {
        if (u.first == username) {
            if (exists)
                *exists = true;
            return u.second == password;
        }
    }
    return false;
}

inline QJsonArray loadUsers()
{
    QFile f(usersFilePath());
    if (!f.open(QIODevice::ReadOnly))
        return {};
    return QJsonDocument::fromJson(f.readAll()).array();
}

inline bool accountExists(const QString &username)
{
    bool builtIn = false;
    builtInLogin(username, QString(), &builtIn);
    if (builtIn)
        return true;
    for (const QJsonValue &v : loadUsers()) {
        if (v.toObject()["username"].toString() == username)
            return true;
    }
    return false;
}

/// False if username/password is blank or the username is taken.
inline bool createAccount(const QString &username, const QString &password)
{
    if (username.isEmpty() || password.isEmpty() || accountExists(username))
        return false;

    QByteArray salt(16, 0);
    for (int i = 0; i < salt.size(); ++i)
        salt[i] = static_cast<char>(QRandomGenerator::system()->bounded(256));

    QJsonObject o;
    o["username"] = username;
    o["salt"] = QString::fromLatin1(salt.toHex());
    o["hash"] = hashPassword(password, salt);

    QJsonArray users = loadUsers();
    users.append(o);
    QFile f(usersFilePath());
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    f.write(QJsonDocument(users).toJson(QJsonDocument::Indented));
    return true;
}

inline bool checkLogin(const QString &username, const QString &password)
{
    bool builtIn = false;
    const bool ok = builtInLogin(username, password, &builtIn);
    if (builtIn)
        return ok;

    for (const QJsonValue &v : loadUsers()) {
        const QJsonObject o = v.toObject();
        if (o["username"].toString() == username) {
            const QByteArray salt = QByteArray::fromHex(o["salt"].toString().toLatin1());
            return hashPassword(password, salt) == o["hash"].toString();
        }
    }
    return false;
}

} // namespace Accounts


#endif // ACCOUNTS_H
