#include "AddClothingDialog.h"

#include <QComboBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

#include "GuiCommon.h"

using namespace style;

AddClothingDialog::AddClothingDialog(int newId, const QString& sourceDir, QWidget* parent)
    : QDialog(parent), id_(newId), sourceDir_(sourceDir) {
    setWindowTitle("Kıyafet ekle");
    setStyleSheet(gui::kDialogStyle);
    setMinimumWidth(420);

    QVBoxLayout* root = new QVBoxLayout(this);
    QFormLayout* form = new QFormLayout;

    name_ = new QLineEdit;
    form->addRow("Ürün adı", name_);

    category_ = new QComboBox;
    for (const auto& e : gui::kCats) category_->addItem(e.text, static_cast<int>(e.value));
    form->addRow("Kategori", category_);

    color_ = new QComboBox;
    for (const auto& e : gui::kCols) color_->addItem(e.text, static_cast<int>(e.value));
    form->addRow("Renk", color_);

    style_ = new QComboBox;
    style_->addItem("Günlük (Casual)", static_cast<int>(Style::Casual));
    style_->addItem("Resmi (Formal)", static_cast<int>(Style::Formal));
    style_->addItem("Spor (Sport)", static_cast<int>(Style::Sport));
    style_->addItem("Sokak (Street)", static_cast<int>(Style::Street));
    style_->addItem("Klasik (Classic)", static_cast<int>(Style::Classic));
    form->addRow("Stil", style_);

    season_ = new QComboBox;
    season_->addItem("Tüm mevsimler", static_cast<int>(Season::All));
    season_->addItem("İlkbahar", static_cast<int>(Season::Spring));
    season_->addItem("Yaz", static_cast<int>(Season::Summer));
    season_->addItem("Sonbahar", static_cast<int>(Season::Autumn));
    season_->addItem("Kış", static_cast<int>(Season::Winter));
    form->addRow("Mevsim", season_);

    price_ = new QDoubleSpinBox;
    price_->setRange(0, 1000000);
    price_->setDecimals(0);
    price_->setSuffix(" TL");
    form->addRow("Fiyat", price_);

    url_ = new QLineEdit;
    url_->setPlaceholderText("İsteğe bağlı ürün bağlantısı");
    form->addRow("Bağlantı", url_);

    QHBoxLayout* photoRow = new QHBoxLayout;
    QPushButton* photoBtn = new QPushButton("Fotoğraf seç...");
    photoLabel_ = new QLabel("(seçilmedi, renkli yer tutucu kullanılır)");
    photoRow->addWidget(photoBtn);
    photoRow->addWidget(photoLabel_, 1);
    form->addRow("Fotoğraf", photoRow);

    root->addLayout(form);

    QHBoxLayout* buttons = new QHBoxLayout;
    QPushButton* ok = new QPushButton("Ekle");
    QPushButton* cancel = new QPushButton("Vazgeç");
    buttons->addStretch();
    buttons->addWidget(ok);
    buttons->addWidget(cancel);
    root->addLayout(buttons);

    connect(photoBtn, &QPushButton::clicked, this, &AddClothingDialog::choosePhoto);
    connect(ok, &QPushButton::clicked, this, &AddClothingDialog::accept);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
}

void AddClothingDialog::choosePhoto() {
    const QString file = QFileDialog::getOpenFileName(
        this, "Fotoğraf seç", QString(), "Görseller (*.jpg *.jpeg *.png)");
    if (file.isEmpty()) return;
    photoPath_ = file;
    photoLabel_->setText(QFileInfo(file).fileName());
}

void AddClothingDialog::accept() {
    const QString name = name_->text().trimmed();
    if (name.isEmpty()) {
        QMessageBox::warning(this, "Eksik bilgi", "Ürün adı boş olamaz.");
        return;
    }

    Clothing c;
    c.id = id_;
    c.name = name.toStdString();
    c.category = static_cast<Category>(category_->currentData().toInt());
    c.color = static_cast<Color>(color_->currentData().toInt());
    c.style = static_cast<Style>(style_->currentData().toInt());
    c.season = static_cast<Season>(season_->currentData().toInt());
    c.price = price_->value();
    c.productUrl = url_->text().trimmed().toStdString();
    c.isUserAdded = true;

    // Fotoğrafı proje klasörüne kopyala: images/<ID>.<uzantı>
    if (!photoPath_.isEmpty()) {
        QDir().mkpath(sourceDir_ + "/images");
        const QString ext = QFileInfo(photoPath_).suffix().toLower();
        const QString relative = QString("images/%1.%2").arg(id_).arg(ext);
        const QString target = sourceDir_ + "/" + relative;
        QFile::remove(target);  // eski dosya varsa üzerine yazılsın
        if (QFile::copy(photoPath_, target)) {
            c.imagePath = relative.toStdString();
        } else {
            QMessageBox::warning(this, "Fotoğraf kopyalanamadı",
                                 "Ürün fotoğrafsız eklenecek.");
        }
    }
    if (c.imagePath.empty()) c.imagePath = "images/" + std::to_string(id_) + ".jpg";

    result_ = c;
    QDialog::accept();
}