#pragma once

#include <QObject>

class MaterialTopologyRepository : public QObject
{
    Q_OBJECT

public:
    explicit MaterialTopologyRepository(QObject* parent = nullptr)
        : QObject(parent)
    {}

    // 🔥 Tárolási anyagcsoportok generálása gyártási csoportokból
    static QMap<QUuid, QUuid> buildStorageGroups();
    static void buildProductTopology();
};
