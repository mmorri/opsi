#include "backend.h"
#include <QtDBus>
#include <QDesktopServices>
#include <QFileInfo>
#include <QJsonDocument>
#include <QUrl>

void Backend::clear() {
    if (busy) return;
    counts.clear();
    paths.clear();
    status.clear();
    saved.clear();
    emit changed();
}

void Backend::add(QStringList files) {
    if (busy) return;
    QStringList inputs = paths;
    for (const auto &file : files) {
        const auto url = QUrl(file);
        auto path = QFileInfo(url.isLocalFile() ? url.toLocalFile() : file).absoluteFilePath();
        if (!inputs.contains(path)) inputs << path;
    }
    if (!inputs.isEmpty()) run(inputs);
}

void Backend::run(QStringList inputs, QString output, QVariantList selection) {
    busy = true;
    saved.clear();
    status.clear();
    emit changed();
    auto process = new QProcess(this);
    auto lock = new QEventLoopLocker;
    connect(process, &QObject::destroyed, [lock]{ delete lock; });
    connect(process, &QProcess::errorOccurred, this, [this,process](auto e){
        if (e != QProcess::FailedToStart) return;
        status = tr("Cannot start Python 3.");
        busy = false;
        process->deleteLater();
        emit changed();
    });
    connect(process, &QProcess::finished, this, [this,process,inputs](int code){
        auto result = QJsonDocument::fromJson(process->readAllStandardOutput()).toVariant().toMap();
        if (code || result.isEmpty()) {
            status = result.value("error", tr("Conversion failed. Check file sizes and formats.")).toString();
        } else if (result.contains("saved")) {
            saved = result["saved"].toString();
        } else {
            paths = inputs;
            counts = result["counts"].toList();
            digest = result["digest"].toString();
        }
        busy = false;
        process->deleteLater();
        emit changed();
    });
    QFile script(":/pack.py");
    if (!script.open(QIODevice::ReadOnly)) { busy = false; status = script.errorString(); process->deleteLater(); emit changed(); return; }
    process->start("python3", {"-I","-c",QString::fromUtf8(script.readAll())});
    process->write(QJsonDocument::fromVariant(QVariantMap{{"paths",inputs},{"out",output},
                       {"digest",digest},{"selected",selection}}).toJson());
    process->closeWriteChannel();
}

void Backend::save(QVariantList selection) {
    if (busy || paths.isEmpty()) return;
    selected = selection;
    pick(2);
}

void Backend::reveal() {
    QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(saved).absolutePath()));
}

static const QString service = "org.freedesktop.portal.Desktop";
static const QString iface = "org.freedesktop.portal.Request";

void Backend::pick(int action) {
    if (busy) return;
    mode = action;
    busy = true;
    status.clear();
    emit changed();
    auto bus = QDBusConnection::sessionBus();
    QString token = "opsi" + QString::number(QRandomGenerator::global()->generate());
    request = "/org/freedesktop/portal/desktop/request/" + bus.baseService().mid(1).replace('.', '_') + "/" + token;
    bus.connect(service,request,iface,"Response",this,SLOT(response(uint,QVariantMap)));
    QVariantMap options{{"handle_token",token}};
    if (mode == 2) options["current_name"] = "Opsi.zip";
    else {
        options["directory"] = mode == 1;
        options["multiple"] = mode == 0;
    }
    auto msg = QDBusMessage::createMethodCall(service,"/org/freedesktop/portal/desktop",
            "org.freedesktop.portal.FileChooser", mode == 2 ? "SaveFile" : "OpenFile");
    msg << QString() << (mode == 2 ? tr("Save a new ZIP") : tr("Choose Claude data")) << options;
    auto watcher = new QDBusPendingCallWatcher(bus.asyncCall(msg),this);
    connect(watcher,&QDBusPendingCallWatcher::finished,this,[this,watcher,path=request]{
        QDBusPendingReply<QDBusObjectPath> reply = *watcher;
        watcher->deleteLater();
        if (request != path) return;
        if (reply.isError() || reply.value().path() != path) {
            status = tr("File picker unavailable. Check the desktop portal.");
            response(2,{});
        }
    });
}

void Backend::response(uint code, QVariantMap results) {
    QDBusConnection::sessionBus().disconnect(service,request,iface,"Response",this,SLOT(response(uint,QVariantMap)));
    request.clear();
    busy = false;
    auto files = results["uris"].toStringList();
    if (!code && !files.isEmpty()) {
        if (mode != 2) return add(files);
        auto out = QUrl(files.first()).toLocalFile();
        if (!out.isEmpty()) {
            if (!out.endsWith(".zip",Qt::CaseInsensitive)) out += ".zip";
            return run(paths,out,selected);
        }
        status = tr("Choose a local folder.");
    }
    emit changed();
}
