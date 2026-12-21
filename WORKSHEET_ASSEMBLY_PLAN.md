# Worksheet assembly elemzés – döntések és patchterv

## Cél

A `WorkSheetSummaryBuilder::buildOrderInfos()` minden worksheeten, külső
tételszámonként állapítsa meg, hogy az adott worksheet requestjei alapján
teljesül-e a termék BOM-ja. Az eredmény a worksheeten végzett vágási munkát
mutatja, nem a teljes tételszámra vagy más worksheetekre összevont állapotot.

Az elemzés egyelőre csak a kért anyagok mennyiségét, a bundle-felbontást és a
BOM-családokat vizsgálja. Vágáshossz- és egyéb geometriai szabályok nem részei.
A `Cut`, `NotCut` és `Unknown` állapot nem szűri az elemzés bemenetét.

## Megállapított jelenlegi viselkedés

- A `WorkSheetSummaryBuilder::buildOrderInfos()` `externalReference` alapján
  csoportosít, és az első request `quantity` értékét menti
  `WorkSheetOrderInfo::quantity` mezőbe. Nem összegzi a requestek
  darabszámát.
- A `AuditHeaderRules` az azonos külső hivatkozás alatti requestek
  `quantity` értékének egyezését ellenőrzi. Ezért a rendelési darabszámot nem
  szabad a requestek darabszámainak összegeként kezelni.
- A `ProductAssemblyService` a BOM family-mennyiségeit megszorozza a kapott
  `productQuantity` értékkel, a requestek darabszámát pedig rendelkezésre álló
  anyagként összesíti. A bundle-öket komponensekre bontja.
- A jelenlegi assembly service RoleMap-ból képzett anyaghalmazzal szűri a
  komponenseket, majd family szerint számol. Ez a szűrés nem az assembly
  teljesség szabálya.
- A `ProductBomAuditService` family BOM-ot kér le, de mennyiségi ellenőrzését
  RoleGroup-szinten végzi. A `bomRoleMap()` egy BOM-ban lévő familyhez
  csoportonként 1 darab elvárást ad; nem ellenőrzi közvetlenül a BOM
  family-mennyiségeit.
- A topology a termék/anyag kapcsolatot a gyártási RoleMap és a
  RoleGroupokhoz kapcsolódó storage/material group adatok alapján építi.
  Ez alkalmas az idegen anyag felismerésére, de nem helyettesíti a BOM
  family-mennyiségi ellenőrzést.
- A `WorkSheetMaterialInfo` jelenleg anyagazonosítót és vágáshosszt tárol,
  de mennyiséget nem. A worksheet összefoglaló jelenleg
  `ProductBomCoverageResult`-ot tárol, nem assembly-eredményt.

## Rögzített üzleti döntések

1. A BOM mondja meg, hogy a termék mely familykből hány darabot igényel.
   Teljességvizsgálatkor:
   `required = BOM family quantity * order.quantity`.
2. A requestek az adott worksheeten kért anyagokat jelentik. Az assembly
   ezek darabszámát hasonlítja a BOM-előíráshoz.
3. Az elemzés egy worksheeten belül, külső tételszámonként történik. Külön
   worksheetek requestjeit nem vonjuk össze automatikusan; a részleges
   worksheetek így kiegészítő vágási munkaként jelennek meg.
4. A request állapota (`Cut`, `NotCut`, `Unknown`) nem befolyásolja, hogy
   bekerül-e az elemzésbe.
5. A RoleMap/RoleGroup nem ad assembly-mennyiségi elvárást és nem szűrheti
   ki az anyagot a family-teljesítés számításából. A topology ellenőrzése
   külön feladat: a termékhez idegen anyag hiba, amit a tételszámnál meg kell
   jeleníteni. A hiba oka lehet hibás BOM, hibás material family vagy
   véletlenül keveredett request.
6. A vizsgálat most nem ellenőriz vágáshosszt vagy egyéb méretkapcsolatot.
7. Az eredménynek egyszerre kell alkalmasnak lennie:
   - a zöld/sárga/fehér bogyó állapotának meghatározására;
   - a worksheeten végzett munka rövid, family-szintű összefoglalására;
   - a konkrét kért anyagok, mennyiségek és méretek tooltipes listázására;
   - nem zöld eredménynél a hiány és/vagy érvénytelenségi ok közlésére.

## Státusz és felület

- **Complete / zöld:** minden BOM-family követelménye teljesül, és nincs
  érvénytelenítő idegen anyag vagy elemzési hiba. Tooltipben a kért anyaglista
  látható.
- **Partial / sárga:** az input és BOM értelmezhető, de legalább egy
  family-mennyiség hiányzik. A táblázat röviden mutatja, milyen family-ket
  érintett ez a worksheet; a tooltip részletesen felsorolja az anyagokat,
  darabszámokat, kért méreteket és a hiányzó BOM-mennyiségeket.
- **Invalid / fehér:** az eredmény nem tekinthető érvényes assembly-elemzésnek,
  például hiányzó termékvariáns/BOM, fel nem oldható bundle, ismeretlen
  anyag vagy topology szerint idegen anyag miatt. A tooltip konkrét
  hibaüzenetet adjon, lehetőleg érintett anyaggal és külső tételszámmal.

A részleges vágás táblázati szövege ne azt sugallja, hogy a teljes terméket
levágták. Például egyetlen family vagy anyag esetén ezt jelezheti („csak
lábbetétek”, „csak tengelyek”); több érintett family esetén rövid family-lista
mutassa a worksheet scope-ját. A pontos rövid szöveg lehetőleg az
assembly-eredményből készüljön, ne újabb, külön UI-heurisztikából.

## Eredménymodell elvárásai

Az assembly eredmény minimálisan tartalmazza:

- egy státuszt (`Complete`, `Partial`, `Invalid`);
- family-nként a szükséges, rendelkezésre álló és hiányzó mennyiséget;
- a familyhez beszámított, normalizált komponenseket;
- a megjelenítéshez szükséges eredeti kérés-adatokat is: anyag/bundle,
  mennyiség, kért hossz és request-azonosító, hogy a bundle-felbontás ne
  tüntesse el, mit kért ténylegesen a worksheet;
- az idegen anyagok és más invalidáló hibák részletes listáját;
- szükség esetén külön figyelmeztetéseket a BOM-on kívüli többletről, ha az
  nem invalidáló szabály.

A jelenlegi `ProductAssemblyRow` family-szintű alapja megfelelő irány.
A `ProductAssemblyComponent::matchingRoleGroupIds` jelenleg nincs
felhasználva, ezért az assembly API-ból el kell távolítani, kivéve ha külön
diagnosztikai igény indokolja. A `unassignedComponents` jelenlegi kommentje
RoleMap-szűrésre utal; az új jelentéshez át kell nevezni vagy az idegen és
BOM-on kívüli anyagokat külön kell reprezentálni.

`BomEntry::quantity` `double`, miközben az assembly mennyiségek `int` típusúak.
Mivel a BOM most darabszámokat ír elő, tört BOM-mennyiség ne kerekedjen
csendben: legyen validációs hiba, vagy a mennyiségi modell kapjon megfelelő
típust. Az int-szorzásokat és -összeadásokat túlcsordulás ellen is védeni
kell.

## Régi audit és assembly szerepe

`ProductBomAuditService` megmaradhat HEAD/LENGTH és riportolási belépési
pontként. A HEAD és LENGTH szabályok külön felelősségűek. A régi BOM
RoleGroup-mennyiségi részét nem szabad assembly-teljességként használni;
azt a family BOM és az új assembly-eredmény alapján kell kiváltani vagy
átalakítani. Az idegenanyag/topology hiba lehet az assembly eredmény része,
és az audit riport ugyanazt az eredményt használhatja, ne tartson fenn
ellentmondó második teljesség-heurisztikát.

## Pontonként végrehajtható patching terv

### Patch 1 — Assembly eredménymodell rendezése

**Fájlok:** `product/model/product_assembly_component.h`,
`product/model/product_assembly_result.h`

1. Őrizd meg a `Complete / Partial / Invalid` státuszt, de rögzítsd a fenti
   jelentéseket.
2. Family-soron tárold `requiredQuantity`, `availableQuantity`,
   `missingQuantity` (vagy egyértelműen számítható ekvivalens) és
   komponensek listáját.
3. Az eredményben őrizd meg a worksheet által ténylegesen kért anyag/bundle
   adatokat is, mert a normalizált bundle-komponensek önmagukban nem
   elegendők a felhasználói tooltiphez.
4. Legyen külön mező vagy hibatípus a topology szerint idegen anyag
   azonosítására; az üzenetből kiderüljön a material és a tételszám.
5. Távolítsd el a használatlan `matchingRoleGroupIds` mezőt, és javítsd a
   RoleMap-alapú `unassignedComponents` kommentet/struktúrát.
6. Kezeld a tört BOM-mennyiséget és számtúlcsordulást explicit módon.

**Ellenőrzés:** a modellekből egyértelműen előállítható a bogyó, a family
összefoglaló, a részletes anyaglista és az invalid hiba.

### Patch 2 — `ProductAssemblyService` üzleti logikájának egyszerűsítése

**Fájl:** `product/service/product_assembly_service.cpp`

1. Hagyd meg a bemenetvalidálást, de az explicit type/subtype legyen az
   irányadó. Az üres request type/subtype mező elfogadható, ha a builder
   inference eredményből adott át feloldott variánst; a nem üres, de eltérő
   azonosító invalid hiba.
2. Ellenőrizd a termékhez tartozó BOM meglétét, family-azonosítóit és
   mennyiségeit. Ne használj csendes `qRound()`-ot.
3. Bontsd fel a bundle requesteket a meglévő logika alapján, validáld a
   bundle definíciót és a darabszám-szorzást.
4. A RoleMap szerinti `filterAcceptedComponents()` és
   `buildAcceptedMaterialIds()` ne vegyen részt a family-teljesség
   számításában.
5. Az explicit type/subtype és a ProductTopology alapján külön ellenőrizd,
   hogy minden kért alapanyag/normalizált komponens az adott termékhez
   kapcsolódik-e. Az idegen anyag invalid hibát adjon, de az eredeti BOM
   követelményt ne módosítsa.
6. A beszámítható komponenseket a tényleges `MaterialMaster::family`
   alapján összesítsd, majd értékeld a BOM-sorokat.
7. Érvényes BOM és nulla vagy hiányos készlet esetén `Partial` legyen az
   eredmény. `Invalid` csak olyan input/config/topology hibára legyen, amely
   miatt az elemzés nem megbízható.
8. Távolítsd el az `analyze()` végén lévő ideiglenes `dummy`/`zInfo` anyaglistázást.
9. Töröld a használatlan `ProductQuantities` és `Results` aliasokat, ha
   továbbra sincs rájuk felhasználó.

**Ellenőrzés:** a request state nem befolyásolja az eredményt; RoleMap
önmagában nem változtat családszintű elérhető mennyiséget; idegen anyag
invalid; hiányos de érvényes input partial.

### Patch 3 — Worksheet builder bekötése

**Fájlok:** `worksheetsummary/worksheetsummary_builder.cpp`,
`worksheetsummary/worksheetsummary_builder.h` (csak ha szükséges)

1. Csoportosítsd a teljes requesteket `externalReference` szerint; a
   kulcsképzésnél egységesítsd a whitespace-kezelést a régi audit
   csoportosításával, miközben a megjelenített referencia értékét őrizd meg.
2. A meglévő requestenkénti anyaglista és darabszám-számlálók maradjanak
   meg; a RequestState továbbra is csak a progress számlálókat befolyásolja.
3. Ha a requestekben explicit, konzisztens type/subtype van, azt használd.
   Ha nincs, futtasd le egyszer az inference-t a csoport anyagaira; assembly
   csak feloldott type+subtype esetén fusson.
4. Inference esetén készíts request-másolatokat, és csak a null type/subtype
   mezőket töltsd ki. Eltérő, explicit request-ID-ket ne írj felül; azokat
   invalidként jelezze az elemzés.
5. Hívd meg:

   ```cpp
   ProductAssemblyService::analyze(
       effectiveTypeId,
       effectiveSubtypeId,
       assemblyRequests,
       order.quantity);
   ```

   A `order.quantity` az order darabszáma, nem `requestCount` és nem a
   requestek quantity-inek összege.
6. Tedd az assembly eredményt a worksheet order modellbe.

**Ellenőrzés:** azonos `externalReference` alatti minden request eljut az
elemzéshez; az inferred ID-k csak másolatban töltődnek; az order darabszám
skálázza a BOM-követelményt.

### Patch 4 — Worksheet modell és mentett adatok

**Fájlok:** `worksheetsummary/model/worksheetorderinfo.h`,
`worksheetsummary/model/worksheetmaterialinfo.h`,
kapcsolódó repository/parser és meta-binding fájlok

1. A `ProductBomCoverageResult coverage` mezőt váltsd le
   `ProductAssemblyResult assembly` mezőre.
2. A `WorkSheetMaterialInfo` kapjon mennyiséget, mert az aktuális modell
   csak anyagot és vágáshosszt őriz.
3. Ellenőrizd a `WorkSheetSummaryRepository` MSFF/RBCSV sémáját és a
   jelenlegi mentett worksheetek formátumát.
4. Döntsd el és implementáld a régi mentések kompatibilitását: a mennyiség
   hiánya ne vezessen csendben hibás assemblyhez. Ha a mentett anyagadatból
   az assembly újraszámolható, töltsd vissza a mennyiséget és futtasd újra az
   elemzést; ha nem, jelöld az eredményt Invalidként érthető okkal.
5. Az assembly runtime mezőt ne add hozzá a CSV meta-sémához, hacsak nincs
   kifejezett igény az eredmény tartós mentésére; előnyben részesítendő az
   újraszámolás a forrásadatokból.

**Ellenőrzés:** frissen épített és repositoryból visszatöltött worksheet
ugyanarra a request-adatra ugyanazt az assembly-eredményt adja.

### Patch 5 — Worksheet details UI

**Fájl:** `view/common/widgets/worksheetorderrowwidget.cpp`

1. Cseréld a coverage ikont az assembly státusz ikonjára:
   `Complete` → zöld, `Partial` → sárga, `Invalid` → fehér.
2. A `Complete` tooltip tartalmazza a kért anyaglistát.
3. A `Partial` sorban jelenjen meg rövid, family-alapú vágási scope; a
   tooltip sorolja a konkrét anyagokat/bundle-öket, mennyiségeket, kért
   hosszt, family-nkénti BOM igényt, rendelkezésre álló mennyiséget és hiányt.
4. Az `Invalid` tooltip konkrét hibát adjon: idegen anyagnál tételszám,
   anyag, family és rövid jelzés, hogy topology/BOM/family/request
   eltérés lehet az ok.
5. A részleges eredményt ne jelenítsd meg úgy, mintha a teljes order
   elkészült volna. A rövid összefoglaló a worksheet adott tételszám alatti
   vágási scope-ját írja le.

**Ellenőrzés:** két külön worksheeten szereplő, azonos külső tételszámú
komplementer részleges anyaglista külön, sárga eredményként látszik, saját
scope-pal; egyik sem mutat teljes vágást önmagában.

### Patch 6 — Régi audit konzisztenssé tétele

**Fájlok:** `model/cutting/plan/audit/product_bom_audit_service.cpp` és
szükség szerint az audit modellek

1. Tartsd meg a HEAD és LENGTH ellenőrzéseket a saját felelősségükben.
2. Váltsd le a BOM RoleGroup-mennyiségi számítást az assembly service közös
   eredményére, vagy különítsd el egyértelműen a régi role diagnosztikát az
   assembly teljességétől.
3. Javítsd az ismeretlen material és hiányzó RoleGroup null pointeres
   útvonalait.
4. Kerüld a duplikált, eltérő BOM-teljességi heurisztikát: a worksheet UI és
   az audit ugyanazt a family assembly eredményt értelmezze.

**Ellenőrzés:** ugyanarra az order-re a worksheet assembly és az audit BOM
teljességi eredménye nem mond ellent egymásnak.

### Patch 7 — Fókuszált tesztek és régi coverage kivezetése

1. Teszteld a `Complete` esetet: minden BOM-family rendelkezésre álló
   mennyisége eléri a `BOM × order.quantity` értéket.
2. Teszteld a `Partial` esetet egy részben teljes familyvel, teljesen hiányzó
   familyvel és nulla komponenssel.
3. Teszteld a `Invalid` eseteket: ismeretlen termékvariáns/BOM, hibás bundle,
   ismeretlen anyag, idegen topology-anyag és explicit típuseltérés.
4. Teszteld a bundle darabszám-felbontást és az eredeti bundle megőrzését a
   UI-listához.
5. Teszteld, hogy a request állapota nem változtat az assembly eredményén.
6. Teszteld a quantity skálázását (például order `1` → `5`), az integer
   mennyiségi validációt és a túlcsordulás-védelmet.
7. Teszteld, hogy ugyanazon külső tételszám két worksheeten külön elemzés
   marad.
8. Keresd meg a `ProductBomCoverageService` és
   `ProductBomCoverageResult` minden felhasználását. Csak akkor töröld a régi
   service/model fájlokat és projektfájl-bejegyzéseket, ha minden UI- és
   repository-felhasználó átállt.

## Nyitott, implementálás előtt ellenőrizendő részletek

- A topology alapján idegennek minősített bundle esetén az eredeti bundle
  kapcsolatát vagy az összes kibontott komponens kapcsolatát kell
  ellenőrizni? A topology tartalma alapján ezt a meglévő bundle/storage
  kapcsolatokkal együtt ellenőrizni kell, és tesztben rögzíteni.
- A BOM tört mennyiséget a loader jelenleg engedi, az assembly pedig egész
  darabokat számol. A fenti terv invalid konfigurációt javasol, nem kerekítést.
- A „scope” rövid szöveg pontos formátuma UI-döntés; az elvárás, hogy csak az
  adott worksheeten kért workstreamet jelezze, ne a teljes termék elkészültét.
- A régi worksheet mentések anyagmennyiség-sémájának kompatibilitását a
  repository parser valós implementációja és meglévő tesztadatok alapján kell
  lezárni.
