#pragma once

#include "meta/imetadata.h"
#include "meta/metafield.h"
#include "rbcsv/model/rbcsv_importnode.h"

#include <meta/metaregistry.h>

static bool sbcsv_materializer_verbose = false;

inline bool MaterializeNode(
    const RbCsvImportNode& node,
    IMetaData* meta,
    void* object);


inline bool IsCollectionComposition(
    const MetaField& field)
{
    return
        field.collectionAccessor
        != nullptr;
}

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

inline const RbCsvImportNode*
FindSingleChild(
    const RbCsvImportNode& node,
    const QString& sectionName)
{
    const auto* children =
        FindChildren(
            node,
            sectionName);

    if(!children)
    {
        return nullptr;
    }

    if(children->isEmpty())
    {
        return nullptr;
    }

    if(children->size() > 1)
    {
        zWarning(
            QString(
                "Single composition '%1' has %2 children")
                .arg(sectionName)
                .arg(children->size()));
    }

    return
        &children->first();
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

inline bool MaterializeSingleComposition(
    const RbCsvImportNode& node,
    void* object,
    const MetaField& field)
{
    const auto* child =
        FindSingleChild(
            node,
            field.name);

    if(!child)
    {
        return true;
    }

    void* childObject = field.GetPtr(object);

    IMetaData* childMeta =
        MetaRegistry::Find(
            field.declaredType);

    if(!childMeta)
    {
        return false;
    }

    return
        MaterializeNode(
            *child,
            childMeta,
            childObject);
}


inline bool MaterializeChildComposition(
    const RbCsvImportNode& childNode,
    const MetaField& field,
    void* childObject)
{
    IMetaData* childMeta =
        MetaRegistry::Find(
            field.itemType);

    if(sbcsv_materializer_verbose)
    {
        zInfo(
            QString(
                "field=%1 type=%2 meta=%3")
                .arg(field.name)
                .arg(field.itemType.name())
                .arg(
                    childMeta
                        ? childMeta->baseTypeName()
                        : "<null>"));
    }

    if(!childMeta)
    {
        return false;
    }

    return
        MaterializeNode(
            childNode,
            childMeta,
            childObject);
}

inline bool MaterializeCollectionComposition(
    const RbCsvImportNode& node,
    void* object,
    const MetaField& field)
{
    const auto* children =
        FindChildren(
            node,
            field.name);

    if(!children)
    {
        return true;
    }

    void* collectionPtr = field.GetPtr(object);

    for(const auto& child : *children)
    {
        void* childItem =
            field.collectionAccessor
                ->AppendNew(
                    collectionPtr);

        if(!MaterializeChildComposition(
                child,
                field,
                childItem))
        {
            return false;
        }

    }

    return true;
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
            if(!MaterializeValueField(
                node,
                object,
                    field)){
                return false;
            }

            break;
        }

        case MetaFieldKind::Composition:
        {
            if(IsCollectionComposition(
                    field))
            {
                if(!MaterializeCollectionComposition(
                        node,
                        object,
                        field))
                {
                    return false;
                }
            }
            else
            {
                if(!MaterializeSingleComposition(
                    node,
                    object,
                    field))
                {
                    return false;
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