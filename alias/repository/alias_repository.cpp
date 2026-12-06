#include <rbcsv/import/rbcsv_importparser.h>
#include <rbcsv/import/rbcsv_materializer.h>

#include <alias/repository/alias_repository.h>

#include <alias/registry/alias_registry.h>

#include <QFile>

bool AliasRepository::loadFromFile(
    AliasRegistry& registry,
    const QString& filePath)
{
    QFile f(filePath);

    if (!f.open(
            QIODevice::ReadOnly |
            QIODevice::Text))
    {
        return false;
    }

    QTextStream in(&f);

    in.setEncoding(
        QStringConverter::Utf8);

    QString text =
        in.readAll();

    const RbCsvDocument doc =
        RbCsvImportParser::Parse(
            text);

    if (doc.data.isEmpty())
    {
        return false;
    }

    QVector<Alias> aliases;

    for (const auto& root : doc.data)
    {
        aliases.push_back(
            Materialize<Alias>(
                root));
    }

    registry.setData(
        aliases);

    return true;
}