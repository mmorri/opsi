#pragma once
#include <QObject>
#include <QVariantList>
#include <QProcess>
#include <QDBusObjectPath>

class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool busy MEMBER busy NOTIFY changed)
    Q_PROPERTY(QVariantList counts MEMBER counts NOTIFY changed)
    Q_PROPERTY(QString status MEMBER status NOTIFY changed)
    Q_PROPERTY(QString saved MEMBER saved NOTIFY changed)
    Q_PROPERTY(QStringList paths MEMBER paths NOTIFY changed)
public:
    bool busy = false;
    QVariantList counts;
    QString status, saved, digest;
    QStringList paths;
    Q_INVOKABLE void pick(int mode);
    Q_INVOKABLE void add(QStringList files);
    Q_INVOKABLE void clear();
    Q_INVOKABLE void save(QVariantList selection);
    Q_INVOKABLE void reveal();
    void run(QStringList inputs, QString output = {}, QVariantList selection = {});
signals:
    void changed();
private slots:
    void response(uint code, QVariantMap results);
private:
    QString request;
    int mode = 0;
    QVariantList selected;
};
