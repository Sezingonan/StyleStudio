#include "CatalogWindow.h"

#include <QComboBox>
#include <QCompleter>
#include <QDockWidget>
#include <QDialog>
#include <QTabWidget>
#include <QIcon>
#include <QListWidget>
#include <QDoubleSpinBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPushButton>
#include <QResizeEvent>
#include <QMessageBox>
#include "AddClothingDialog.h"
#include <QScrollArea>
#include <QSet>
#include <QStatusBar>
#include <QStringList>
#include <QStringListModel>
#include <QVBoxLayout>
#include <set>
#include <string>
#include <vector>

#include "managers/CatalogQuery.h"
#include "managers/OutfitRules.h"
#include "models/ClothingCollection.h"
#include "storage/JsonManager.h"
#include "GuiCommon.h"
#include "OutfitPanel.h"
#include "ReviewPanel.h"
#include "storage/OutfitStorage.h"

using namespace style;

using namespace gui;

namespace {

const int kMaxCards = 60;

}  // namespace

CatalogWindow::CatalogWindow(const QString& sourceDir, QWidget* parent)
    : QMainWindow(parent), sourceDir_(sourceDir) {
    // Çekirdek yükleme kodu Qt'siz; aynen kullanılıyor.
    ClothingCollection collection;
    LoadReport report = JsonManager::loadClothes(
        (sourceDir + "/data/clothes.json").toStdString(), collection);
    if (report.ok()) items_.loadFrom(collection);
    recommender_.rebuild();  // uyumluluk grafı (BFS için)

    setWindowTitle("Style Studio");
    resize(1400, 780);
    setStyleSheet(
        "QWidget { font-family: 'Montserrat', 'Segoe UI', sans-serif; font-style: normal; }"
        "QMainWindow, QWidget#host { background-color: #F4E6E2; border: none; }"
        "QDockWidget, QTabWidget, QTabWidget::pane, QWidget#rightPanelPage { background-color: #CFBEBA; border: none; }"
        "QDockWidget::title { background: #CFBEBA; color: #4A2121; padding: 6px 10px; font-weight: 700; }"
        "QLabel { color: #4A2121; }"
        "QLineEdit, QComboBox, QDoubleSpinBox { background: #FAF4F2; color: #4A2121;"
        "  border: 1px solid #DFC9C3; border-radius: 6px; padding: 5px; }"
        "QLineEdit:focus, QComboBox:focus, QDoubleSpinBox:focus { border: 1px solid #D55B39; }"
        "QFrame#card { background: #FAF4F2; border: 1px solid #DFC9C3; border-radius: 8px; }"
        "QFrame#card:hover { border: 1px solid #D55B39; }"
        "QPushButton { background: #4A2121; color: #F4E6E2; border: none;"
        "  border-radius: 6px; padding: 6px 10px; font-weight: 600; }"
        "QPushButton:hover { background: #D55B39; color: #FAF4F2; }"
        "QListWidget { background: #FAF4F2; color: #4A2121; border: 1px solid #DFC9C3;"
        "  border-radius: 6px; }"
        "QListWidget::item:selected { background: #D55B39; color: #FAF4F2; }"
        "QPushButton:disabled { background: #D8C5BF; color: #FAF4F2; }"
        "QTabBar::tab { background: #EAD6D0; color: #4A2121; padding: 7px 14px;"
        "  border-top-left-radius: 6px; border-top-right-radius: 6px; margin-right: 2px; }"
        "QTabBar::tab:selected { background: #FAF4F2; color: #BD0000; font-weight: 700;"
        "  border-bottom: 2px solid #D55B39; }"
        "QStatusBar { background: #EAD6D0; color: #4A2121; }"
        // Açılır liste: yazılar görünsün
        "QComboBox QAbstractItemView { background: #FAF4F2; color: #4A2121;"
        "  selection-background-color: #EAD6D0; selection-color: #4A2121;"
        "  border: 1px solid #DFC9C3; outline: 0; }"
        "QComboBox QAbstractItemView::item { color: #4A2121; min-height: 24px; }"
        // Combobox oku
        "QComboBox::drop-down { border: none; width: 24px; }"
        // Min/Max kutuları: artı-eksi düğmeleri
        "QDoubleSpinBox::up-button, QDoubleSpinBox::down-button {"
        "  width: 18px; border: none; background: #EAD6D0; }"
        "QDoubleSpinBox::up-button { border-top-right-radius: 5px; }"
        "QDoubleSpinBox::down-button { border-bottom-right-radius: 5px; }"
        "QDoubleSpinBox::up-button:hover, QDoubleSpinBox::down-button:hover {"
        "  background: #D55B39; }"
        "QDoubleSpinBox::up-arrow { width: 0; height: 0;"
        "  border-left: 4px solid transparent; border-right: 4px solid transparent;"
        "  border-bottom: 5px solid #4A2121; }"
        "QDoubleSpinBox::down-arrow { width: 0; height: 0;"
        "  border-left: 4px solid transparent; border-right: 4px solid transparent;"
        "  border-top: 5px solid #4A2121; }"
        "QScrollArea { border: none; }");

    QWidget* central = new QWidget;
    QVBoxLayout* root = new QVBoxLayout(central);

    // --- Başlık ve arama ---
    QLabel* title = new QLabel("Style Studio");
    title->setStyleSheet(
        "font-family: 'Playfair Display Black', 'Bodoni MT Black', 'Georgia', serif;"
        "font-size: 54px; font-weight: 900; color: #BD0000; letter-spacing: 1.5px;");
    QHBoxLayout* header = new QHBoxLayout;
    header->addWidget(title);
    header->addStretch();
    QPushButton* addClothingBtn = new QPushButton("+ Kıyafet ekle");
    addClothingBtn->setStyleSheet(
        "QPushButton { background: #BD0000; color: #FAF4F2; font-weight: 700; padding: 8px 16px; }"
        "QPushButton:hover { background: #D55B39; color: #FAF4F2; }");
    header->addWidget(addClothingBtn);
    root->addLayout(header);
    connect(addClothingBtn, &QPushButton::clicked, this, [this] { addUserClothing(); });

    search_ = new QLineEdit;
    search_->setPlaceholderText("Ürün ara (ör. pantolon, tişört)...");
    suggestModel_ = new QStringListModel(this);
    QCompleter* completer = new QCompleter(suggestModel_, this);
    completer->setCompletionMode(QCompleter::UnfilteredPopupCompletion);  // liste Trie'den geliyor
    search_->setCompleter(completer);
    root->addWidget(search_);

    // --- Filtre satırı ---
    QHBoxLayout* filters = new QHBoxLayout;
    category_ = new QComboBox;
    category_->addItem("Tüm kategoriler", -1);
    for (const auto& e : kCats) category_->addItem(e.text, static_cast<int>(e.value));
    color_ = new QComboBox;
    color_->addItem("Tüm renkler", -1);
    for (const auto& e : kCols) color_->addItem(e.text, static_cast<int>(e.value));

    minPrice_ = new QDoubleSpinBox;
    minPrice_->setRange(0, 100000);
    minPrice_->setDecimals(0);
    minPrice_->setSingleStep(100);
    minPrice_->setPrefix("Min ");
    minPrice_->setSuffix(" TL");
    maxPrice_ = new QDoubleSpinBox;
    maxPrice_->setRange(0, 100000);
    maxPrice_->setDecimals(0);
    maxPrice_->setSingleStep(100);
    maxPrice_->setPrefix("Max ");
    maxPrice_->setSuffix(" TL");
    maxPrice_->setSpecialValueText("Max sınırsız");  // 0 = sınır yok

    sort_ = new QComboBox;
    sort_->addItem("Sıralama: ID", static_cast<int>(SortOrder::None));
    sort_->addItem("Fiyat artan", static_cast<int>(SortOrder::PriceAsc));
    sort_->addItem("Fiyat azalan", static_cast<int>(SortOrder::PriceDesc));
    sort_->addItem("Ada göre (A-Z)", static_cast<int>(SortOrder::NameAsc));

    filters->addWidget(category_);
    filters->addWidget(color_);
    filters->addWidget(minPrice_);
    filters->addWidget(maxPrice_);
    filters->addWidget(sort_);
    root->addLayout(filters);

    resultLabel_ = new QLabel;
    resultLabel_->setStyleSheet("color: #D55B39; font-weight: 600;");
    root->addWidget(resultLabel_);

    // --- Kart ızgarası ---
    gridHost_ = new QWidget;
    gridHost_->setObjectName("host");
    grid_ = new QGridLayout(gridHost_);
    grid_->setAlignment(Qt::AlignTop);
    grid_->setContentsMargins(0, 0, 6, 0);
    grid_->setSpacing(12);
    scroll_ = new QScrollArea;
    scroll_->setWidgetResizable(true);
    scroll_->setWidget(gridHost_);
    root->addWidget(scroll_, 1);

    setCentralWidget(central);

    // Kayıtlı kombinleri yükle (dosya henüz yoksa boş başlanır)
    OutfitStorage::load((sourceDir + "/data/outfits.json").toStdString(), outfits_);

    // Sağ taraftaki kombin panosu
    panel_ = new OutfitPanel(items_, editor_, outfits_, sourceDir_);
    reviewPanel_ = new ReviewPanel(items_, reviewQueue_, sourceDir_);
    panel_->setAttribute(Qt::WA_StyledBackground, true);
    reviewPanel_->setAttribute(Qt::WA_StyledBackground, true);
    panel_->setObjectName("rightPanelPage");
    reviewPanel_->setObjectName("rightPanelPage");

    QTabWidget* tabs = new QTabWidget;
    tabs->setAttribute(Qt::WA_StyledBackground, true);
    tabs->addTab(panel_, "Kombin");
    tabs->addTab(reviewPanel_, "İnceleme sırası");
    QDockWidget* dock = new QDockWidget("Panel", this);
    dock->setAttribute(Qt::WA_StyledBackground, true);
    dock->setWidget(tabs);
    dock->setFeatures(QDockWidget::NoDockWidgetFeatures);
    addDockWidget(Qt::RightDockWidgetArea, dock);
    connect(panel_, &OutfitPanel::message, this,
            [this](const QString& m) { statusBar()->showMessage(m); });
    connect(reviewPanel_, &ReviewPanel::message, this,
            [this](const QString& m) { statusBar()->showMessage(m); });
    connect(reviewPanel_, &ReviewPanel::addToOutfitRequested, this,
            [this](int id) { addToOutfit(id); });

    // --- Olaylar ---
    connect(search_, &QLineEdit::textChanged, this, &CatalogWindow::updateSuggestions);
    connect(search_, &QLineEdit::textChanged, this, [this] { refresh(); });
    connect(category_, &QComboBox::currentIndexChanged, this, [this] { refresh(); });
    connect(color_, &QComboBox::currentIndexChanged, this, [this] { refresh(); });
    connect(sort_, &QComboBox::currentIndexChanged, this, [this] { refresh(); });
    connect(minPrice_, &QDoubleSpinBox::valueChanged, this, [this] { refresh(); });
    connect(maxPrice_, &QDoubleSpinBox::valueChanged, this, [this] { refresh(); });

    if (!report.ok()) {
        statusBar()->showMessage("Veri yüklenemedi: " + QString::fromStdString(report.fatalError));
    } else {
        statusBar()->showMessage(QString("%1 ürün yüklendi").arg(items_.size()));
    }
    refresh();
}

void CatalogWindow::updateSuggestions(const QString& text) {
    QStringList names;
    if (!text.trimmed().isEmpty()) {
        QSet<QString> seen;
        for (const Clothing& c : items_.suggestByName(text.toStdString(), 12)) {
            const QString n = QString::fromStdString(c.name);
            if (!seen.contains(n)) {
                seen.insert(n);
                names << n;
            }
        }
    }
    suggestModel_->setStringList(names);
}

void CatalogWindow::refresh() {
    // Filtreleri arayüzden oku
    CatalogFilter f;
    const int cat = category_->currentData().toInt();
    if (cat >= 0) f.category = static_cast<Category>(cat);
    const int col = color_->currentData().toInt();
    if (col >= 0) f.color = static_cast<Color>(col);
    if (minPrice_->value() > 0) f.minPrice = minPrice_->value();
    if (maxPrice_->value() > 0) f.maxPrice = maxPrice_->value();
    f.order = static_cast<SortOrder>(sort_->currentData().toInt());

    std::vector<Clothing> result = queryCatalog(items_, f);

    // Arama metni varsa Trie sonuçlarıyla kesiştir
    const QString text = search_->text().trimmed();
    if (!text.isEmpty()) {
        std::set<int> allowed;
        for (const Clothing& c : items_.suggestByName(text.toStdString(), items_.size()))
            allowed.insert(c.id);
        std::vector<Clothing> filtered;
        for (const Clothing& c : result)
            if (allowed.count(c.id)) filtered.push_back(c);
        result = std::move(filtered);
    }

    // Eski kartları sil
    while (QLayoutItem* item = grid_->takeAt(0)) {
        delete item->widget();
        delete item;
    }

        // Izgara alanının gerçek genişliği; kartlar bu alanı eşit paylaşır
    int usable = scroll_ ? scroll_->viewport()->width() - 12 : width() - 380;
    usable = std::max(usable, 220);
    const int spacing = 12;
    const int columns = std::max(1, (usable + spacing) / (200 + spacing));
    cardWidth_ = (usable - spacing * (columns - 1)) / columns;
    const int shown = static_cast<int>(std::min<std::size_t>(result.size(), kMaxCards));
    for (int i = 0; i < shown; ++i) {
        grid_->addWidget(makeCard(result[static_cast<std::size_t>(i)]), i / columns, i % columns);
    }

    QString info = QString("%1 ürün bulundu").arg(result.size());
    if (static_cast<int>(result.size()) > shown) info += QString(" (ilk %1 gösteriliyor)").arg(shown);
    resultLabel_->setText(info);
}

QPixmap CatalogWindow::cardPixmap(const Clothing& c) const {
    const int w = cardWidth_ - 30;
    return productPixmap(c, sourceDir_, w, static_cast<int>(w * 1.23));
}

QWidget* CatalogWindow::makeCard(const Clothing& c) {
    QFrame* card = new QFrame;
    card->setObjectName("card");
    card->setFixedWidth(cardWidth_);
    QVBoxLayout* lay = new QVBoxLayout(card);

    QLabel* img = new QLabel;
    img->setPixmap(cardPixmap(c));
    img->setAlignment(Qt::AlignCenter);
    lay->addWidget(img);

    QLabel* name = new QLabel(QString::fromStdString(c.name));
    name->setWordWrap(true);
    name->setStyleSheet("font-family: 'Montserrat', 'Segoe UI', sans-serif; font-size: 15px; font-weight: 700; color: #4A2121;");
    lay->addWidget(name);

    QLabel* metaLabel = new QLabel(catText(c.category) + " · " + colText(c.color));
    metaLabel->setStyleSheet("font-family: 'Montserrat', 'Segoe UI', sans-serif; font-size: 12px; font-weight: 400; color: #4A2121;");
    lay->addWidget(metaLabel);

    QLabel* priceLabel = new QLabel(QString::number(c.price, 'f', 0) + " TL");
    priceLabel->setStyleSheet("color: #BD0000; font-size: 13px; font-weight: 700;");
    lay->addWidget(priceLabel);

    const int id = c.id;
    QPushButton* add = new QPushButton("Kombine ekle");
    connect(add, &QPushButton::clicked, this, [this, id] { addToOutfit(id); });
    lay->addWidget(add);

    QPushButton* rec = new QPushButton("Uyumlu ürünler");
    rec->setStyleSheet("QPushButton { background: #D55B39; color: #FAF4F2; }"
                       "QPushButton:hover { background: #4A2121; }");
    connect(rec, &QPushButton::clicked, this, [this, id] { showRecommendations(id); });
    lay->addWidget(rec);

    QPushButton* later = new QPushButton("Sonra bak");
    later->setStyleSheet("QPushButton { background: #EAD6D0; color: #4A2121; }"
                         "QPushButton:hover { background: #D55B39; color: #FAF4F2; }");
    connect(later, &QPushButton::clicked, this, [this, id] { queueForLater(id); });
    lay->addWidget(later);

    if (c.isUserAdded) {
        QPushButton* del = new QPushButton("Sil");
        del->setStyleSheet("QPushButton { background: #BD0000; color: #FAF4F2; }"
                           "QPushButton:hover { background: #4A2121; }");
        connect(del, &QPushButton::clicked, this, [this, id] { deleteUserClothing(id); });
        lay->addWidget(del);
    }
    return card;
}

void CatalogWindow::addToOutfit(int id) {
    switch (placeInOutfit(editor_, items_, id)) {
        case PlaceResult::Added:
            panel_->refresh();
            statusBar()->showMessage(QString("Kombine eklendi (%1 ürün)").arg(editor_.size()));
            break;
        case PlaceResult::Replaced:
            panel_->refresh();
            statusBar()->showMessage("Aynı kategorideki ürünle değiştirildi");
            break;
        case PlaceResult::Rejected:
            statusBar()->showMessage("Eklenemedi: ürün zaten kombinde ya da aksesuar sınırı (3) dolu");
            break;
    }
}

void CatalogWindow::showRecommendations(int id) {
    const Clothing* start = items_.findById(id);
    if (!start) return;

    // BFS: seviye 2'ye kadar, her kategoriden en fazla 5 öneri
    const auto suggestions = recommender_.recommendByCategory(id, 2, 5);

    QDialog* dlg = new QDialog(this);
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    dlg->setWindowTitle("Uyumlu ürünler");
    dlg->resize(460, 600);
    dlg->setStyleSheet("QDialog { background-color: #F4E6E2; }");
    QVBoxLayout* lay = new QVBoxLayout(dlg);

    QLabel* head = new QLabel(QString("Seçilen: %1\nBFS ile bulunan uyumlu ürünler:")
                                  .arg(QString::fromStdString(start->name)));
    head->setWordWrap(true);
    lay->addWidget(head);

    QListWidget* list = new QListWidget;
    list->setIconSize(QSize(48, 60));
    lay->addWidget(list, 1);

    if (suggestions.empty()) {
        list->addItem("Uyumlu ürün bulunamadı.");
    }
    bool first = true;
    Category current = Category::Top;
    for (const auto& s : suggestions) {
        if (first || s.item.category != current) {
            QListWidgetItem* header = new QListWidgetItem(catText(s.item.category));
            header->setFlags(Qt::NoItemFlags);  // seçilemez başlık
            QFont f = header->font();
            f.setBold(true);
            header->setFont(f);
            list->addItem(header);
            current = s.item.category;
            first = false;
        }
        QListWidgetItem* row = new QListWidgetItem(
            QString("%1\n%2 TL  ·  %3")
                .arg(QString::fromStdString(s.item.name))
                .arg(s.item.price, 0, 'f', 0)
                .arg(s.level == 1 ? "doğrudan uyumlu" : "dolaylı uyumlu"));
        row->setIcon(QIcon(productPixmap(s.item, sourceDir_, 48, 60)));
        row->setData(Qt::UserRole, s.item.id);
        list->addItem(row);
    }

    QHBoxLayout* buttons = new QHBoxLayout;
    QPushButton* addBtn = new QPushButton("Kombine ekle");
    QPushButton* closeBtn = new QPushButton("Kapat");
    closeBtn->setStyleSheet("QPushButton { background: #EAD6D0; color: #4A2121; }"
                            "QPushButton:hover { background: #D55B39; color: #FAF4F2; }");
    buttons->addWidget(addBtn);
    buttons->addWidget(closeBtn);
    lay->addLayout(buttons);

    auto addSelected = [this, list] {
        QListWidgetItem* row = list->currentItem();
        if (!row || !row->data(Qt::UserRole).isValid()) return;
        addToOutfit(row->data(Qt::UserRole).toInt());
    };
    connect(addBtn, &QPushButton::clicked, dlg, addSelected);
    connect(list, &QListWidget::itemDoubleClicked, dlg, addSelected);
    connect(closeBtn, &QPushButton::clicked, dlg, &QDialog::close);
    dlg->show();
}

void CatalogWindow::queueForLater(int id) {
    if (reviewQueue_.enqueue(id)) {
        reviewPanel_->refresh();
        statusBar()->showMessage(
            QString("Sıraya eklendi (%1 ürün bekliyor)").arg(reviewQueue_.size()));
    } else {
        statusBar()->showMessage("Bu ürün zaten sırada");
    }
}

void CatalogWindow::resizeEvent(QResizeEvent* event) {
    QMainWindow::resizeEvent(event);
    if (grid_) refresh();  // sütun sayısını yeni genişliğe göre ayarla
}

bool CatalogWindow::saveClothes() {
    ClothingCollection out;
    for (const Clothing& c : items_.all()) out.add(c);
    return JsonManager::saveClothes((sourceDir_ + "/data/clothes.json").toStdString(), out);
}

void CatalogWindow::addUserClothing() {
    AddClothingDialog dlg(items_.nextId(), sourceDir_, this);
    if (dlg.exec() != QDialog::Accepted) return;

    const Clothing c = dlg.result();
    const AddResult r = items_.add(c);  // AVL + Trie (kelime başı anahtarlar) birlikte güncellenir
    if (r != AddResult::Added) {
        QMessageBox::warning(this, "Eklenemedi",
                             "Ürün eklenemedi (geçersiz ad, fiyat ya da çakışan ID).");
        return;
    }
    recommender_.onAdded(c.id);  // graf kenarları
    const bool saved = saveClothes();
    refresh();
    panel_->refresh();
    statusBar()->showMessage(saved
        ? QString("\"%1\" eklendi ve kaydedildi").arg(QString::fromStdString(c.name))
        : QString("Eklendi ama dosyaya yazılamadı"));
}

void CatalogWindow::deleteUserClothing(int id) {
    const Clothing* c = items_.findById(id);
    if (!c || !c->isUserAdded) return;  // hazır ürünler silinemez

    const QString name = QString::fromStdString(c->name);
    QMessageBox box(QMessageBox::Question, "Ürünü sil",
                    QString("\"%1\" silinsin mi?").arg(name),
                    QMessageBox::NoButton, this);
    box.setStyleSheet(gui::kDialogStyle);
    QPushButton* yes = box.addButton("Evet", QMessageBox::YesRole);
    box.addButton("Hayır", QMessageBox::NoRole);
    box.exec();
    if (box.clickedButton() != yes) return;

    editor_.remove(id);          // açık kombindeyse çıkar
    if (!items_.remove(id)) return;
    recommender_.onRemoved(id);  // graf düğümü ve kenarları
    const bool saved = saveClothes();
    refresh();
    panel_->refresh();
    reviewPanel_->refresh();
    statusBar()->showMessage(saved ? QString("\"%1\" silindi").arg(name)
                                   : QString("Silindi ama dosyaya yazılamadı"));
}