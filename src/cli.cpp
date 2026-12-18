#include "backend.h"

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QFileInfo>
#include <QJsonDocument>
#include <QTextStream>

int runCli(QCoreApplication &app) {
    QCommandLineParser parser;
    parser.setApplicationDescription(
        "Opsi — migrate Claude data locally.\n\n"
        "  opsi inspect INPUT...                Preview available data\n"
        "  opsi export INPUT... [-o FILE.zip]   Create a portable ZIP (default Opsi.zip)\n"
        "  opsi pack FILE.zip INPUT...          Output-first export syntax\n"
        "  opsi open [INPUT...]                 Launch the desktop app\n\n"
        "Inputs can be Claude ZIPs, folders, JSON, memories.md or skill files.\n"
        "Exports include all categories and originals by default. Keep the unencrypted ZIP private.");
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addOption({{"o","output"}, "New ZIP path for export.", "file"});
    parser.addOption({"only", "Include a comma-separated subset of chats,memories,skills,projects,other.", "groups"});
    parser.addOption({"json", "Print machine-readable results."});
    parser.addPositionalArgument("command", "inspect, export, pack or open");
    parser.addPositionalArgument("paths", "Input paths and optional pack destination.", "[paths...]");
    const bool parsed = parser.parse(app.arguments());
    const bool json = parser.isSet("json");
    auto encode = [](const QVariantMap &data) {
        return QString::fromUtf8(QJsonDocument::fromVariant(data).toJson(QJsonDocument::Compact));
    };
    auto error = [&](const QString &message) {
        QTextStream(stderr) << (json ? encode({{"error", message}}) : "opsi: " + message) << Qt::endl;
        return 1;
    };
    if (!parsed) return error(parser.errorText());
    auto args = parser.positionalArguments();
    if (parser.isSet("version")) {
        QTextStream(stdout) << "opsi " << app.applicationVersion() << Qt::endl;
        return 0;
    }
    if (parser.isSet("help") || parser.isSet("help-all") || app.arguments().size() == 1 || args.value(0) == "help") {
        QTextStream(stdout) << parser.helpText();
        return 0;
    }
    if (args.isEmpty()) return error("Choose inspect or export. See opsi --help.");
    const auto command = args.takeFirst();
    const bool inspect = command == "inspect";
    if (!inspect && command != "export" && command != "pack")
        return error("Unknown command '" + command + "'. See opsi --help.");
    if (parser.isSet("output") && command != "export")
        return error("Use -o with export only.");
    if (inspect && parser.isSet("only")) return error("--only applies to exports.");
    QString output;
    if (command == "pack") {
        if (args.size() < 2) return error("Usage: opsi pack OUTPUT.zip INPUT...");
        output = args.takeFirst();
    } else if (!inspect) {
        output = parser.isSet("output") ? parser.value("output") : "Opsi.zip";
    }
    if (!inspect) {
        if (output.isEmpty()) return error("Provide a ZIP filename.");
        if (!output.endsWith(".zip", Qt::CaseInsensitive) && command == "export") output += ".zip";
        output = QFileInfo(output).absoluteFilePath();
        if (QFileInfo::exists(output)) return error("File already exists: " + output);
    }
    if (args.isEmpty()) return error("Provide at least one input file or folder.");
    const QStringList groups{"chats","memories","skills","projects","other"};
    auto chosen = groups;
    if (parser.isSet("only")) {
        chosen = parser.value("only").toLower().split(',');
        for (auto &name : chosen) {
            name = name.trimmed();
            if (!groups.contains(name)) return error("Invalid category '" + name + "'. See opsi --help.");
        }
    }
    QVariantList selection;
    for (const auto &name : groups) selection << chosen.contains(name);
    Backend worker;
    QObject::connect(&worker, &Backend::changed, &app, [&] {
        if (worker.busy) return;
        if (!worker.status.isEmpty()) {
            app.exit(error(worker.status));
            return;
        }
        if (!inspect && worker.saved.isEmpty()) {
            worker.run(worker.paths, output, selection);
            return;
        }
        QVariantMap counts;
        QStringList lines;
        for (int i = 0; i < groups.size(); ++i) {
            if (!selection[i].toBool()) continue;
            counts[groups[i]] = worker.counts.at(i);
            lines << groups[i] + " " + worker.counts.at(i).toString();
        }
        QVariantMap result{{"success",true},{"counts",counts}};
        if (!inspect) result["saved"] = worker.saved;
        QTextStream out(stdout);
        if (json) out << encode(result) << Qt::endl;
        else {
            out << lines.join("   ") << Qt::endl;
            if (!inspect) out << "Saved " << worker.saved << "\nUnzip locally and read START.md. Keep this archive private.\n";
        }
        app.exit(0);
    });
    worker.add(args);
    return app.exec();
}
