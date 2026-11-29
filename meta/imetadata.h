#pragma once

#include "meta/metafield.h"
#include "imetafactory.h"
#include <QMap>
#include <QString>


class IMetaData
{
public:
    virtual ~IMetaData() = default;

    virtual QString baseTypeName() const = 0;

    //virtual QList<MetaFieldBase> fields() const = 0;

    virtual const QList<MetaField>& fieldsRef() const = 0;

    virtual void Finalize() = 0;

    //virtual const IMetaFactory*
    //Factory() const = 0;
};