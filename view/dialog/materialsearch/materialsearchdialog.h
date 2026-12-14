#pragma once

#include <QDialog>
#include <QVector>
#include <QTimer>
#include <QListView>
#include <QButtonGroup>
#include <QLineEdit>
#include <QStandardItemModel>
#include <QRadioButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDialogButtonBox>

#include "materials/model/material_master.h"

struct MaterialSelection {
    QUuid id;
    MaterialMaster master;
};



class MaterialSearchDialog : public QDialog
{
    Q_OBJECT

public:
    explicit MaterialSearchDialog(
        QWidget* parent = nullptr,
        const QString& initialColor = "",
        const QUuid& initialTypeId = QUuid(),
        const QUuid& initialSubtypeId = QUuid(),
        const QString& initialSearch = ""
        );

    ~MaterialSearchDialog();

    MaterialSelection selection() const;

private:

    static constexpr auto PROP_COLOR_CODE = "colorCode";
    static constexpr auto PROP_TYPE_ID    = "typeId";
    static constexpr auto PROP_SUBTYPE_ID = "subtypeId";

    //static constexpr auto PROP_TYPE_CODE    = "typeCode";
    //static constexpr auto PROP_SUBTYPE_CODE = "subtypeCode";


    //static constexpr auto CODE_MIND = "Mind";

    // UI elemek
    QWidget* colorFilterPanel;
    QButtonGroup* colorButtons;
    QLineEdit* searchEdit;
    QListView* resultList;

    // Model
    QStandardItemModel* model;
    QVector<MaterialMaster> allMaterials;

    // Debounce timer
    QTimer debounce;

    QWidget* categoryFilterPanel;

    // ⭐ ProductType kategória
    QButtonGroup* typeButtons;

    QString initColor;
    QUuid initTypeId;
    QUuid initSubtypeId;
    QString initSearch;

    void buildTypeButtons();

    // ⭐ ProductSubtype kategória
    QButtonGroup* subtypeButtons;

    QWidget* typePanel;        // Típusok panel
    QVBoxLayout* typeLayout;   // Típusok layout

    QWidget* subtypePanel;     // Altípusok panel
    QVBoxLayout* subtypeLayout;// Altípusok layout

    void buildSubtypeButtons();


    // Belső logika
    void buildColorButtons();
    void applyFilter(const QString& text);
    //QString selectedColor() const;
    void addSeparator(const QString &title);
    QString selectedColorCode() const;

    QSet<QUuid> buildAllowedMaterialsFromTopology(
        const QUuid& typeId,
        const QUuid& subtypeId) const;

    QSet<QUuid> currentTopologyFilter() const;
    bool passesColorFilter(const MaterialMaster& material) const;
    bool passesTopologyFilter(
        const MaterialMaster& material,
        bool topologyEnabled,
        const QSet<QUuid>& allowedIds) const;

    void appendMaterial(const MaterialMaster& material);
    QStringList searchableFields(const MaterialMaster& material) const;

    QUuid selectedTypeId() const;
    QUuid selectedSubtypeId() const;
};
