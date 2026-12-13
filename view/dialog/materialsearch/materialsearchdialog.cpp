#include "materialsearchdialog.h"
#include "common/stringsimilarity_helper.h"
#include "materials/registry/material_registry.h"
#include "view/common/layouts/qflowlayout.h"
#include "view/dialog/materialfinder/materialdelegate.h"

#include <QLabel>

#include <product/registry/product_subtype_registry.h>
#include <product/registry/product_type_registry.h>
#include <materials/registry/material_topology_registry.h>

static void clearLayout(QLayout* layout)
{
    if (!layout)
        return;

    while (QLayoutItem* item = layout->takeAt(0)) {

        if (QWidget* w = item->widget()) {
            w->deleteLater();
        }

        // Ha layout van benne, NEM töröljük!
        // Csak eltávolítjuk, és Qt majd felszabadítja,
        // amikor a parent panel új layoutot kap.
        if (QLayout* child = item->layout()) {
            clearLayout(child);
        }

        delete item;   // ez már biztonságos
    }
}



MaterialSearchDialog::MaterialSearchDialog(
    QWidget* parent,
    const QString& initialColor,
    const QUuid& initialTypeId,
    const QUuid& initialSubtypeId,
    const QString& initialSearch)
    : QDialog(parent),
    model(new QStandardItemModel(this)),
    colorButtons(new QButtonGroup(this))
{
    initColor = initialColor;
    initTypeId = initialTypeId;
    initSubtypeId = initialSubtypeId;
    initSearch = initialSearch;


    setWindowTitle("Anyag keresése");
    resize(600, 500);

    auto* layout = new QVBoxLayout(this);

    // 1) SZÍN SZŰRŐ PANEL
    colorFilterPanel = new QWidget(this);
    auto* colorLayout = new QHBoxLayout(colorFilterPanel);
    colorLayout->setContentsMargins(0,0,0,0);
    layout->addWidget(colorFilterPanel);

    categoryFilterPanel = new QWidget(this);
    auto* catLayout = new QVBoxLayout(categoryFilterPanel);
    categoryFilterPanel->setLayout(catLayout);
    layout->addWidget(categoryFilterPanel);

    typePanel = new QWidget(this);
    typeLayout = new QVBoxLayout(typePanel);
    typePanel->setLayout(typeLayout);
    catLayout->addWidget(typePanel);

    subtypePanel = new QWidget(this);
    subtypeLayout = new QVBoxLayout(subtypePanel);
    subtypePanel->setLayout(subtypeLayout);
    catLayout->addWidget(subtypePanel);

    buildColorButtons();


    // ⭐ ProductType gombok
    typeButtons = new QButtonGroup(this);
    buildTypeButtons();


    // ⭐ ProductSubtype gombok
    subtypeButtons = new QButtonGroup(this);
    //buildSubtypeButtons();

    connect(typeButtons, &QButtonGroup::idClicked, this, [this]() {
        QTimer::singleShot(0, this, [this]() {
            buildSubtypeButtons();
            applyFilter(searchEdit->text());
        });
    });

    connect(subtypeButtons, &QButtonGroup::idClicked, this, [this]() {
        applyFilter(searchEdit->text());
    });


    if(!initColor.isEmpty())
    {
        // ⭐ előválasztás: szín
        for (auto* btn : colorButtons->buttons()) {
            if (btn->property(PROP_COLOR_CODE).toString() == initColor) {
                btn->setChecked(true);
                break;
            }
        }
    }

    if(!initTypeId.isNull()){
    // ⭐ előválasztás: type
        for (auto* btn : typeButtons->buttons()) {
            if (btn->property(PROP_TYPE_ID).toUuid() == initTypeId)
            {
                btn->setChecked(true);
                break;
            }
        }
    }

    // ⭐ subtype gombsor újraépítése a type alapján
    buildSubtypeButtons();

    if(!initSubtypeId.isNull()){
        // ⭐ előválasztás: subtype
        for (auto* btn : subtypeButtons->buttons()) {
            if (btn->property(PROP_SUBTYPE_ID).toUuid() == initSubtypeId)
            {
                btn->setChecked(true);
                break;
            }
        }
    }

    //applyFilter(initSearch);


    // 2) KERESŐMEZŐ
    searchEdit = new QLineEdit(this);
    searchEdit->setPlaceholderText("Írj be legalább 3 karaktert (név, barcode, external code)...");
    layout->addWidget(searchEdit);

    if (!initSearch.isEmpty())
        searchEdit->setText(initSearch);


    // 3) TALÁLATI LISTA
    resultList = new QListView(this);
    resultList->setModel(model);
    resultList->setItemDelegate(new MaterialDelegate(this));
    layout->addWidget(resultList);

    // 4) GOMBOK
    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    layout->addWidget(btns);
    connect(btns, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, this, &QDialog::reject);

    // ANYAGOK BETÖLTÉSE
    allMaterials = MaterialRegistry::instance().readAll();

    // DEBOUNCE
    debounce.setInterval(250);
    debounce.setSingleShot(true);
    connect(&debounce, &QTimer::timeout, this, [this]() {
        applyFilter(searchEdit->text());
    });

    connect(searchEdit, &QLineEdit::textChanged, this, [this]() {
        debounce.start();
    });

    connect(colorButtons, &QButtonGroup::idClicked, this, [this]() {
        applyFilter(searchEdit->text());
    });

    // KETTŐS KATTINTÁS → OK
    connect(resultList, &QListView::doubleClicked, this, [this](const QModelIndex& ix) {
        resultList->setCurrentIndex(ix);
        QDialog::accept();
    });

    applyFilter(initSearch);
}

MaterialSearchDialog::~MaterialSearchDialog() {}


// ⭐ SZÍN GOMBOK DINAMIKUS GENERÁLÁSA
void MaterialSearchDialog::buildColorButtons()
{
    auto materials = MaterialRegistry::instance().readAll();
    QSet<QString> colorCodes;   // ⭐ RAL/HEX kódok
    QMap<QString, QString> codeToName; // ⭐ kód → emberi név

    for (const auto& m : materials) {
        QString code = m.color.code();   // pl. "7016"
        QString name = m.color.name();   // pl. "Anthracite Grey"

        if (!code.isEmpty()) {
            colorCodes.insert(code);
            codeToName[code] = name;
        }
    }

    auto* layout = qobject_cast<QHBoxLayout*>(colorFilterPanel->layout());

    // 1) MIND (nincs szűrés)
    auto* allBtn = new QRadioButton("Mind");
    allBtn->setChecked(true);
    allBtn->setProperty(PROP_COLOR_CODE, "ALL");
    colorButtons->addButton(allBtn, -1);
    layout->addWidget(allBtn);

    // 2) NATÚR (szín nélküli anyagok)
    auto* rawBtn = new QRadioButton("Natúr");
    rawBtn->setProperty(PROP_COLOR_CODE, "RAW");
    colorButtons->addButton(rawBtn, -2);
    layout->addWidget(rawBtn);

    // ⭐ Színek
    int id = 0;
    for (const QString& code : colorCodes) {

        QString display = QString("%1 – %2")
                              .arg(code)
                              .arg(codeToName.value(code));

        auto* btn = new QRadioButton(display);
        btn->setProperty(PROP_COLOR_CODE, code);   // ⭐ RAL/HEX kód property-ben

        colorButtons->addButton(btn, id++);
        layout->addWidget(btn);
    }

    layout->addStretch();
}


// ⭐ SZŰRÉS (prefix + substring)
void MaterialSearchDialog::applyFilter(const QString& text)
{
    model->clear();
    QString t = text.trimmed().toLower();
    const bool topologyEnabled = !selectedTypeId().isNull();

    QVector<MaterialMaster> exactMatches;
    QVector<MaterialMaster> prefixMatches;
    QVector<MaterialMaster> substringMatches;
    QVector<MaterialMaster> fuzzyMatches;
    QSet<QUuid> relevantIds;
    QSet<QUuid> topologyMaterialIds = currentTopologyFilter();

    // Ha nincs keresőkifejezés → teljes lista (szín szerint)
    if (t.length() < 3) {
        for (const auto& m : allMaterials) {

            // SZÍN SZŰRÉS
            if (!passesColorFilter(m))
                continue;

            if (!passesTopologyFilter(m,topologyEnabled, topologyMaterialIds))
                continue;

            appendMaterial(m);
        }
        return;
    }


    // 4-szintű keresés
    for (const auto& m : allMaterials) {

        if (!passesColorFilter(m))
            continue;

        // ⭐ TÁROLÁSI SZŰRÉS
        if (!passesTopologyFilter(m,topologyEnabled, topologyMaterialIds))
            continue;

        auto match = StringSimilarity::classify(searchableFields(m),t);

        if (match.exact) {
            exactMatches.append(m);
            relevantIds.insert(m.id);
        }
        else if (match.prefix) {
            prefixMatches.append(m);
            relevantIds.insert(m.id);
        }
        else if (match.substring) {
            substringMatches.append(m);
            relevantIds.insert(m.id);
        }
        else if (match.fuzzy) {
            fuzzyMatches.append(m);
            relevantIds.insert(m.id);
        }

    }


    //
    // ⭐ RELEVÁNS TALÁLATOK BLOKKJA (felül)
    //

    auto addRelevantBlock = [&](const QString& title, const QVector<MaterialMaster>& list) {
        if (list.isEmpty())
            return;

        addSeparator(title);
        for (const auto& m : list)
            appendMaterial(m);
    };

    // releváns találatok
    addRelevantBlock("Pontos egyezés", exactMatches);
    addRelevantBlock("Kezdődik ezzel", prefixMatches);
    addRelevantBlock("Tartalmazza", substringMatches);
    addRelevantBlock("Hasonló (elgépelés)", fuzzyMatches);


    //
    // ⭐ NEM RELEVÁNS TALÁLATOK BLOKKJA (alul)
    //
    QVector<MaterialMaster> nonRelevant;

    for (const auto& m : allMaterials) {

        // színszűrés
        if (!passesColorFilter(m))
            continue;

        // tárolási szűrés
        if (!passesTopologyFilter(m,topologyEnabled,topologyMaterialIds))
            continue;

        // releváns találatokat kihagyjuk
        if (relevantIds.contains(m.id))
            continue;

        nonRelevant.append(m);
    }

    // ha vannak nem releváns találatok → külön blokk
    if (!nonRelevant.isEmpty()) {
        addSeparator("Egyéb anyagok");
        for (const auto& m : nonRelevant)
            appendMaterial(m);
    }

    // Ha 1 találat → automatikus kijelölés
    if (model->rowCount() == 1)
        resultList->setCurrentIndex(model->index(0,0));
}


// ⭐ KIVÁLASZTÁS VISSZAADÁSA
MaterialSelection MaterialSearchDialog::selection() const
{
    MaterialSelection s;

    QModelIndex ix = resultList->currentIndex();
    if (!ix.isValid())
        return s;

    MaterialMaster m =
        ix.data(Qt::UserRole).value<MaterialMaster>();

    s.id = m.id;
    s.master = m;
    return s;
}


// ⭐ AKTUÁLIS SZÍN LEKÉRÉSE
// QString MaterialSearchDialog::selectedColor() const
// {
//     QAbstractButton* btn = colorButtons->checkedButton();
//     if (!btn)
//         return "Nincs";

//     return btn->text();
// }

void MaterialSearchDialog::addSeparator(const QString& title)
{
    auto* sep = new QStandardItem("── " + title + " ──");
    sep->setFlags(Qt::NoItemFlags);
    sep->setData(true, Qt::UserRole + 1); // jelölés: separator
    model->appendRow(sep);
}


void MaterialSearchDialog::buildTypeButtons()
{
    // panel + gyerek layoutok teljes kiürítése
    clearLayout(typeLayout);

    // gombcsoport ürítése
    for (auto* btn : typeButtons->buttons())
        typeButtons->removeButton(btn);


    // szeparátor
    auto* sep = new QLabel("Típusok");
    sep->setStyleSheet("font-weight: bold; margin-bottom: 4px;");
    typeLayout->addWidget(sep);

    // gombsor
    auto* row = new QHBoxLayout();
    row->setContentsMargins(0, 0, 0, 6);
    row->setAlignment(Qt::AlignLeft);

    typeLayout->addLayout(row);

    // "Mind" gomb
    auto* allBtn = new QRadioButton("Mind");
    allBtn->setChecked(true);
    //allBtn->setProperty(PROP_TYPE_CODE, CODE_MIND);
    allBtn->setProperty(PROP_TYPE_ID, QUuid());
    typeButtons->addButton(allBtn);
    row->addWidget(allBtn);

    // típus gombok
    for (const auto& t : ProductTypeRegistry::instance().readAll()) {
        auto* btn = new QRadioButton(t.name);
        //btn->setProperty(PROP_TYPE_CODE, t.code);
        btn->setProperty(PROP_TYPE_ID,t.id);
        typeButtons->addButton(btn);
        row->addWidget(btn);
    }

}

void MaterialSearchDialog::buildSubtypeButtons()
{
    // panel + gyerek layoutok teljes kiürítése
    clearLayout(subtypeLayout);

    // gombcsoport ürítése
    for (auto* btn : subtypeButtons->buttons())
        subtypeButtons->removeButton(btn);


    // szeparátor
    auto* sep = new QLabel("Altípusok");
    sep->setStyleSheet("font-weight: bold; margin-top: 6px;");
    subtypeLayout->addWidget(sep);

    // gombsor
    auto* row = new QHBoxLayout();
    row->setContentsMargins(0, 6, 0, 0);
    row->setAlignment(Qt::AlignLeft);
    subtypeLayout->addLayout(row);

    // "Mind" gomb
    auto* allBtn = new QRadioButton("Mind");
    allBtn->setChecked(true);
    //allBtn->setProperty(PROP_SUBTYPE_CODE, CODE_MIND);
    allBtn->setProperty(PROP_SUBTYPE_ID, QUuid());
    subtypeButtons->addButton(allBtn);
    row->addWidget(allBtn);

    // typeId lekérése
    const QUuid typeId =
        selectedTypeId();

    if (typeId.isNull())
        return;

    // altípus gombok
    for (const auto& st : ProductSubtypeRegistry::instance().readAll()) {
        if (st.typeId != typeId)
            continue;

        auto* btn = new QRadioButton(st.name);
        //btn->setProperty(PROP_SUBTYPE_CODE, st.code);
        btn->setProperty(PROP_SUBTYPE_ID, st.id);
        subtypeButtons->addButton(btn);
        row->addWidget(btn);
    }

    // reset + Mind kiválasztása
    for (auto* btn : subtypeButtons->buttons())
        btn->setChecked(false);

    if (!subtypeButtons->buttons().isEmpty())
        subtypeButtons->buttons().first()->setChecked(true);

    // connect(subtypeButtons, &QButtonGroup::idClicked, this, [this]() {
    //     applyFilter(searchEdit->text());
    // });

}


QString MaterialSearchDialog::selectedColorCode() const
{
    QAbstractButton* btn = colorButtons->checkedButton();
    if (!btn)
        return "Nincs";

    return btn->property(PROP_COLOR_CODE).toString();
}

QSet<QUuid>
MaterialSearchDialog::buildAllowedMaterialsFromTopology(
    const QUuid& typeId,
    const QUuid& subtypeId) const
{
    QSet<QUuid> result;

    const auto& topology =
        MaterialTopologyRegistry::instance()
            .product();

    // Konkrét subtype
    if (!subtypeId.isNull()) {

        auto it =
            topology.subtypeToMaterials.find(
                subtypeId);

        if (it != topology.subtypeToMaterials.end())
            result.unite(*it);

        return result;
    }

    // Type + Mind subtype
    for (const auto& st :
         ProductSubtypeRegistry::instance().readAll()) {

        if (st.typeId != typeId)
            continue;

        auto it =
            topology.subtypeToMaterials.find(
                st.id);

        if (it == topology.subtypeToMaterials.end())
            continue;

        result.unite(*it);
    }

    return result;
}

QSet<QUuid>
MaterialSearchDialog::currentTopologyFilter() const
{
    if (selectedTypeId().isNull())
        return {};

    return buildAllowedMaterialsFromTopology(
        selectedTypeId(),
        selectedSubtypeId());
}


bool MaterialSearchDialog::passesColorFilter(
    const MaterialMaster& material) const
{
    QString selectedCode =
        selectedColorCode();

    if (selectedCode == "ALL")
        return true;

    if (selectedCode == "RAW")
        return !material.color.isValid();

    return material.color.code() == selectedCode;
}

bool MaterialSearchDialog::passesTopologyFilter(
    const MaterialMaster& material,
    bool topologyEnabled,
    const QSet<QUuid>& allowedIds) const
{
    if (!topologyEnabled)
        return true;

    return allowedIds.contains(material.id);
}

void MaterialSearchDialog::appendMaterial(
    const MaterialMaster& material)
{
    auto* item =
        new QStandardItem();

    item->setData(
        QVariant::fromValue(material),
        Qt::UserRole);

    item->setData(
        material.name,
        Qt::DisplayRole);

    model->appendRow(item);
}

QStringList MaterialSearchDialog::searchableFields(
    const MaterialMaster& material) const
{
    return {
        material.name.toLower(),
        material.barcode.toLower(),
        material.externalCode.toLower()
    };
}

QUuid MaterialSearchDialog::selectedTypeId() const
{
    auto* btn = typeButtons->checkedButton();

    if (!btn) return {};

    return btn->property(PROP_TYPE_ID).toUuid();
}

QUuid MaterialSearchDialog::selectedSubtypeId() const
{
    auto* btn = subtypeButtons->checkedButton();

    if (!btn)
        return {};

    return btn->property(PROP_SUBTYPE_ID).toUuid();
}