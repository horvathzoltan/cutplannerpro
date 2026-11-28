#pragma once

#include "meta/imetadata.h"
#include "meta/metafield.h"
#include "rbcsv/model/rbcsv_importnode.h"

#include <meta/metaregistry.h>

inline void*
GetCollectionPtr(
    void* object,
    const MetaField& field)
{
    return
        field.GetPtr(
            reinterpret_cast<char*>(object));
}

inline const void*
GetCollectionPtr(
    const void* object,
    const MetaField& field)
{
    return
        field.GetPtr(
            const_cast<char*>(
                reinterpret_cast<
                    const char*>(
                    object)));
}


// template<typename TObject>
// bool MaterializeValueField(
//     const RbCsvImportNode& node,
//     TObject& object,
//     const MetaField& field)
// {
//     auto it =
//         node.record.values.find(
//             field.name);

//     if(it ==
//         node.record.values.end())
//     {
//         return false;
//     }

//     return
//         field.SetValue(
//             reinterpret_cast<char*>(&object),
//             QVariant(it.value()));
// }


inline const QList<RbCsvImportNode>*
FindChildren(
    const RbCsvImportNode& node,
    const QString& sectionName)
{
    auto it =
        node.children.find(
            sectionName);

    if(it ==
        node.children.end())
    {
        return nullptr;
    }

    return &it.value();
}


inline bool MaterializeValueField(
    const RbCsvImportNode& node,
    void* object,
    const MetaField& field)
{
    auto it =
        node.record.values.find(
            field.name);

    if(it ==
        node.record.values.end())
    {
        return false;
    }

    return
        field.SetValue(
            reinterpret_cast<char*>(
                object),
            QVariant(
                it.value()));
}


inline bool MaterializeNode(
    const RbCsvImportNode& node,
    IMetaData* meta,
    void* object)
{
    if(!meta)
    {
        return false;
    }

    for(const auto& field : meta->fieldsRef())
    {

        switch(field.kind)
        {
        case MetaFieldKind::Value:
        {
            MaterializeValueField(
                node,
                object,
                field);

            break;
        }

        case MetaFieldKind::Composition:
        {

            if(!field.collectionAccessor)
            {
                zInfo(
                    QString(
                        "Single composition detected: %1")
                        .arg(
                            field.name));

                break;
            }

            const auto* children =
                FindChildren(
                    node,
                    field.name);

            int count =
                children
                    ? children->size()
                    : 0;

            void* collectionPtr = GetCollectionPtr(object,field);

            zInfo(
                QString(
                    "Composition field: %1 childCount=%2")
                    .arg(
                        field.name)
                    .arg(
                        count));

            if(field.collectionAccessor
                && children)
            {



                //
                // PATCH E3
                // első valódi child materializáció
                //

                for(const auto& child : *children)
                {
                    void* childItem =
                        field.collectionAccessor
                            ->AppendNew(
                                collectionPtr);

                    IMetaData* childMeta =
                        MetaRegistry::Find(
                            field.itemType);

                    zInfo(
                        QString(
                            "field=%1 type=%2 meta=%3")
                            .arg(field.name)
                            .arg(field.itemType.name())
                            .arg(
                                childMeta
                                    ? childMeta->baseTypeName()
                                    : "<null>"));

                    if(childMeta)
                    {
                        MaterializeNode(
                            child,
                            childMeta,
                            childItem);
                    }
                }
            }

            break;
        }

        case MetaFieldKind::Reference:
        {
            break;
        }
        }
    }

    return true;
}

template<typename T>
bool Materialize(
    const RbCsvImportNode& node,
    T& object)
{
    return
        MaterializeNode(
            node,
            &T::Meta(),
            &object);
}

template<typename T>
T Materialize(
    const RbCsvImportNode& node)
{
    T object;

    Materialize(
        node,
        object);

    return object;
}