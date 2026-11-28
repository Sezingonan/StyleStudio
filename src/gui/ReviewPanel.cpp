#include "ReviewPanel.h"

#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

#include "GuiCommon.h"

using namespace style;

ReviewPanel::ReviewPanel(const ClothingManager& items, ReviewQueue& queue,
                         const QString& sourceDir, QWidget* parent)
    : QWidget(parent), items_(items), queue_(queue), sourceDir_(sourceDir) {
    QVBoxLayout* root = new QVBoxLayout(this);

    QLabel* title = new QLabel("İnceleme sırası");
    title->setStyleSheet("font-size: 20px; font-weight: 600;");
    root->addWidget(title);
    root->addWidget(new QLabel("Karttaki \"Sonra bak\" ile eklenenler,\neklenme sırasıyla incelenir (FIFO)."));

    list_ = new QListWidget;
    list_->setIconSize(QSize(48, 60));
    root->addWidget(list_, 1);

    QPushButton* nextBtn = new QPushButton("Sıradakini incele");
    root->addWidget(nextBtn);
    QPushButton* clearBtn = new QPushButton("Sırayı temizle");
    root->addWidget(clearBtn);

    image_ = new QLabel;
    image_->setAlignment(Qt::AlignCenter);
    root->addWidget(image_);
    info_ = new QLabel("Henüz bir ürün incelenmedi.");
    info_->setWordWrap(true);
    info_->setAlignment(Qt::AlignCenter);
    root->addWidget(info_);

    addBtn_ = new QPushButton("İncelenen ürünü kombine ekle");
    addBtn_->setEnabled(false);
    root->addWidget(addBtn_);

    connect(nextBtn, &QPushButton::clicked, this, [this] { processNext(); });
    connect(clearBtn, &QPushButton::clicked, this, [this] {
        queue_.clear();
        refresh();
        emit message("İnceleme sırası temizlendi");
    });
    connect(addBtn_, &QPushButton::clicked, this, [this] {
        if (current_ > 0) emit addToOutfitRequested(current_);
    });
    refresh();
}

void ReviewPanel::refresh() {
    list_->clear();
    int n = 1;
    for (int id : queue_.items()) {
        const Clothing* c = items_.findById(id);
        QListWidgetItem* row = new QListWidgetItem;
        if (c) {
            row->setText(QString("%1. %2\n%3 TL").arg(n).arg(QString::fromStdString(c->name))
                             .arg(c->price, 0, 'f', 0));
            row->setIcon(QIcon(gui::productPixmap(*c, sourceDir_, 48, 60)));
        } else {
            row->setText(QString("%1. (silinmiş ürün #%2)").arg(n).arg(id));
        }
        list_->addItem(row);
        ++n;
    }
}

void ReviewPanel::processNext() {
    // Kuyruğun başındaki ürünü çıkarır; silinmiş ürünler otomatik atlanır.
    std::optional<Clothing> next = queue_.processNext(items_);
    if (!next) {
        current_ = 0;
        image_->clear();
        info_->setText("Sıra boş.");
        addBtn_->setEnabled(false);
        refresh();
        emit message("İnceleme sırası boş");
        return;
    }
    current_ = next->id;
    image_->setPixmap(gui::productPixmap(*next, sourceDir_, 200, 250));
    info_->setText(QString("%1\n%2 · %3 · %4 TL")
                       .arg(QString::fromStdString(next->name))
                       .arg(gui::catText(next->category))
                       .arg(gui::colText(next->color))
                       .arg(next->price, 0, 'f', 0));
    addBtn_->setEnabled(true);
    refresh();
    emit message(QString("İnceleniyor: %1 (sırada %2 ürün kaldı)")
                     .arg(QString::fromStdString(next->name)).arg(queue_.size()));
}